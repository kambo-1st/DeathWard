#include "combat/Simulation.hpp"
#include <iostream>
#include <iomanip>
using namespace dw;
void point(Vector3 p){std::cout<<p.x<<','<<p.y<<','<<p.z<<';';}
void box(Box b){point(b.min);point(b.max);}
int main(){
 std::cout<<std::setprecision(9);
 for(uint64_t seed:{4,6,42})for(int floor:{0,3,4}){
  if(floor>=ExpeditionPlan(seed).floorCount)continue;
  Simulation s(seed,1,{},MissionTheme::Canyon,true,false,WitnessAccount::None,floor,ExpeditionPacing::Compact,
     defaultMechanics(),1.1f,7,9,.26f);
  std::cout<<"FLOOR "<<seed<<' '<<floor<<' '<<s.arena.roomCount()<<'\n';
  for(const auto &r:s.arena.rooms){
   // Compare the old specialist slot with its intentionally vacant replacement.
   std::cout<<int(r.kind==RoomKind::Service?RoomKind::Empty:r.kind)<<' ';
   point(r.center);point(r.entry);point(r.exit);point(r.objective);box(r.bounds);
   for(const auto &b:r.floors)box(b);std::cout<<" obstacles ";for(const auto &b:r.obstacles)box(b);
   std::cout<<" links ";for(auto p:r.passages)std::cout<<p<<',';std::cout<<'\n';
  }
  for(const auto &p:s.arena.passages){std::cout<<p.rooms[0]<<','<<p.rooms[1]<<','<<p.locked<<','<<p.secret<<';';point(p.from);point(p.to);box(p.floor);std::cout<<'\n';}
  std::cout<<"walls ";for(const auto &b:s.arena.walls)box(b);std::cout<<'\n';
 }
}
