#include "SurvivalAvatarModel.h"
#include <iostream>
#include <iomanip>
/** Probe the real production avatar formula at arbitrary points for parity tests. */
int main() {
    int body,field,v; double side,front,z;
    std::cout << std::setprecision(17);
    while (std::cin >> body >> field >> v >> side >> front >> z) {
        SurvivalAvatar::Profile neutral; neutral.Set(SurvivalAvatar::Body,body);
        auto edited=neutral; edited.Set(field,4+v);
        auto a=SurvivalAvatar::Fit(neutral,side,front,z);
        auto b=SurvivalAvatar::Fit(edited,side,front,z);
        double scale=neutral.Cm()/(body?174.813:160.542);
        std::cout<<(b.Y-a.Y)/scale/100<<' '<<-(b.X-a.X)/scale/100<<' '<<(b.Z-a.Z)/scale/100<<'\n';
    }
}
