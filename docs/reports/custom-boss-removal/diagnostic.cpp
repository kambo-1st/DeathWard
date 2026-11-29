#include "combat/Simulation.hpp"
#include <iostream>
using namespace dw;
int main(){
 for(auto witness:{WitnessAccount::None,WitnessAccount::Rourke})for(uint64_t seed:{0,1,2,3})for(int f=0;f<ExpeditionPlan(seed).floorCount;++f){
  Simulation s(seed,1,{},MissionTheme::Canyon,true,false,witness,f);auto &a=s.arena;
  for(auto &p:a.passages){p.locked=false;p.sealed={false,false};}a.rebuildWalls();
  for(int i=0;i<a.roomCount();++i){const auto&r=a.rooms[size_t(i)];
   if(!a.path(r.center,r.objective,.48f).empty())continue;
   std::cout<<"PATH seed="<<seed<<" f="<<f<<" witness="<<int(witness)<<" room="<<i<<" kind="<<int(r.kind)<<" center="<<r.center.x<<','<<r.center.z<<" objective="<<r.objective.x<<','<<r.objective.z<<" blocked="<<a.blocked(r.center,.48f)<<','<<a.blocked(r.objective,.48f)<<'\n';
   for(const auto&p:a.breakables)if(sphereBox(r.center,.48f,p.bounds)||sphereBox(r.objective,.48f,p.bounds))std::cout<<" prop="<<int(p.kind)<<" at="<<p.rewardPosition.x<<','<<p.rewardPosition.z<<'\n';
  }
  const auto at=s.rewardPosition(s.finalRoom());if(a.blocked(at,1.1f)||distance(at,a.exit)<4||distance(at,a.rooms.back().objective)<4)std::cout<<"REWARD seed="<<seed<<" f="<<f<<" witness="<<int(witness)<<" boss="<<monsterIdText(a.profile.bossMonster)<<" blocked="<<a.blocked(at,1.1f)<<" exit="<<distance(at,a.exit)<<" objective="<<distance(at,a.rooms.back().objective)<<'\n';
 }
}
