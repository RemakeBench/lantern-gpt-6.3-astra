#pragma once
#include "kit.h"

namespace lantern {

// All poses and targets are relative to the current Kit, +Z forward, +Y up.
// Origin is between the treads at floor level. Neutral optical centre in body space.
inline constexpr V robotHead{-.052f,.800f,.026f};

// Beats 5 and 6 use absolute film frames. Gaze automatically finds k.s.cam.eye.
// Garden: place a rack on the robot's +X side with a middle shelf target
// at approximately (.85,1.04,0) in body space. Pass rack * Hydroponics::mistTarget.
void gardenRobot(Kit& k,int frame,T base,V mistTarget,float lampScale=1.f);

// Cupola: give the final resting pose and distance travelled forward in metres.
// Robot approaches along its +Z, turns to look at the viewer then at windowTarget.
// A distance of 0 parks it for prop studies. Use a flat deck and no duplicate move.
T cupolaRobotPose(int frame,T stop,float distance=2.4f);
void cupolaRobot(Kit& k,int frame,T stop,V windowTarget,float distance=2.4f,float lampScale=1.f);

} // namespace lantern
