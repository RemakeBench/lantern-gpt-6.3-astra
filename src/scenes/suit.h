#pragma once
#include "kit.h"

namespace lantern {

// All points and vectors use the Kit's current parent frame. Units are metres.
// true = right hand. Put root at or just behind the elbow, off screen.
struct SuitMotion {
    V velocity{};       // grasp centre, edge or index tip delta / frame
    V angular{};        // rotation vector around that point, radians / frame
    V rootVelocity{};   // absolute elbow delta / frame in this parent
    V thumbDelta{};     // tablet thumb delta relative to a rigid moving tablet
    float curlDelta=0;  // change of curl / frame
};

// centre lies on a shaft. axis points along it towards the index finger.
// wristDir points back towards the operator, projected perpendicular to axis.
// curl 0 is the open approach, 1 the closed grip. 18–24 mm radius.
// Allow 63 mm of shaft on either side of centre. For a vertical stick, use
// axis +Y and wristDir +Z. Right palm sits on +X, left on -X.
void suitGrip(Kit& k,bool right,V root,V centre,V axis={0,1,0},float radius=.021f,
              float curl=1,V wristDir={0,0,1},SuitMotion motion={});

// edge is on the outside edge of the tablet, half-way through its thickness.
// front faces the operator. up points along the edge towards the index finger.
// thumbContact is the desired point on the soft thumb pad, e.g. top of a key.
// Set the contact 16–48 mm inboard of edge, 10–50 mm above, on or just above
// the front surface. Move that point for hovering, pressing and releasing.
void suitTablet(Kit& k,bool right,V root,V edge,V front,V up,float thickness,
                V thumbContact,SuitMotion motion={});

// Index fingertip reaches the specified point along direction, with the
// remaining three fingers curled by curl. thumbSide points towards the index
// from the little finger, e.g. +Y for a vertical handshake.
void suitReach(Kit& k,bool right,V root,V indexTip,V direction={0,0,-1},
               V thumbSide={0,1,0},float curl=.25f,SuitMotion motion={});

} // namespace lantern
