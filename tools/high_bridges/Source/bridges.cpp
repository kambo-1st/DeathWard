#include "study.hpp"
#include <iostream>
namespace dw::bridgeStudy{
constexpr Color oak{102,52,37,255},pine{188,112,55,255},iron{56,34,42,255};
constexpr Vector3 up{0,1,0},side{0,0,1};
Vector3 lamp(float x,float y,float z){return add({x,y,z},shift(x>0 ? 1:-1));}
struct Builder {
    Geometry geometry;
    const Parts& parts;
    const std::vector<Triangle>& rock;
    CliffRandom rng{72153};
    int boards=0;
    template<class Fit>void piece(const Section& part,Fit fit,Color tint){
        for(const auto& f:part.triangles)geometry.deck.add(fit(f[0]),fit(f[1]),fit(f[2]),tint);
    }
    void beam(Vector3 a,Vector3 b,float w,float d,Color tint){
        auto v=sub(b,a),center=mul(add(a,b),.5f);
        auto u=unit(Vector3CrossProduct(v,std::abs(unit(v).y)>.92f ? side:up));
        auto n=unit(Vector3CrossProduct(u,v));
        piece(parts.upright,[&](Vector3 q){
            return add(center,add(mul(v,q.y),add(mul(u,w*q.x),mul(n,d*q.z))));
        },tint);
    }
    void boulder(Vector3 p,Vector3 size,Color tint,float yaw=0){
        auto fit=[&](Vector3 q){return add(p,rotateY({q.x*size.x,q.y*size.y,q.z*size.z},yaw));};
        for(auto f:rock)geometry.rock.add(fit(f[0]),fit(f[1]),fit(f[2]),tint);
    }
    void landing(Vector3 c){
        // Use the same height bands and cliff palette as the two main mesas.
        constexpr float levels[]={0,.26f,.38f,.49f,.78f,.89f,1},widths[]={.67f,.39f,.42f,.18f,.24f,.2f,0};
        constexpr unsigned colors[]={0x9b402b,0xc55833,0x9d3925,0xc95f35,0xe17a40,0xf4914c};
        constexpr int count=17;
        Vector3 rim[count][7];
        for(int i=0;i<count;++i){
            const float a=2*Pi*i/count,r=3.27f+float(rng()-.5)*.58f+.16f*sinf(3*a+c.x);
            float drift=.7f+.67f*rng(),v=(rng()-.5f)*.1f;
            for(int j=0;j<7;++j){
                float size=r+drift*widths[j];
                rim[i][j]={c.x+cosf(a)*size,j?c.y*(levels[j]+(j==6?0:v)):-.35f,c.z+sinf(a)*size*((c.x<0 && sinf(a)<0)?1.46f:.98f)};
            }
        }
        auto& m=geometry.rock;
        for(int i=0;i<count;++i){
            auto a=rim[i],b=rim[(i+1)%count];
            for(int j=0;j<6;++j) {
                float gain=.88f+.19f*rng();
                m.add(a[j],a[j+1],b[j+1],cliffPalette(colors[j]),gain);
                m.add(a[j],b[j+1],b[j],cliffPalette(colors[j]),gain+.025f);
            }
            m.add(c,b[6],a[6],cliffPalette(0xf4a559),.986f+.025f*rng());
        }
        if(c.x<0){
            boulder(add(c,{-.64f,.38f,-3.17f}),{2.72f,2.38f,2.09f},cliffPalette(0xd05d35),.47f);
            boulder(add(c,{.64f,.29f,-3.13f}),{1.46f,1.63f,1.56f},cliffPalette(0xb24e2d),.44f);
            boulder(add(c,{-1.36f,.14f,-2.13f}),{.97f,.74f,.91f},cliffPalette(0xcf6034));
            boulder(add(c,{.18f,.06f,-2.21f}),{.75f,.63f,.78f},cliffPalette(0xe17a40),1.2f);
            boulder(add(c,{.67f,.02f,-1.92f}),{.47f,.32f,.38f},cliffPalette(0xd05d35));
        }else{
        boulder(add(c,{.3f,.23f,-2.36f}),{1.35f,1.18f,1.06f},cliffPalette(0xd05d35),.52f);
        boulder(add(c,{-.56f,.08f,-2.46f}),{.72f,.52f,.65f},cliffPalette(0xde7541));
        boulder(add(c,{1.14f,.02f,-1.99f}),{.6f,.37f,.54f},cliffPalette(0xac462d));
        // A short outer guard on the blind edge of the landing.
        Vector3 last;
        for(int i=0;i<4;i++){
            const float a=3.97f+i*.54f;
            auto p=add(c,{2.81f*cosf(a),0,2.77f*sinf(a)});
            beam(add(p,{0,-.17f,0}),add(p,{0,.93f,0}),.19f,.19f,oak);
            if(i)for(float y:{.33f,.76f})beam(add(last,{0,y,0}),add(p,{0,y,0}),.115f,.135f,pine);
            last=p;
        }
        }
        for(auto p:{Vector3{1.7f,.28f,3.8f},Vector3{1.02f,.09f,4.2f},Vector3{2.8f,.18f,3.08f}}){
            float s=p.y*3+.68f;
            p.x*=c.x<0?-1.f:1.f; boulder(add({c.x,0,c.z},p),{s,s*.81f,s*.9f},cliffPalette(0xc25430),s);
        }
    }
    // A real board at every station. The outer plank ends are skewed flush with the cliff edge.
    void span(Vector3 a,Vector3 b,bool west,bool east){
        float len=length(horizontal(sub(b,a)));
        auto dir=unit(horizontal(sub(b,a))),right=Vector3{-dir.z,0,dir.x};
        float sag=choice==3?.035f:std::min(.34f,len*.022f);
        auto at=[&](float x,float offset=0,float dy=0){
            float lo=west?.02f:1.76f,hi=east?.02f:1.76f;
            float t=std::clamp((x-lo)/(len-lo-hi),0.f,1.f);
            auto p=add(a,mul(dir,x));
            p.y=std::lerp(a.y,b.y,t);
            p.y+=dy-sag*sinf(Pi*t);
            const float ease=std::min(west?x:100.f,east?len-x:100.f);
            auto cross=unit(Vector3Lerp(side,right,std::clamp(ease/4.55f,0.f,1.f)));
            return add(p,mul(cross,offset));
        };
        int n=std::lround((len+.6f)/.42f);
        float pitch=(len+.6f)/n;
        std::cout<<"Span "<<choice<<" length "<<len<<" boards "<<n<<" pitch "<<pitch<<std::endl;
        boards+=n;
        for(int i=0;i<n;++i){
            const float x=-.30f+pitch*(i+.5f),w=3.32f+.21f*rng();
            constexpr Color wood[]={{180,105,53,255},{188,112,55,255},{161,86,42,255},{195,122,67,255},{186,109,53,255}};
            piece(parts.tread,[&](Vector3 p){
                return at(x-p.z*pitch*.98f,w*p.x,.19f*p.y-.064f);
            },wood[int(rng()*5)]);
            for(int s:{-1,1}){
                const auto bolt=at(x,s*1.28f,.044f);
                piece(parts.bolt,[&](Vector3 p){return add(bolt,{p.x*.094f,p.y*.03f,p.z*.094f});},iron);
            }
        }
        int bays=std::max(2,int(std::round(len/(choice==3?3.05f:2.55f))));
        for(float z:{-1.56f,1.56f}){
            for(int j=0;j<=bays;++j){
                float x=len*j/bays,xx=len*(j+1)/bays;
                bool end=!j || j==bays;
                float w=end?.25f:.185f;
                beam(at(x,z,-.52f),at(x,z,end?1.13f:1.04f),w,w,oak);
                beam(at(x,z,.83f),at(x,z,.96f),w+.035f,w+.035f,iron);
                if(end)beam(at(x,z,.12f),at(x,z,.28f),.285f,.285f,iron);
                if(j==bays)break;
                beam(at(x,z,.87f),at(xx,z,.87f),.185f,.13f,pine);
                if(choice!=4)beam(at(x,z,.43f),at(xx,z,.43f),.123f,.116f,oak);
                beam(at(x,z,-.34f),at(xx,z,-.34f),.28f,.36f,oak);
                if(choice==3){
                    beam(at(x,z,.12f),at((x+xx)/2,z,.86f),.105f,.125f,pine);
                    beam(at((x+xx)/2,z,.86f),at(xx,z,.12f),.105f,.125f,pine);
                }
            }
            if(choice==3)continue;
            // Each support is anchored into the adjacent rock.
            float arm=std::min(3.75f,len*.35f);
            for(int sign:{1,-1}){
                float x=sign==1?0:len;
                beam(at(x-sign*.4f,z,-2.04f),at(x+sign*arm,z,-.34f),.26f,.3f,oak);
                beam(at(x+sign*arm*.42f,z,-1.32f),at(x+sign*arm*.42f,z,-.27f),.22f,.2f,pine);
            }
            if(len>12.f){
                beam(at(arm,z,-.4f),at(len-arm,z,-.4f),.24f,.42f,oak);
                for(int j=0;j<bays;++j){
                    float x=len*j/bays,xx=len*(j+1)/bays;
                    beam(at(x,z,-1.04f),at(xx,z,-1.04f),.16f,.18f,oak);
                    beam(at(x,z,j%2?-.4f:-1.04f),at(xx,z,j%2?-1.04f:-.4f),.13f,.145f,pine);
                }
            }
        }
        if(choice!=3)return;
        // Trestle bents remain on either side of the road.
        for(int k:{2,bays-2}){
            float x=len*k/bays;
            beam(at(x,-1.98f,-.57f),at(x,1.98f,-.57f),.36f,.3f,pine);
            for(int s:{-1,1}){
                auto foot=at(x,s*1.84f);foot.y=-.09f;
                beam(foot,at(x,s*1.39f,-.48f),.33f,.34f,oak);
                auto crossbar=at(x,-s*1.4f,-.66f);
                beam(add(foot,{0,.32f,0}),crossbar,.185f,.2f,pine);
                boulder(add(foot,{0,.18f,0}),{1.18f,.77f,1.09f},cliffPalette(0x9b402b),.44f);
                for(int d:{-1,1}){
                    beam(add(foot,{0,.59f,0}),at(x+d*2.52f,s*1.55f,-.28f),.24f,.28f,oak);
                }
            }
        }
    }
};
Geometry build(const Parts& parts,const C& crossing,const std::vector<Triangle>& rock){
    Builder b{{},parts,rock};
    Vector3 a=add({-6,crossing.height(C::West),0},shift(-1)),z=add({6,crossing.height(C::East),0},shift(1));
    if(choice==2){
        Vector3 c={5.65f,3.39f,-5.42f};
        b.landing(c);
        auto edge=[&](Vector3 p){return add(c,mul(unit(horizontal(sub(p,c))),2.12f));};
        b.span(a,edge(a),true,false);
        b.span(edge(z),z,false,true);
    }else if(choice==5){
        Vector3 l={-6.02f,3.69f,-3.35f},r={5.85f,3.35f,-5.86f};
        b.landing(l);
        b.landing(r);
        auto edge=[&](Vector3 c,Vector3 p){return add(c,mul(unit(horizontal(sub(p,c))),2.12f));};
        b.span(a,edge(l,a),true,false);
        b.span(edge(l,r),edge(r,l),false,false);
        b.span(edge(r,z),z,false,true);
    }else b.span(a,z,true,true);
    return std::move(b.geometry);
}
}
