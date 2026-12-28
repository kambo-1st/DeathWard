#pragma once
#include "world/CanyonAppearance.hpp"
namespace dw {
template<class Add>
bool visitCanyonPockets(uint32_t seed,int i,const CanyonAppearance::Clearing& before,Add addPocket){
    CliffRandom stream{seed^0xad1f7652U};
    double theta=stream()*3.14159265359;
    const double ux=std::cos(theta),uz=std::sin(theta);
    CliffRandom random{seed^0x6ad81241U^uint32_t(i+1)*0x9e3779b9U};
    const bool swap=(std::abs(uz)>std::abs(ux))!=(random()<.23);
    const double mirror=random()<.5?1:-1;
    const double flip=random()<.5?1:-1;
    auto cut=[&](double u,double v,double w,double h) {
        if(swap){std::swap(u,v);std::swap(w,h);}
        addPocket(CanyonAppearance::Clearing{before.x+u*before.w*mirror,before.z+v*before.h*flip,w*before.w,h*before.h});
    };
    const double bend=random();
    switch(int(random()*3)){
    case 0:
        cut(-.51,-.29,.49,.59+.11*bend);
        cut(-.22,.55,.42,.45);
        cut(.14,-.38,.42+.14*bend,.62);
        cut(.62,.27,.38,.59);
        cut(.68,.72,.26,.26);
        break;
    case 1:
        cut(-.54,-.22,.46,.74);
        cut(-.68,.56,.27,.39);
        cut(.07,.55,.42+.08*bend,.45);
        cut(.5,-.35,.49,.56);
        cut(.7,-.72,.26,.25);
        break;
    default:
        cut(-.56,.33,.44,.61);
        cut(-.36,-.45,.42,.55);
        cut(.57,-.2,.43,.69);
        cut(.33,.63,.3+.11*bend,.37);
        cut(.2,-.68,.47,.29);
        break;
    }
    return swap;
}
}
