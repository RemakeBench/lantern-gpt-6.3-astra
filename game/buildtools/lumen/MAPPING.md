# LANTERN interior lighting contract

Use metres in the station's coordinate system. +Y is up and travelling aft means decreasing Z. The baker produces the following tightly packed RGBA8 files. Each starts at byte zero with R, G, B and A, in that order. Offset is `4*(x + width*(y + height*z))`. No headers, premultiplication or padding.

| File | Dimensions | Channels RGB | A |
| --- | --- | --- | --- |
| shell.rgba | 1024 × 3264 | Fixed diffuse lighting at the hull | Ambient visibility |
| aux.rgba | 512 × 1632 | Controllable lighting at the hull | Fraction of this lighting arriving directly |
| air.rgba | 32 × 24 × 408 | Omnidirectional diffuse lighting in the cabin | Ambient visibility |
| auxair.rgba | 32 × 24 × 408 | Controllable lighting in the cabin | Direct fraction |
| cockpit.rgba | 32 × 20 × 24 | Tug interior in camera space | Ambient visibility |

## Sampling

In Three use DataTexture / Data3DTexture with RGBAFormat and UnsignedByteType. Use NoColorSpace, flipY=false, premultiplyAlpha=false, ClampToEdgeWrapping, LinearFilter both ways, generateMipmaps=false, needsUpdate=true. Raw files avoid colour transforms in image loaders. PNGs are optional. If using image elements to load RGBA, beware of browsers premultiplying the RGB by alpha and losing data.

- **Shell and aux** share UVs. Choose face 0 floor, 1 ceiling, 2 left (x = −2), 3 right (x = +2). Prefer a per-mesh constant or a split by dominant surface at build time. For floor/ceiling set `t=.5+x/4`, for either wall use `t=.5+y/3.2`. Sample `uv=((face+clamp(t,.004,.996))*.25,clamp(-z/51,0,1))`. The texture's first row is the docking lock. Side walls are projected to the visible locker fronts. The floor and ceiling have no baked receiver albedo.
- **Air and auxair** share UVW. Use `uvw=(.5+x/4,.5+y/3.2,-z/51)` for props, characters, displaced surfaces and the hatch. Spatial trilinear filtering is sufficient. This field is a spherical mean of incident radiance, intended to set local diffuse fill. Runtime normal mapping, specular and animated keys give it direction.
- **Cockpit** uses camera space. Use `uvw=(.5+viewX/2,(viewY+.8)/1.25,-viewZ/1.5)`, where the camera looks down −Z.
- Decode each RGB independently with `4*rgb*rgb` in linear space. Values are white Lambertian response (incident irradiance divided by π). Start at `lit = decode(base.rgb) + gain * decode(aux.rgb)`, `gain=1` at nominal power. Feed `lit*π` to Three's irradiance input or use `albedo*lit` as diffuse colour in a custom node. Expose and tone-map after adding real-time light. If adding full real-time diffuse from the same practical, remove its direct share with `decode(aux.rgb)*(1-aux.a)` locally. For small accent lights retain most of it.
- Visibility alpha is linear, 1 = open. Direct and bounced paths already test shadows. Use this alpha to shade additional ambient fill, or apply a light contact factor such as `mix(.7,1,base.a)` to the ambient result. Combine with material AO carefully.
- Suit lamp, G-03 optics, tablet and moving lights are absent from the bake. The cockpit excludes direct sunlight. The controllable shell and air layers include sun through the transfer ports, red emergency lights, the gold threshold light, and grow lights. A ray's lighting circuit is assigned by the emitter. Illumination from a circuit fades out at receiver positions beyond its room.

A suggested gain in shader pseudocode follows. Use the flight's power for red, a small ripple around 1 for grow and an optional sun gain for transferred daylight. The tiny remaining threshold light after opening simulates spill from the garden. The door itself can use the air probes sampled at z = −29.8, or the garden side at −30.2.

```glsl
float d = -worldPosition.z;
float gain = mix(sunGain, power, smoothstep(12.8,13.4,d));
gain = mix(gain, mix(1.,.22,door), smoothstep(21.4,22.95,d));
gain = mix(gain, growGain, smoothstep(29.90,30.10,d));
```

## Matching scenic geometry

| Zone | Placement |
| --- | --- |
| All | x = ±2, y = ±1.6. Pressure collars at z = −13, −23, −30, −46. Straight panels on a 2 m cadence measured from z = 0, floor and ceiling split at x = 0. Rail centres x = ±1.62, y = −.32, z = −1 to −29 except for the right gap between −15 and −21. |
| Transfer | Six ports on the **right**. Inner light plane x = +1.8, y = .72, z = −1, −3, −5, −7, −9, −11. First three apertures are 1.02 m wide along z × .40 m high, with a thin horizontal blind rod at centre. Last three are round, radius .285 m. Travel direction of all shafts is proportional to (−1,−.60,−.186). Floor contact at x ≈ −2.07, so the last part wraps onto the left lockers at x ≈ −1.8, y ≈ −1.44, z ≈ portZ−.67. For wide ports use two shafts starting with (dy,dz) offsets (−.111,−.116) and (+.064,+.162). A warm egress light sits at (0,1.34,−2*i+.247), i = 1…6. |
| Avionics | Eight cabinets each side, fronts at x = ±1.71 around z = −13.74−1.227*i (i = 0…7). Six drawer centres y = −1.099+.437*j. Main red strips at x = ±1.542, y = 1.29, z = −14.84, −18.59, −21.59, length 1.63 m along Z. Red markers at x = ±1.664, y = .606 on the same centres. Keep the right recorder recess at z = −18 clear. |
| Service way | Floor guide line at x = .22, y ≈ −1.56 from z = −21.2 to −29.94. The brightest leak under 05 is centred at (0,−1.40,−29.76) with its long dimension along X. Twin cold inspection fixtures at (±1.811,1.09,−28.875). |
| Garden | 8 bays per side, z = −31.02−1.977*i, i = 0…7, aisle edge at x ≈ ±1.22. Three tray heights y = −1.212+.888*j. Grow bars centred at (±1.51,trayY+.735,bayZ), length 1.65 m along Z. Ceiling service fixtures at (0,1.31,−32.66−2.12*i), i = 0…3, the third nearly dead and fourth cooler. |
| Cupola | Window at z = −51. Cool side fixture at (−1.838,.519,−49.691). Warm strips overhead at (−.426,1.16,−48.694) and (0,1.076,−47.244), with a doorway spill at (.41,.474,−45.978). |

The placements adapt the original LANTERN film to the game's pressure tube, extra bays and aligned rail positions. Exact linear powers, sizes, film source references and per-zone adaptations are in the C++ source.
