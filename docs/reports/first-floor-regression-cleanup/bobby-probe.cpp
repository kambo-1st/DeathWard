#define main oldMain
#include "tests/brother_bobby_tests.cpp"
#undef main
int main(){
 for(uint64_t seed=0;seed<16;++seed){auto s=make(seed);const auto room=treasure(s);std::cout<<"seed="<<seed<<" room="<<room<<" item="<<s.treasureUpgradeItem(room)<<'\n';}
}
