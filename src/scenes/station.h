#pragma once
#include "kit.h"

namespace lantern {
// Measured from the centre of the mating face in metres. Ship approaches down
// -Z, so +X is pilot's right, +Y up. Supply an existing Kit, then push/pop a
// transform around these calls to position the station in another set.
constexpr float dockEyeZ=3.95f;   // contact, +.22 m above the docking axis
constexpr float stationRingZ=-35.f;
constexpr float stationDishZ=-110.f;
constexpr float stationDishRadius=32.f;
void stationDock(Kit&,int frame);     // Lock, lights, tunnel and airlock, z=-9..+.34
void stationMirror(Kit&,int frame);   // Dish alone at its local vertex, faces +Z
void stationFacet(Kit&);              // One optical cassette with its three adjusters
T stationMirrorPose();                // Local dish vertex and axis in dock space
void stationPlant(Kit&,int frame);    // Includes stationDock, stationMirror, all supports
void stationTug(Kit&,int frame);      // Pulls toward +Z, tractor jets diverge 48° from −Z
void exterior(Scene&,int frame);      // Full opening or finale with its own Kit and lighting
}
