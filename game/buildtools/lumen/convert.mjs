// Post-process completed RunPod lightmaps. Never renders or traces a scene.
// Usage: node convert.mjs BAKED [PNG_DIR]
import { readFile, mkdir } from 'node:fs/promises'
import { join } from 'node:path'
import { strict as assert } from 'node:assert'

const [src, output] = process.argv.slice(2)
if (!src || process.argv.length > 4) {
  throw Error('Usage: node convert.mjs BAKED [PNG_DIR]')
}
const contract = JSON.parse(await readFile(new URL('./manifest.json', import.meta.url), 'utf8'))
const fromPod = JSON.parse(await readFile(join(src, 'manifest.json'), 'utf8'))
assert.deepEqual(fromPod, contract, 'unexpected bake contract')
const sharp = output ? (await import('sharp')).default : null
if (output) await mkdir(output, { recursive: true })
if (sharp) sharp.concurrency(2)

let total = 0
for (const { file, width, height, depth, bytes } of contract.files) {
  const data = await readFile(join(src, file))
  assert.equal(data.length, bytes, file + ' has the wrong size')
  assert.equal(bytes, width * height * depth * 4)
  total += bytes
  if (sharp) {
    // Stack Z slices vertically, retaining the exact x-fast memory layout.
    // Alpha is an independent data channel even where it equals zero.
    const path = join(output, file.replace(/\.rgba$/, '.png'))
    await sharp(data, { raw: { width, height: height * depth, channels: 4 } })
      .png({ compressionLevel: 9, adaptiveFiltering: true }).toFile(path)
    const check = await sharp(path).ensureAlpha().raw().toBuffer()
    assert.ok(check.equals(data), file + ' failed its PNG round trip')
  }
  console.log(file, width, height, depth, bytes)
}
console.log(total, 'RGBA bytes verified' + (sharp ? ', lossless PNGs verified' : ''))

