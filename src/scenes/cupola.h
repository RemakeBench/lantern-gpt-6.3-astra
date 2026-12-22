#pragma once
#include "kit.h"

namespace lantern {
// Aisle runs toward -Z. Pressure window at Z=0, centred 1.4 m off deck.
// The opening shared with hydroponics is on the Z=2.69 bulkhead.
void cupolaWindow(Kit& k,int frame); // End wall with handles, glazing and sill.
Camera cupolaCamera(int frame);      // Clamped at the last eye pose from 1860.
void cupolaBackdrop(Kit& k,int frame); // Set s.cam first. Includes lights and G-03.
void cupola(Scene& s,int frame);
} // namespace lantern
