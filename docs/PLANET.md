# Orbital photography

`src/planet.h` places a 6,371 km spherical Earth in a fixed world-space direction. `src/planet.cuh` evaluates radiance for a normalized ray on CUDA or in a CPU smoke test. Neither file reads assets.

## Shot setup

Set the reference orientation to the camera's middle pose. Keep it constant during the shot so the Earth stays put when the camera pans. Interpolate `t` from zero to one over the shot.

```cpp
Orbit orbit;
orbit.forward = norm(midTarget - midEye);
orbit.up = midUp;
orbit.hfov = 48;
orbit.horizon = .31f;
orbit.bank = 8;
orbit.stormX = .67f;
orbit.stormY = .78f;
orbit.stormWidth = .41f;
orbit.sunX = .77f;
s.sunDir = placeEarth(s.planet, EarthShot::Day, t, orbit);
s.sun = V(3.5f, 3.47f, 3.35f) * s.planet.sunVisibility;
s.cam.exposure = 1;
```

- `hfov` and `bank` are degrees. Positive bank slopes the limb down to camera right. The horizontal field of view and a 16:9 image determine the projection.
- `horizon` is the fraction down the image where the limb crosses the centre line. `stormX`, `stormY` give a focus point below the limb, measured from the upper left. `stormWidth` is a nominal diameter as a fraction of frame width. Wisps extend beyond it. A sphere naturally foreshortens the far side of the storm.
- `altitude` defaults to 580 km. Higher orbits show more curvature. `driftKm` moves the terrain and weather by 54 km by default. The clock and positions are analytic functions of the requested frame.
- `sunX` places the sunrise laterally along the limb. Adjust this or the bank to clear the station silhouette. The sun crosses the limb at about 37 percent of this shot. The title can sit in the black-sky area.
- `EarthShot::Day` and `EarthShot::Dock` use hard light from upper right. To suppress a second view of the storm in docking, set `s.planet.storm = 0` after placement. `s.planet.gain` scales the environmental radiance independently of direct illumination.
- `EarthShot::Dusk` sweeps the terminator across the cupola view. Its sun visibility decreases to zero. Add motivated interior practicals and keep any reflected fill low.
- `EarthShot::Sunrise` returns a grazing backlight. Multiply direct lighting by `s.planet.sunVisibility` and consider a warmer key while the disk is rising.
- `testPlanet(Planet&)` initializes the day test at t = 0.5 for a camera facing down negative Z with horizontal field of view 48 degrees, positive Y up.

## Sampling

`sky(s.planet, ray, s.sunDir, angularFootprint, detail)` returns linear RGB. A useful footprint in radians is `2*tanf(rad(hfov)*.5f)/width`. Detail 1 evaluates the camera image. Detail 2 broadens the filter to about .01 radians for rough reflection probes. Detail 0 gives a cheap indirect diffuse approximation with no solar disk.

The atmosphere integrates Rayleigh and Mie extinction and in-scattering with separate exponential scale heights, nine nonuniform samples on each visible half chord and per-sample solar attenuation. Coasts, rivers, cities, terrain and cloud systems use rotated multi-scale fields in a local tangent chart. The water reflects the solar source with a microfacet lobe.

The aurora curls back over the night side in two folds. At a fold, a ray can cross the far wall, the return and the near wall of the same curtain. Density, height and filament spacing vary along its length. On the ground, coastal settlements and river towns connect through a network of warped arterial and feeder roads. The final shot keeps one stretch of the coast darker under the title. The change is fixed in geographic coordinates so the lights move with the terrain.

The daylight cyclone integrates seven spherical slices between 5.9 and 16.2 km above sea level. Differential angular shear pulls two cloud fields into spiral rain bands. A spatially varying cloud top gives the eyewall an irregular lip. Each slice samples the water content along a second path toward the sun, so convective towers shade the cloud beneath them. The filter covers the projected depth of each slice at grazing angles. Low cumulus varies from scattered towers to broad cloud banks. Three cirrus samples and a slower outflow of ice above the storm complete the weather.

This is a cinematic approximation. The coastline is invented, total path length through cloud is estimated with discrete layers, and airglow, aurora and lens diffraction are analytic effects. The environment assumes the scenes stay close to their reference orbit. It does not simulate a globe circumnavigation or atmospheric multiple scattering.
