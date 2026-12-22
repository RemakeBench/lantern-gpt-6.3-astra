#include "shots.h"
#include <stdexcept>

namespace lantern {
void buildScene(Scene& s,int f) {
    if (f<1 || f>2250) throw std::out_of_range("LANTERN requires frame 1 through 2250");
    if (f<=300) return exterior(s,f);
    if (f<=600) return cockpit(s,f);
    if (f<=900) return passage(s,f);
    if (f<=1200) return recorder(s,f);
    if (f<=1560) return garden(s,f);
    if (f<=1860) return cupola(s,f);
    if (f<=2040) return choice(s,f);
    exterior(s,f);
}
}
