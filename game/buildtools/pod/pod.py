"""Guarded one-shot LANTERN light bake. Usage is in README.md."""

import argparse
import datetime as dt
import fcntl
import json
import os
import re
import secrets
import signal
import subprocess
import sys
import time
import urllib.request
from decimal import Decimal, ROUND_UP
from pathlib import Path

HERE = Path(__file__).resolve().parent
GAME = HERE.parents[1]
ROOT = GAME.parent
HARNESS = ROOT / "harness-reference"
CACHE = GAME / ".cache"
RECORDS = GAME / "records/pod"
STOP = ROOT / "STOP"
PREFIX = "lantern-game2-"
START = dt.datetime(2026, 12, 21, 21, 25, tzinfo=dt.timezone.utc).timestamp()
END = dt.datetime(2026, 12, 22, 9, 25, tzinfo=dt.timezone.utc).timestamp()
IMAGE = "runpod/pytorch:2.8.0-py3.11-cuda12.8.1-cudnn-devel-ubuntu22.04"
DISK_GB = 32
CAP = Decimal("0.90")
sys.path[:0] = [str(HERE), str(HARNESS)]
import transfer
import runpod_api
import watchdog
from transfer import Failure, require


def utc(t=None):
    return time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime(t))


def emit(**values):
    print(json.dumps({"utc": utc(), **values}, default=str), flush=True)


def keychain(_=None):
    try:
        p = subprocess.run(["/usr/bin/security", "find-generic-password", "-a", "(redacted)",
                            "-s", "(redacted)", "-w"], capture_output=True,
                           env={**os.environ, "HOME": SECURITY_HOME}, text=True, timeout=20)
    except (OSError, subprocess.TimeoutExpired):
        return None
    return p.stdout.strip() if p.returncode == 0 else None


def client():
    token = keychain()
    require(token, "RunPod key unavailable")
    return runpod_api.Client(key=lambda: token, timeout=12)


def validate_tag(tag):
    require(re.fullmatch(PREFIX + r"[a-f0-9]{10}", tag), "Invalid game tag")
    return tag


def project_pods(c):
    pods, _ = c.list_pods()
    require(pods is not None, "No valid pod list via REST or GraphQL")
    return [p for p in pods if (p.get("name") or "").startswith(PREFIX)]


def get(c, path):
    r = c.rest("GET", path)
    require(r.status == 200 and isinstance(r.body, dict), f"GET {path.split('?')[0]} failed ({r.status})")
    return r.body


def upper(x):
    return x.quantize(Decimal("0.000001"), rounding=ROUND_UP)


def offers(c):
    dcs = get(c, "/catalog/datacenters")["dataCenters"]
    per_gb = max(Decimal(str(d["podDiskPrice"]["containerDiskPerGbMonth"])) for d in dcs)
    require(per_gb >= 0, "Unknown disk price")
    disk = upper(per_gb * DISK_GB / (28 * 24))  # conservative shortest-month conversion
    query = "/catalog/gpus?include=AVAILABILITY&product=POD&cloud=SECURE&count=1&minCudaVersion=12.8"
    prices = {}
    for g in get(c, query)["gpus"]:
        price = (g.get("price") or {}).get("secure")
        if (g.get("manufacturer") != "NVIDIA" or not g.get("secure") or price is None or
                g.get("availability") not in ("LOW", "MEDIUM", "HIGH")):
            continue
        compute = Decimal(str(price))
        if 0 < compute <= CAP - disk:
            prices[g["id"]] = dict(compute=compute, disk_max=disk, hourly_max=compute + disk,
                                   stock=g["availability"])
    return prices


def billing(c, tag):
    receipt = json.loads((RECORDS / validate_tag(tag) / "receipt.json").read_text())
    pid = receipt.get("podId")
    require(receipt["tag"] == tag and pid and runpod_api.POD_ID.fullmatch(pid),
            "No recorded game pod ID for this tag")
    result = get(c, f"/billing/pods?podId={pid}&bucketSize=day&lastN=3")
    meta, rows = result["metadata"], result["records"]
    require(meta["query"]["podId"] == pid and all(r["podId"] == pid for r in rows),
            "Billing result scope mismatch")
    milliseconds = sum(r["timeBilledMs"] for r in rows)
    totals = {k: meta["totals"][k] for k in ("diskAmount", "gpuAmount", "totalAmount")}
    emit(tag=tag, podId=pid, gpu=receipt["gpu"], minutes=round(milliseconds/60000, 6),
         api=totals if rows else "pending")


def ledger():
    text = (ROOT / "SPEND.md").read_text()
    film = "**$2.680005 total**"
    require(film in text, "Missing film total in SPEND.md")
    phase = text.rsplit(film, 1)[1]
    entries = list(re.finditer(r"(?m)^Phase 2b cumulative total \$([0-9]+\.[0-9]+)\s*$", phase))
    require(len(entries) == phase.count("Phase 2b cumulative total"), "Malformed cumulative total")
    total = Decimal(entries[-1][1]) if entries else Decimal("2.680005")
    require(all(Decimal("2.680005") <= Decimal(m[1]) < 9 for m in entries)
            and total + CAP/3 < 10, "Spend limit")
    for path in RECORDS.glob(PREFIX + "*/receipt.json"):
        old = json.loads(path.read_text())
        if old["state"] != "rejected":
            require(entries and old["tag"] in phase[:entries[-1].start()],
                    f"Record {old['tag']} in SPEND.md before another launch")
    return total


def check_clock():
    now = time.time()
    require(START <= now < END - 240, "Outside the game launch window")
    require(not os.path.lexists(STOP), "Project STOP file present")
    return now


def guard_args(tag, deadline):
    return [str(HARNESS / "watchdog.py"), "--tag", validate_tag(tag), "--deadline-ts", str(deadline),
            "--stopfile", str(STOP), "--stopfile", str(RECORDS / tag / "STOP"), "--interval", "2"]


def guard_main(tag, deadline):
    # Own Keychain read, with the user's HOME exposed only to /usr/bin/security.
    watchdog.read_key = keychain
    sys.argv = guard_args(tag, deadline)
    try:
        return watchdog.main()
    finally:
        transfer.forget(CACHE / tag)


class Run:
    def __init__(self, c, gpu, minutes):
        require(3 <= minutes <= 20, "Pod duration must be 3 to 20 minutes")
        self.c = c
        self.tag = PREFIX + secrets.token_hex(5)
        self.out = RECORDS / self.tag
        self.out.mkdir(parents=True)
        self.stop = self.out / "STOP"
        self.deadline = min(int(check_clock()) + minutes*60, int(END) - 120)
        self.record = dict(tag=self.tag, gpu=gpu, image=IMAGE, stopAt=utc(self.deadline),
                           diskGB=DISK_GB, state="requesting", podId=None)

    def log(self, event, **values):
        line = {**values, "utc": utc(), "tag": self.tag, "event": event}
        with (self.out / "events.jsonl").open("a") as f:
            print(json.dumps(line, default=str), file=f)
        emit(**line)

    def save(self, **values):
        self.record.update(values)
        temp = self.out / "receipt.tmp"
        temp.write_text(json.dumps(self.record, indent=2, default=str) + "\n")
        temp.replace(self.out / "receipt.json")

    def remaining(self):
        require(not any(os.path.lexists(p) for p in (STOP, self.stop)), "STOP file present")
        os.kill(self.guard, 0)
        left = self.deadline - time.time() - 60
        require(left > 0, "Cleanup reserve reached")
        return left

    def arm(self):
        path = self.out / "watchdog.jsonl"
        since = time.time()
        py = [sys.executable, "-IB"]
        result = subprocess.run([*py, HARNESS / "daemonize.py", path, *py, Path(__file__).resolve(),
                                 "_guard", self.tag, str(self.deadline)], capture_output=True,
                                check=True, timeout=10, env={**os.environ, "POD_SECURITY_HOME": SECURITY_HOME})
        self.guard = int(result.stdout)
        require(self.guard > 1, "Invalid detached PID")
        while time.time() - since < 45:
            self.remaining()
            if path.exists() and path.read_text().endswith("\n"):
                log = json.loads(path.read_text().splitlines()[0])
                require(log["event"] == "armed" and log["pid"] == self.guard and log["ppid"] == 1 and
                        log["tag"] == self.tag and log["deadline_ts"] == self.deadline and
                        log["stopfiles"] == [str(STOP), str(self.stop)] and log["key"] == "present" and
                        log["api"] == runpod_api.REST and log["graphql"] == runpod_api.GRAPHQL and
                        (log["reach"]["rest"] == "rest" or log["reach"]["graphql"] == "graphql") and
                        since - .1 <= log["at"] <= time.time() + .1, "Invalid watchdog confirmation")
                self.log("armed", pid=self.guard, deadline=utc(self.deadline))
                return log["at"]
            time.sleep(.2)
        raise Failure("Watchdog failed to arm promptly")

    def validate(self, pod):
        require(pod["name"] == self.tag and pod["id"] == self.record["podId"], "Pod identity changed")
        require(pod["status"] in ("PROVISIONING", "STARTING", "RUNNING"), "Pod failed to start")
        require(pod["gpu"]["id"] == self.record["gpu"] and pod["gpu"].get("count", 1) == 1 and
                pod["cloud"] == "SECURE" and pod["disk"] == DISK_GB and
                not any((pod.get("mounts") or {}).values()), "Unexpected GPU, cloud or storage")
        stop = dt.datetime.fromisoformat(pod["stopAt"].replace("Z", "+00:00"))
        require(stop.tzinfo and time.time() < stop.timestamp() <= self.deadline,
                "Invalid server stopAt")
        compute = Decimal(str(pod["cost"]))
        rate = compute + self.record["disk_max"]
        self.record["actual_hourly_max"] = rate
        require(compute > 0 and rate <= CAP, "Pod hourly price outside limit")

    def endpoint(self):
        r = self.c.rest("GET", "/pods/" + self.record["podId"])
        if r.status in (None, 404, 429) or r.status >= 500:
            return None
        require(r.status == 200, f"Provisioning GET failed ({r.status})")
        self.validate(r.body)
        if r.body["status"] == "RUNNING":
            return r.body["ssh"]["direct"]

    def create(self, public):
        gpu = self.record["gpu"]
        request = dict(name=self.tag, image=IMAGE, cloud="SECURE", disk=DISK_GB,
                       gpu=dict(id=gpu, count=1, minCudaVersion="12.8"), ports=["22/tcp"],
                       env=dict(PUBLIC_KEY=public), startSsh=True, stopAt=self.record["stopAt"])
        armed = self.arm()
        prices = offers(self.c)
        require(gpu in prices, "GPU unavailable or over cap, check catalog")
        require(not project_pods(self.c), "Another lantern-game2 pod exists")
        total = ledger()
        self.log("preflight", gpu=gpu, spent=total, **prices[gpu])
        require(self.remaining() > 90 and check_clock() - armed < 45, "Stale guard or short window")
        self.started = time.time()
        self.save(spent_before=total, requestedAt=utc(self.started), **prices[gpu])
        self.remaining()
        self.submitted = True
        response = self.c.rest("POST", "/pods", request, timeout=35)
        outcome = runpod_api.classify_create(response)
        self.record.update(http=response.status, outcome=outcome)
        if outcome != "created":
            if response.status in (400, 401, 402, 403, 404, 409, 413, 422, 429):
                self.record["state"] = "rejected"
            raise Failure(f"Creation {outcome} (HTTP {response.status})")
        p = response.body
        require(p.get("name") == self.tag and runpod_api.POD_ID.fullmatch(p["id"]),
                "Missing exact-tag confirmation")
        self.save(state="created", podId=p["id"], createdAt=p.get("createdAt"))
        self.validate(p)
        self.log("created", podId=p["id"], compute=p["cost"], stopAt=p["stopAt"])

    def cleanup(self):
        # A POST timeout can mean the pod exists. Look it up only by the unique
        # name and keep the independent deadline armed if the result is unknown.
        pid = self.record["podId"]
        for delay in (0, 2, 4, 8, 12):
            time.sleep(delay)
            if not pid:
                listed, _ = self.c.list_pods()
                if listed is None:
                    continue
                matches = [p["id"] for p in listed if p.get("name") == self.tag]
                if not matches and self.record["state"] == "rejected":
                    self.stop.touch()
                    self.save(proof={"listed": []})
                    return
                if not matches:
                    continue
                require(len(matches) == 1 and runpod_api.POD_ID.fullmatch(matches[0]),
                        "Unexpected pod list, watchdog remains armed")
                pid = matches[0]
                self.record.update(state="created", podId=pid)
            accepted, _ = self.c.terminate(pid)
            r = self.c.rest("GET", "/pods/" + pid)
            gone = r.status in (404, 410) or (
                r.status == 200 and isinstance(r.body, dict) and r.body.get("id") == pid
                and r.body.get("status") == "TERMINATED")
            if not gone and r.status != 200:
                fallback, _ = self.c.list_pods_gql()
                gone = fallback is not None and all(
                    p["id"] != pid or p["status"] == "TERMINATED" for p in fallback)
            listed, _ = self.c.list_pods()
            left = None if listed is None else [
                p["id"] for p in listed if p.get("name") == self.tag or p.get("id") == pid]
            proof = dict(terminate=accepted, reget=r.status, gone=gone, listed=left)
            self.log("cleanup", podId=pid, **proof)
            if gone and left == []:
                self.stop.touch()
                now = time.time()
                seconds = Decimal(str(now - self.started))
                rate = self.record.get("actual_hourly_max", self.record["hourly_max"])
                self.save(state="terminated", proof=proof, verifiedAt=utc(now),
                          elapsed_minutes=upper(seconds / 60), estimated_usd=upper(rate * seconds / 3600))
                self.log("receipt", **self.record)
                return
        if pid:
            self.stop.touch()
        self.save(state="unconfirmed")
        raise Failure("Termination unconfirmed. Inspect watchdog.jsonl and check list immediately")

    def execute(self, standard):
        self.record.update(standard=standard, spp=128, threads=4)
        src = HERE.parent / "lumen/lumen.cpp"
        require(src.is_file() and not src.is_symlink(), "Missing standalone lumen.cpp")
        source = src.read_bytes()
        require(source, "Empty lumen.cpp")
        self.submitted = False
        with transfer.identity(CACHE, self.tag) as (key, public):
            try:
                self.create(public)
                transfer.bake(self, key, source, standard)
                self.record["baked"] = True
            finally:
                if self.submitted:
                    self.cleanup()
                else:
                    self.stop.touch()


class NoRedirect(urllib.request.HTTPRedirectHandler):
    def redirect_request(self, *args):
        return None


def main():
    global SECURITY_HOME
    SECURITY_HOME = os.environ.get("POD_SECURITY_HOME") or os.environ["HOME"]
    os.environ.clear()
    os.environ.update(PATH="/usr/bin:/bin:/usr/sbin:/sbin", HOME=str(GAME / ".home"), TMPDIR=str(CACHE))
    os.umask(0o077)
    urllib.request.install_opener(urllib.request.build_opener(urllib.request.ProxyHandler({}), NoRedirect))
    if sys.argv[1:2] == ["_guard"]:
        return guard_main(sys.argv[2], int(sys.argv[3]))
    parser = argparse.ArgumentParser(description=__doc__)
    modes = parser.add_subparsers(dest="mode", required=True)
    modes.add_parser("catalog")
    modes.add_parser("list")
    modes.add_parser("billing").add_argument("tag")
    bake = modes.add_parser("bake")
    bake.add_argument("--gpu", required=True)
    bake.add_argument("--std", choices=["c++20", "c++17"], default="c++20")
    bake.add_argument("--minutes", type=int, choices=range(3, 21), default=20)
    args = parser.parse_args()
    if args.mode == "catalog":
        emit(diskGB=DISK_GB, offers=offers(client()))
    elif args.mode == "list":
        emit(pods=project_pods(client()))
    elif args.mode == "billing":
        billing(client(), args.tag)
    else:
        with (CACHE / "lantern-game2.lock").open("a") as lock:
            for sig in (signal.SIGTERM, signal.SIGHUP):
                signal.signal(sig, signal.default_int_handler)
            fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
            check_clock()
            ledger()
            c = client()
            require(not project_pods(c), "A game pod still exists")
            run = Run(c, args.gpu, args.minutes)
            run.execute(args.std)


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (Exception, KeyboardInterrupt) as e:
        # Never echo response bodies, request headers, command lines or secrets.
        emit(error=str(e) if isinstance(e, Failure) else type(e).__name__)
        sys.exit(1)
