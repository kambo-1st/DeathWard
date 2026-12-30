#include "core/Game.hpp"
#include "raymath.h"

namespace dw {
std::vector<StoryEvidence> Game::journalEntries() const {
    std::vector<StoryEvidence> entries;
    auto include=[&](const auto &records) {
        for(const auto &record:records) {
            const auto it=std::find_if(entries.begin(),entries.end(),[&](const auto &e){return e.room==record.room&&e.account==record.account;});
            if(it==entries.end())entries.push_back(record);else *it=record;
        }
    };
    for(const auto &history:campaign.data().history)include(history.evidence);
    if(run) {
        // Put this attempt last, in field order, even after a same-seed retry.
        if(rourkeReleased())std::erase_if(entries,[&](const auto &old) {
            return std::any_of(run->evidence.begin(),run->evidence.end(),[&](const auto &e) {
                return old.room==e.room&&old.account==e.account;
            });
        });
        include(run->evidence);
    }
    return entries;
}
void Game::configureArrival(const TownDocument &document) {
    questDialogue_.clear();walkingToQuest_=false;sleepTime_=-1;
    TownDocument cast;
    if(activeHub==HubKind::Redstone) {
        ArrivalQuest::begin(campaign);
        if(signalJourney()) {
            // The staged cast owns Mercer, the guard and Rourke in this route.
            TownDocument residents;
            for(const auto &c:document.characters)
                if(c.id!="story-outlaw" && c.id!="story-guard" && c.id!="story-spiritualist" && c.id!="story-passenger-one")
                    residents.characters.push_back(c);
            characters.reset(residents,town);
            sandstorm=true;
            stageSignal();
            return;
        }
        arrival_.locate(document,town);
        if(std::none_of(document.characters.begin(),document.characters.end(),[](const auto &c){return c.id=="quest-conductor";}))
            cast.characters.push_back(arrival_.conductor);
        sandstorm=true;
    }
    questCharacters.reset(cast,town);
}
Vector3 Game::lampPosition() const {
    auto p=town.spawn;
    for(const auto &actor:questCharacters.residents())
        if(actor.definition.id=="mrs-pike")p=add(actor.position,{-1,0,.4f});
    p.y=town.height(p)+1.45f;
    return p;
}
void Game::stageSignal(bool handover) {
    const bool atGate=arrivalStage()==ArrivalStage::EleanorReady;
    if(playingEleanor()||atGate) {
        TownDocument remaining;
        for(const auto &resident:characters.residents())
            if(resident.definition.id!="story-wife")remaining.characters.push_back(resident.definition);
        characters.reset(remaining,town);
    }
    TownDocument cast;
    auto place=[&](const char *id,const char *model,Vector3 offset,float yaw) {
        TownCharacter actor;
        actor.id=id;actor.model=model;actor.position=add(town.spawn,offset);
        actor.yaw=yaw;actor.speed=0;
        cast.characters.push_back(actor);
    };
    place("quest-conductor","conductor",{-4,0,-1},95);
    place("mrs-pike","cowgirl",{6,0,-1},-105);
    place("lt-mercer","bandit",{18,0,-11},-60);
    if(atGate) {
        auto gate=town.mission;
        for(auto offset:{Vector3{1.4f,0,0},Vector3{0,0,1.4f},Vector3{0,0,-1.4f}}) {
            const auto p=add(town.mission,offset);
            if(town.walkable(p)){gate=p;break;}
        }
        place("story-wife","cowgirl",sub(gate,town.spawn),-90);
    }
    const Vector3 captive{16,0,-13};
    if(rourkeReleased()) {
        // Leave the passenger behind as control passes to the guide.
        auto offset=handover?sub(town.player.position,town.spawn):Vector3{0,0,-5};
        // On return the graduate waits on the walkable side of the fort's evidence table.
        if(campaign.data().world.flags.contains("signal.returned")) {
            const Vector3 desk{-1.5f,0,-19.3f};
            if(town.walkable(desk))offset=sub(desk,town.spawn);
        }
        place("graduate","bandit",offset,0);
    } else {
        place("story-outlaw","bandit",captive,135);
        place("story-guard","bandit",{14,0,-13},90);
    }
    if(playingEleanor()) {
        place("story-outlaw","bandit",captive,135);
        if(campaign.data().world.flags.contains("drain.returned")) {
            // The cook and the shelter are part of the existing Fort Mercy scene.
            const auto cook=std::find_if(characters.residents().begin(),characters.residents().end(),
                [](const auto &actor){return actor.definition.id=="story-cook";});
            if(cook!=characters.residents().end()) {
                const auto mess=sub(cook->position,town.spawn);
                int n=0;
                for(auto offset:{Vector3{-2,0,0},Vector3{-1,0,2},Vector3{1,0,2},Vector3{2,0,0},Vector3{0,0,-2}}) {
                    const auto point=add(cook->position,offset);
                    if(!town.walkable(point)||!town.findRoute(cook->position,point))continue;
                    place(n?"walker-two":"walker-one","bandit",add(mess,offset),n?-130:80);
                    if(n==0) {
                        auto &walker=cast.characters.back();
                        walker.speed=1.1f;
                        walker.stops.push_back(add(town.spawn,{4,0,-2}));
                    }
                    if(++n==2)break;
                }
            }
        }
    }
    questCharacters.reset(cast,town);
    town.stop();
    if(handover && atGate) {
        // Keep Rourke where the sketch was discussed. Walk to the gate normally.
        return;
    }
    if(handover && playingEleanor()) {
        town.player.facing=unit(horizontal(sub(town.mission,town.player.position)));
    } else if(handover) {
        auto here=add(town.spawn,captive);
        here.y=town.height(here)+.85f;
        town.player.position=here;
        town.player.facing=unit(horizontal(sub(town.mission,here)));
    } else if(rourkeReleased()) {
        // A reload or return after release starts at the gate.
        for(auto offset:{Vector3{-4,0,0},Vector3{0,0,4},Vector3{0,0,-4},Vector3{4,0,0}}) {
            auto p=add(town.mission,offset);
            if(!town.walkable(p)||!town.findRoute(p,town.mission))continue;
            p.y=town.height(p)+.85f;
            town.player.position=p;
            town.player.facing=unit(horizontal(sub(town.mission,p)));
            break;
        }
    }
    snapCamera();
}
std::optional<QuestMarker> Game::questMarker() const {
    if(!arrivalActive())return {};
    const bool staged=signalJourney()&&arrivalStage()!=ArrivalStage::RecognisePump;
    return arrival_.marker(campaign.data().world,staged?questCharacters:characters,town);
}
Vector2 Game::questMarkerScreen() const {
    const auto marker=questMarker();if(!marker)return {};
    auto p=GetWorldToScreen(add(marker->position,{0,3.4f,0}),camera);
    p.x*=1280.f/GetScreenWidth();p.y*=800.f/GetScreenHeight();
    // Keep distant objectives usable at the edge of the view, clear of HUD panels.
    const float minimumY=signalJourney()?175.f:
        campaign.data().world.flags.contains("redstone.survey_recovered")?300.f:260.f;
    return {std::clamp(p.x,125.f,1155.f),std::clamp(p.y,minimumY,590.f)};
}
const QuestLine *Game::questLine() const {
    return questLine_<questDialogue_.size()?&questDialogue_[questLine_]:nullptr;
}
bool Game::nearQuest(const QuestMarker &marker) const {
    const auto groundPosition=sub(town.player.position,{0,.85f,0});
    return distance(groundPosition,marker.approach)<=marker.radius&&town.canTraverse(groundPosition,marker.approach);
}
void Game::requestQuestAction() {
    if(screen!=Screen::Hub||paused||sleeping()||questDialogueOpen())return;
    const auto marker=questMarker();if(!marker)return;
    conversationStage_=arrivalStage();
    error.clear();walkingToMission=missionMenu=false;
    if(conversationStage_==ArrivalStage::MercerReady) {
        walkingToQuest_=false;
        if(!nearQuest(*marker))town.moveTo(marker->approach);
        return;
    }
    if(nearQuest(*marker)) {
        lampSeconds=0;
        walkingToQuest_=false;town.stop();resetPointerInput();
        questDialogue_=ArrivalQuest::dialogue(conversationStage_);questLine_=0;
        if(signalJourney())town.player.facing=unit(horizontal(sub(marker->position,town.player.position)));
    } else {
        walkingToQuest_=town.moveTo(marker->approach);
        if(!walkingToQuest_)error="No clear route to this objective. Check its approach in the town editor.";
    }
}
void Game::nextQuestLine() {
    if(!questDialogueOpen()||sleeping())return;
    if(signalJourney())error.clear();
    if(conversationStage_!=arrivalStage()) {questDialogue_.clear();return;}
    if(!questLastLine()) {
        ++questLine_;
        if(conversationStage_==ArrivalStage::CorrectSketch && questLastLine())sketchMove=0;
        return;
    }
    if(conversationStage_==ArrivalStage::Tent) {
        sleepTime_=0;town.stop();
    } else if(ArrivalQuest::ready(campaign.data().world)) {
        launch();
        if(!run)return;
    } else {
        ArrivalQuest::advance(campaign,conversationStage_);
        if(conversationStage_==ArrivalStage::Release || conversationStage_==ArrivalStage::RecognisePump ||
           conversationStage_==ArrivalStage::EleanorReady)stageSignal(true);
        if(conversationStage_==ArrivalStage::ReportSignal) {
            lampTurn=0;
            audioCues.push(AudioCueKind::Shutter);
        }
    }
    questDialogue_.clear();resetPointerInput();
}
bool Game::lampFlashing() const {
    if(conversation()!=ArrivalStage::Lamp || questLine()->text!=ArrivalQuest::Lesson)return false;
    for(size_t i=0;i<3;++i) {
        const float age=lampSeconds-lessonBeat(i);
        if(age>=0 && age<flashLength)return true;
    }
    return false;
}
StoryRoom Game::journalSite() const {
    if(!journalVisible())return StoryRoom::None;
    if(run&&run->storyOpen!=StoryRoom::None)return run->storyOpen;
    if(journalIndex<2)return StoryRoom::None;
    const auto entries=journalEntries();
    const auto i=size_t(journalIndex-2);
    return i<entries.size()?entries[i].room:StoryRoom::None;
}
void Game::updateSignal(float dt,StoryRoom inspecting) {
    if(paused)return;
    const float step=std::clamp(dt,0.f,.1f);
    if(screen==Screen::Hub) {
        lampTurn=std::min(1.f,lampTurn+step/1.3f);
        sketchMove=std::min(1.f,sketchMove+step/.8f);
        if(conversation()==ArrivalStage::Lamp && questLine()->text==ArrivalQuest::Lesson) {
            const bool lit=lampFlashing();
            lampSeconds=std::min(lampSeconds+step,4.f);
            if(!lit&&lampFlashing())audioCues.push(AudioCueKind::Shutter);
        }
    }
    const auto site=journalSite();
    if(site==StoryRoom::DrainCamp || site==StoryRoom::PumpDrain) {
        if((inspecting!=site&&run&&run->storyOpen==site)||IsKeyPressed(KEY_R))knockSeconds=0;
        const float was=knockSeconds;
        knockSeconds=std::min(4.f,was+step);
        for(size_t i=0;i<(site==StoryRoom::DrainCamp?3u:knocks.size());++i)
            if(was<knocks[i]&&knockSeconds>=knocks[i])audioCues.push(AudioCueKind::Shutter);
    } else knockSeconds=4;
    if(site!=StoryRoom::SignalMast) {mastSeconds=mastEnd;return;}
    // Inspection plays once. A restored page and ordinary rereads show the
    // complete caption immediately. Replay never re-enters Simulation.
    if((inspecting!=StoryRoom::SignalMast&&run&&run->storyOpen==StoryRoom::SignalMast)||IsKeyPressed(KEY_R))
        mastSeconds=0;
    const float before=mastSeconds;
    mastSeconds=std::min(mastEnd,before+step);
    for(size_t i=0;i<mastBeats.size();++i)
        if(before<mastBeats[i]&&mastSeconds>=mastBeats[i])
            audioCues.push(i<2?AudioCueKind::Shutter:AudioCueKind::SignalReply);
}
float Game::sleepFade() const {
    if(sleepTime_<0)return 0;
    return std::min(std::clamp(sleepTime_/.75f,0.f,1.f),std::clamp((3.2f-sleepTime_)/.85f,0.f,1.f));
}
bool Game::updateQuest(float dt) {
    if(sleeping()) {
        sleepTime_+=std::clamp(dt,0.f,.1f);
        if(sleepTime_>=1.15f&&arrivalStage()==ArrivalStage::Tent)
            ArrivalQuest::advance(campaign,ArrivalStage::Tent);
        if(sleepTime_>=3.2f)sleepTime_=-1;
        return true;
    }
    if(questDialogueOpen()) {
        if(IsKeyPressed(KEY_ESCAPE))perform(Action::QuestCancel);
        else if(IsKeyPressed(KEY_ENTER)||IsKeyPressed(KEY_SPACE)||(signalJourney()&&IsKeyPressed(KEY_E)))perform(Action::QuestNext);
        return true;
    }
    return false;
}
}
