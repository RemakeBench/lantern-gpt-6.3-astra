#pragma once
#include "kit.h"

namespace lantern {

enum class Crop { Lettuce, Chard, Basil, Tomato, Vine };

// Shared geometry for every rack. Make one Hydroponics per Kit/frame.
// The supplied poses are local to the current Kit transform.
class Hydroponics {
public:
    explicit Hydroponics(Kit& kit);

    // Floor-centred, +Z faces the aisle. 2.00 X, 2.20 Y, .65 Z.
    // Serial determines the crop mix. Power scales direct and visible grow lights.
    void rack(T pose,int serial,float power=1.f,bool sampleLights=true);
    static constexpr V mistTarget{0,1.04f,.255f};
    static constexpr V lowerTarget{0,.385f,.255f};

    // One loose crop in a net pot, origin is the substrate surface with
    // .075 m of pot and rootlets down to .107 m below it. Supply a supporting
    // opening, radius .046 m.
    void cluster(T pose,Crop species,int seed,float size=1.f);

    // One supported socket using the same lid and trellis as the rack.
    void socket(T pose,bool net=false);

private:
    Kit& k;
    Kit::Assembly frame,cup;
    std::array<Kit::Assembly,5> labels;
    struct Plant { int foliage=-1,water=-1; };
    std::array<std::array<Plant,3>,5> cultivars;
    void plant(T pose,Crop species,int stage);
};
} // namespace lantern
