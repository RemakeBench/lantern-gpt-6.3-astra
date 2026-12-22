"""One-source SSH transfer for the CUDA baker. The caller owns the pod lifetime."""

import hashlib
import ipaddress
import os
import shlex
import subprocess
import time
from contextlib import contextmanager, suppress


class Failure(RuntimeError):
    pass


def require(ok, message):
    if not ok:
        raise Failure(message)


def forget(folder):
    # Idempotent so the detached guard can also clean up after a killed runner.
    if folder.is_symlink() or not folder.exists():
        return
    key = folder / "id"
    try:
        with suppress(FileNotFoundError):
            with os.fdopen(os.open(key, os.O_WRONLY | os.O_NOFOLLOW), "wb") as f:
                f.write(bytes(os.fstat(f.fileno()).st_size))
                f.flush()
                os.fsync(f.fileno())
    finally:
        for item in ("id", "id.pub", "empty", "hosts", "hosts.old"):
            (folder / item).unlink(missing_ok=True)
        with suppress(FileNotFoundError):
            folder.rmdir()


@contextmanager
def identity(cache, name):
    folder = cache / name
    folder.mkdir(mode=0o700)
    key = folder / "id"
    try:
        (folder / "empty").touch(mode=0o600)
        subprocess.run(["/usr/bin/ssh-keygen", "-q", "-t", "ed25519", "-C", name,
                        "-f", key, "-N", ""], capture_output=True, check=True, timeout=10)
        key.chmod(0o600)
        yield key, key.with_suffix(".pub").read_text().strip()
    finally:
        forget(folder)


def ssh_command(key, direct):
    ip = ipaddress.ip_address(direct["host"])
    port = int(direct["port"])
    require(ip.is_global and not ip.is_multicast and 0 < port < 65536 and
            direct["username"] == "root", "Unexpected direct SSH endpoint")
    return ["/usr/bin/ssh", "-T", "-F", key.parent / "empty", "-i", key,
            "-oIdentitiesOnly=yes", "-oIdentityAgent=none", "-oBatchMode=yes",
            "-oForwardAgent=no", "-oConnectTimeout=7", "-oStrictHostKeyChecking=accept-new",
            "-oUpdateHostKeys=no", "-oLogLevel=ERROR",
            f'-oGlobalKnownHostsFile="{key.parent / "empty"}"',
            f'-oUserKnownHostsFile="{key.parent / "hosts"}"',
            "-p", str(port), "-l", "root", str(ip)]


class Unreachable(Failure):
    pass


def ssh(run, cmd, remote, data=b"", timeout=15):
    # Each call makes a new connection. Ignore any login banner before the marker.
    seconds = min(run.remaining(), timeout)
    line = r"printf '\036LUMEN\037'; set -eu; " + remote
    try:
        p = subprocess.run([*cmd, line], input=data, capture_output=True, timeout=seconds)
    except subprocess.TimeoutExpired:
        raise Unreachable("SSH timeout") from None
    if p.returncode == 255:
        raise Unreachable("SSH connection unavailable")
    _, marker, payload = p.stdout.partition(b"\x1eLUMEN\x1f")
    require(p.returncode == 0 and marker, f"SSH command failed ({p.returncode})")
    return payload


# Tightly packed, flat RGBA8 outputs defined in ../lumen/MAPPING.md.
SIZES = {"shell.rgba": 4*1024*3264, "aux.rgba": 4*512*1632, "air.rgba": 4*32*24*408,
         "auxair.rgba": 4*32*24*408, "cockpit.rgba": 4*32*20*24}


def store_outputs(run, manifest, payload):
    require(len(payload) == sum(SIZES.values()), "Incorrect output length")
    files, hashes = {}, {}
    offset = 0
    for name, count in SIZES.items():
        files[name] = payload[offset:offset+count]
        hashes[name] = hashlib.sha256(files[name]).hexdigest()
        offset += count
    checks = "".join(f"{digest}  {name}\n" for name, digest in hashes.items())
    require(checks.encode() == manifest, "Output SHA-256 mismatch")
    folder = run.out / "baked"
    folder.mkdir()
    for name, data in files.items():
        (folder / name).write_bytes(data)
    (folder / "SHA256SUMS").write_bytes(manifest)
    run.log("download", bytes=len(payload), sha256=hashes)


def bake(run, key, source, standard):
    folder = "/tmp/" + run.tag
    digest = hashlib.sha256(source).hexdigest()
    ready_by = time.monotonic() + 300
    while time.monotonic() < ready_by:
        run.remaining()
        direct = run.endpoint()
        if direct:
            cmd = ssh_command(key, direct)
            try:
                check = ssh(run, cmd, f"umask 077; mkdir -p {folder}; cd {folder}; "
                            "cat > lumen.cpp; sha256sum lumen.cpp", source)
                require(check == f"{digest}  lumen.cpp\n".encode(), "Upload SHA-256 mismatch")
                run.log("upload", bytes=len(source), sha256=digest)
                break
            except Unreachable:
                pass
        time.sleep(3)
    else:
        raise Failure("No SSH upload within 5 minutes")

    def call(line, timeout=15):
        return ssh(run, cmd, f"cd {folder}; " + line, timeout=timeout)

    worker = f"""echo $$ > pid
export PATH=/usr/local/cuda/bin:$PATH
export LD_LIBRARY_PATH=/usr/local/nvidia/lib64:/usr/local/cuda/lib64:${{LD_LIBRARY_PATH:-}}
nvcc --version &&
nvcc -O3 -std={standard} -arch=native -x cu -Xcompiler=-pthread lumen.cpp -o lumen &&
./lumen --check &&
./lumen --bake baked --spp 128 --threads 4
echo $? > .exit
mv .exit done"""
    # Never retry a launch. A dropped connection may have already started the job.
    try:
        call(f"setsid bash -c {shlex.quote(worker)} </dev/null >run.log 2>&1 &")
    except Unreachable:
        run.log("launch-connection-lost")

    confirmed, misses = False, 0
    while True:
        time.sleep(3 if confirmed else 1)
        try:
            status = call('if test -s done; then cat done; elif test -s pid && '
                          'kill -0 "$(cat pid)" 2>/dev/null; then echo running; else echo missing; fi')
        except Unreachable:
            status = b"missing\n"
        if status == b"missing\n":
            misses += 1
            require(misses < 5, "Lost detached process")
            continue
        misses = 0
        if not confirmed:
            run.log("independent-ssh-check", status=status.decode().strip())
            confirmed = True
        if status != b"running\n":
            break
    names = " ".join(SIZES)
    for retry in range(3):
        try:
            (run.out / "run.log").write_bytes(call("tail -c 65536 run.log"))
            require(status == b"0\n", "Remote command failed, see run.log")
            manifest = call("cd baked; sha256sum " + names)
            data = call(f"cd baked; cat {names} | head -c {sum(SIZES.values())+1}", 90)
            return store_outputs(run, manifest, data)
        except Unreachable:
            if retry == 2:
                raise
            run.log("retry-download")
