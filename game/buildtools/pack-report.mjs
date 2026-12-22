import {readFile,writeFile} from 'node:fs/promises'

const assets=Object.values(JSON.parse(await readFile('studio/static.json','utf8')))
const total=key=>assets.reduce((sum,a)=>sum+a[key],0)
const str=n=>n.toLocaleString('en-US')
const mb=bytes=>(bytes/1e6).toFixed(2)
const dims=a=>a.map(n=>n.toFixed(4)).join(' × ')
const lines=[
  '# Static models for LANTERN',
  '',
  'The '+assets.length+' packed models use **'+mb(total('packedBytes'))+' MB** ('+str(total('packedBytes'))+' bytes), down from '+mb(total('sourceBytes'))+' MB. The GLBs retain '+str(total('triangles'))+' indexed triangles and '+str(total('vertices'))+' vertices, including splits at UV seams. Each contains one static mesh, one opaque material and three embedded images.',
  '',
  '## How to place them',
  '',
  'Source transforms are intact. The source nodes have identity transforms. Apply the listed right-handed roll around Z, followed by yaw around Y, to orient the working side toward +Z in a Y-up scene. The fuselage alone needs a roll. Then translate or scale an outer group. Dimensions below are width × height × depth after the rotation.',
  '',
  '[static.json](static.json) contains all descriptors indexed by model ID. Each descriptor records the original bounds, rotated bounds, roll and yaw in radians, material, vertex attributes and placement anchors. Anchor coordinates are in the rotated model frame before translation, centering or scaling. Points on small controls are measured estimates. Check alignment against the assembled scene.',
  '',
  '| GLB | Role | MB | Vertices | Triangles | Z roll / Y yaw | Facing dimensions | Two-sided |',
  '|---|---|---:|---:|---:|---:|---|---|',
  ...assets.map(a=>'| ['+a.name+'](payload/'+a.name+'.glb) | '+a.role+' | '+mb(a.packedBytes)+' | '+str(a.vertices)+' | '+str(a.triangles)+' | '+a.rollDegrees+'° / '+a.yawDegrees+'° | '+dims(a.facingBounds.size)+' | '+(a.material.doubleSided?'yes':'no')+' |'),
  '',
  '## Geometry and maps',
  '',
  'Three.js GLTFLoader needs MeshoptDecoder. Each asset uses EXT_meshopt_compression, KHR_mesh_quantization and EXT_texture_webp. The source attributes are float32 position, normal and UV0 with a normalized signed-byte tangent and no vertex colors. The UVs stay in [0, 1]. Meshoptimizer reorders vertices and faces for transmission. It preserves the source position, normal and UV precision.',
  '',
  'The source maps are 4096 × 4096. Base color is sRGB JPEG at 2048 × 2048 with full chroma resolution. Tangent-space normal and metallic-roughness are linear 1024 × 1024 maps encoded as lossless WebP after resampling. Most metallic-roughness textures use seven effective bits for roughness in green and metalness in blue. For the distant spine and habitat ring, the metallic-roughness textures use six effective bits and normal textures use seven. The unused red channel is white. No source supplies an occlusion texture. The material retains white base color, unit roughness, metalness and normal scale.',
  '',
  'The conversion keeps the original '+str(total('sourceDegenerates'))+' zero-area faces to preserve connectivity. '+assets.filter(a=>a.repaired.length).map(a=>a.name+' had '+a.repaired.length+' zero-length normals on collinear triangles. Their normal and tangent frames now use the adjacent vertices.').join(' '),
  '',
  '## Checks and limits',
  '',
  'A CPU readback parsed the packed GLBs with the Three.js loader and its bundled Meshopt decoder. Sharp decoded the image bytes in place of a browser bitmap decoder. Every triangle matched the original positions, UVs and winding. The check also measured normal and tangent lengths and orthogonality, verified tangent handedness and checked the bitmap dimensions and color spaces. These checks do not measure frame rate or visual quality.',
  '',
  '**Visual acceptance remains UNVERIFIED for this inventory.** No clay acceptance renders were made during conversion. The descriptions below name the expected functional parts from the source sheets. Orientation estimates use mesh bounds, triangle normals, face locations and samples of the original atlas.',
  '',
  '| Descriptor | Functional parts to inspect | Orientation evidence and placement limits |',
  '|---|---|---|',
  ...assets.map(a=>'| ['+a.name+'](static/'+a.name+'.json) | '+a.parts+' | '+a.orientationEvidence+' '+a.caveat+' |'),
  '',
  '## Reproduction',
  '',
  'Run from the game directory after installing the locked dependencies. Replace gate3 with any static ID in the inventory. Each invocation packs one asset. After packing all assets, the last two commands validate the payload and regenerate the combined descriptor and this report.',
  '',
  '~~~sh',
  'node buildtools/pack-static.mjs gate3',
  'node buildtools/pack-verify.mjs',
  'node buildtools/pack-report.mjs',
  '~~~',
  '',
  'For numeric inspection run node buildtools/pack-axis.mjs gate3 -90 to see area-weighted face and color distributions. Run node buildtools/pack-clearance.mjs rib3 -90 to measure intersections along the proposed through axis.',
  ''
]
await writeFile('studio/STATIC.md',lines.join('\n'))
