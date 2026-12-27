import os
from pathlib import Path
src=Path('src/render')
out=Path(os.environ['TMPDIR'])/'Source'
def change(s,a,b):
    if s.count(a)!=1: raise RuntimeError(a)
    return s.replace(a,b)
s=(src/'CanyonScene.cpp').read_text()
s=change(s,'for (const auto &mesa:crossing.mesas) plateau(mesa);','''for(int n=0;n<2;++n){
            auto mesa=crossing.mesas[n];
            bridgeStudy::move(mesa.surface,n==0?-1:1);
            if(bridgeStudy::choice)for(auto &f:mesa.surface.triangles)for(auto &p:f)if(p.y<.01f)p.y-=.35f;
            plateau(mesa);
        }''')
s=change(s,'''            append(crossingArt::rail(parts,crossing,room),false);
        append(crossingArt::flag(parts,crossing),false);
        append(parts.deck,false,true);''','''        {
            auto r=crossingArt::rail(parts,crossing,room);
            bridgeStudy::move(r,room==CanyonCrossing::West?-1:1);
            append(r,false);
        }
        auto flag=crossingArt::flag(parts,crossing);
        bridgeStudy::move(flag,-1);
        append(flag,false);
        if(bridgeStudy::choice){
            auto sections=bridgeStudy::build(parts,crossing,rock);
            if(!sections.rock.triangles.empty())append(sections.rock,true);
            append(sections.deck,false,true);
            bridgeStudy::move(parts.stairs,-1);
            for(auto& side:stairs)bridgeStudy::move(side,-1);
            bridgeStudy::move(parts.chute,1);
            for(auto& side:chute)bridgeStudy::move(side,1);
        }else append(parts.deck,false,true);''')
(out/'CanyonScene.cpp').write_text('#include "study.hpp"\n'+s)
s=(src/'WesternScene.cpp').read_text()
s=change(s,'{x,y+1.13f,z}','bridgeStudy::lamp(x,y+1.13f,z)')
s=change(s,'{x,y+1.4f,z}','bridgeStudy::lamp(x,y+1.4f,z)')
s=change(s,'const bool cactus=anchor.kind','if(room==C::West||room==C::East)p=add(p,bridgeStudy::shift(room==C::West?-1:1));\n                    const bool cactus=anchor.kind')
s=change(s,'const auto foot=add(arena.rooms[room].center,{x,-.85f,z});','const auto foot=add(add(arena.rooms[room].center,{x,-.85f,z}),bridgeStudy::shift(room==C::West?-1:1));')
(out/'WesternScene.cpp').write_text('#include "study.hpp"\n'+s)
