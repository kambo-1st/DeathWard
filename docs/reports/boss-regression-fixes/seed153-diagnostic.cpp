#include "combat/Simulation.hpp"
#include <iostream>
#include "world/ShopCartGeometry.hpp"
#include <queue>
#include <map>
using namespace dw;
void scan(const Arena&a,Vector3 from,Vector3 target,float step,bool coarse){
 std::set<FloorCell> cells;if(coarse)cells=a.floorCells;else{const auto&r=a.rooms[8];for(int x=int(r.bounds.min.x/step)-3;x<int(r.bounds.max.x/step)+3;++x)for(int z=int(r.bounds.min.z/step)-3;z<int(r.bounds.max.z/step)+3;++z)cells.insert({x,z});}
 auto point=[&](FloorCell c){return Vector3{(c.first+.5f)*step,from.y,(c.second+.5f)*step};};
 std::set<FloorCell> starts,goals,visited;std::queue<FloorCell> q;
 for(auto c:cells){auto p=point(c);if(a.blocked(p,.48f))continue;if(distance(from,p)<=6&&a.clear(from,p,.48f)){starts.insert(c);q.push(c);visited.insert(c);}if(distance(target,p)<=6&&a.clear(target,p,.48f))goals.insert(c);}
 int reached=0;while(!q.empty()){auto c=q.front();q.pop();if(goals.contains(c))++reached;for(auto d:{FloorCell{1,0},FloorCell{-1,0},FloorCell{0,1},FloorCell{0,-1}}){FloorCell n{c.first+d.first,c.second+d.second};if(!cells.contains(n)||visited.contains(n)||a.blocked(point(n),.48f)||!a.clear(point(c),point(n),.48f))continue;visited.insert(n);q.push(n);}}
 std::cout<<"step="<<step<<" starts="<<starts.size()<<" goals="<<goals.size()<<" reached="<<reached<<" visited="<<visited.size()<<'\n';
 for(auto c:goals)std::cout<<"goal "<<point(c).x<<','<<point(c).z<<" distance="<<distance(target,point(c))<<" reached="<<visited.contains(c)<<'\n';
}
int main(){Simulation s(153,1,{},MissionTheme::Canyon,true,false,WitnessAccount::Rourke,2);auto&a=s.arena; for(auto&e:s.rooms[8].residents)std::cout<<"ACTOR "<<monsterIdText(e.monster)<<" at="<<e.position.x<<","<<e.position.z<<" radius="<<e.radius<<std::endl;for(auto&p:a.passages){p.locked=false;p.sealed={false,false};}a.rebuildWalls();const auto from=a.rooms[8].entry,to=shopCartGeometry::reviewStart(a.rooms[8].center);
 std::cout<<"from_y="<<from.y<<" target_y="<<to.y<<" self_clear="<<a.clear(to,to,.48f)<<" water="<<a.canyon->waterClear(to,to,.48f)<<" walls="<<a.walls.size()<<" bodies="<<a.movementBodies.size()<<'\n';
 for(int n=-1;n<8;++n){auto p=to;p.y=.12f;if(n>=0)p=add(p,rotateY({.48f,0,0},float(n)*Pi/4));auto h=a.canyon->trace(p,p);std::cout<<"offset="<<n<<" h="<<a.canyon->height(p.x,p.z)<<" hit="<<h.hit<<'\n';}
 for(size_t n=0;n<a.walls.size();++n)if(segmentBox(to,to,a.walls[n],.48f).hit){auto b=a.walls[n];std::cout<<"WALL n="<<n<<" min="<<b.min.x<<','<<b.min.y<<','<<b.min.z<<" max="<<b.max.x<<','<<b.max.y<<','<<b.max.z<<" sphere="<<sphereBox(to,.48f,b)<<'\n';}
 for(size_t n=0;n<a.movementBodies.size();++n)if(segmentBox(to,to,a.movementBodies[n],.48f).hit){auto b=a.movementBodies[n];std::cout<<"BODY n="<<n<<" min="<<b.min.x<<','<<b.min.y<<','<<b.min.z<<" max="<<b.max.x<<','<<b.max.y<<','<<b.max.z<<" sphere="<<sphereBox(to,.48f,b)<<'\n';}
 std::cout<<"before path="<<a.path(from,to,.48f).size()<<" clear="<<a.clear(from,to,.48f)<<" endpoints="<<a.blocked(from,.48f)<<','<<a.blocked(to,.48f)<<" room="<<a.roomAt(to)<<'\n';scan(a,from,to,2,true);scan(a,from,to,.5,false);
 a.movementBodies.clear();std::cout<<"without bodies path="<<a.path(from,to,.48f).size()<<std::endl; a.breakables.clear();a.rebuildWalls();std::cout<<"without breakables path="<<a.path(from,to,.48f).size()<<" clear="<<a.clear(from,to,.48f)<<'\n';
}
