#define main oldMain
#include "tests/charger_variant_tests.cpp"
#undef main
int main(){
 for(int policy=0;policy<3;++policy){
 auto s=fixture();const auto id=spawn(s,monsterId(23,3));s.godMode=false;s.dynamite=0;
 for(int n=0;n<3600&&s.findEnemy(id)&&s.player.hp>0;++n){
 const auto *e=s.findEnemy(id);const auto radial=unit(horizontal(s.player.position));const Vector3 tangent{-radial.z,0,radial.x};Input input;input.fire=true;input.aim=e->position;
 input.movement=unit(add(tangent,mul(radial,std::clamp((8-length(horizontal(s.player.position)))*.7f,-2.f,2.f))));
 input.dodge=e->state==EnemyState::Charging&&distance(s.player.position,e->position)<4.5f;
 if(policy>=1){input.aim=add(e->position,mul(unit(horizontal(e->facing)),-s.content->charge(e->monster)->tailOffset*e->radius));}
 if(policy>=2){auto rear=add(add(e->position,mul(unit(horizontal(e->facing)),-s.content->charge(e->monster)->tailOffset*e->radius)),mul(unit(horizontal(e->facing)),-3));input.movement=unit(horizontal(sub(rear,s.player.position)));}
 s.step(input);
 if(n%600==0)std::cout<<"policy="<<policy<<" t="<<n*Tick<<" hp="<<(s.findEnemy(id)?s.findEnemy(id)->hp:0)<<" player="<<s.player.hp<<" shots="<<s.stats.shots<<'\n';
 }
 std::cout<<"policy="<<policy<<" final_hp="<<(s.findEnemy(id)?s.findEnemy(id)->hp:0)<<" player="<<s.player.hp<<" kills="<<s.stats.kills<<'\n';
 }
}
