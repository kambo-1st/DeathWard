// Included only in the temporary Linux diagnostic built by recover.sh.
// One process per seed. Apply only the listed patterns, one per timeout.
static std::string patterns=std::getenv("CANYON_RECOVERY_STYLE");
if(!patterns.empty() && !s.dead && !s.roomClear) {
    const int style=std::stoi(patterns);
    const auto comma=patterns.find(',');
    patterns.erase(0,comma==std::string::npos?comma:comma+1);
    const int budget=style<5?5400:style<15?9800:16800;
    Simulation trial=s;
    std::vector<Input> steps;
    for(int t=0;t<budget&&!trial.dead&&!trial.roomClear;t+=interval) {
        auto a=fight(trial,t+limit);
        const auto p=trial.player.position;
        const Enemy *pick=nullptr;
        float best=-1e6f;
        for(const auto &e:trial.enemies)if(e.alive&&!e.friendly&&!e.environment) {
            const auto *def=trial.content->monster(e.monster);
            if(def&&def->roomHazard)continue;
            const float d=planarDistance(e.position,p);
            const float rank=(style==1?d:-d)
                + ((style==0||style==3)&&e.id<50?50.f:0.f)
                + (style>=5&&e.monster.type==205?70.f:0.f)
                - (trial.arena.sight(p,e.position)?0:4);
            if(rank>best){best=rank;pick=&e;}
        }
        if(pick) {
            const auto q=pick->position;
            const auto v=sub(q,p);
            const auto d=planarDistance(p,q);
            const float angle=std::atan2(v.z,v.x);
            const float side=style%2?1.f:-1.f;
            float rad=angle;
            if(style<5) {
                if(d<9)a.aim=q;
                const float line=std::round(angle*4/Pi)*Pi/4;
                const float err=std::sin(angle-line)*d;
                if(t%910<301)rad+=((t/910+style)%2==0?1:-1)*Pi*.5f;
                else if(style==3&&d<8&&std::abs(err)>.34f)rad=line+(err>0?1:-1)*Pi*.5f;
                else if(d<(style==2?4.7f:2.55f))rad+=Pi;
                else if(d<(style==2?7.f:5.1f))rad+=((t/910+style)%2==0?1:-1)*Pi*.5f;
            } else if(style<15) {
                a.aim=add(q,mul(pick->velocity,std::min(d*.044f,.28f)));
                if(style<=6&&t%700<196)rad=side*Pi*.5f+angle;
                else if(style==8)rad=d>7?angle:(d>4.0?angle+side*Pi*.41f:angle+side*Pi*.72f);
                else if(style==10)rad=side*Pi*.5f+angle+((t/420)%2?1:-1)*.84f;
                if(pick->monster.type==205&&d>5.f&&t%350<266)rad=angle;
                if(pick->monster.type==205&&d<5.f)rad=angle+side*Pi*.48f;
                if(t%420==0&&trial.player.dodgeCooldown<=0&&d>7)a.dodge=true;
            } else {
                a.aim=add(q,mul(pick->velocity,std::min(d*.073f,.24f)));
                const int phase=t/21;
                rad=side*(Pi*.25f)*(phase%8);
                if(d>11&&phase%5<3)rad=angle;
                if(t%392==0&&trial.player.dodgeCooldown<=0)a.dodge=true;
            }
            if(t%910<455||style!=2)a.movement={std::cos(rad),0,std::sin(rad)};
        }
        a=canyonTest::planCombat(trial,a,interval);
        for(int i=0;i<interval&&!trial.dead&&!trial.roomClear;++i) {
            steps.push_back(a);
            trial.step(a);
            a.dodge=false;
        }
    }
    Simulation replay=s;
    for(const auto &input:steps)replay.step(input);
    for(const auto *run:{&trial,&replay})
        require(!run->dead && !run->godMode && run->roomClear && run->roomThreats()==0
                && run->arena.passages[link].open() && run->room==s.room,"alternate input replay");
    require(trial.player.totalHealth()==replay.player.totalHealth(),"replay health");
    std::cout<<"RECOVERY\t"<<s.floor+1<<"\t"<<s.room+1<<"\t"<<style<<"\t"<<steps.size()
             <<"\t"<<s.player.totalHealth()<<"\t"<<replay.player.totalHealth()<<std::endl;
    if(std::getenv("CANYON_CONTINUE"))
        for(const auto &input:steps)issue({Action::Step,input});
}
