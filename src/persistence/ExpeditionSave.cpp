#include "persistence/ExpeditionSave.hpp"
#include "persistence/SnapshotArchive.hpp"
#include "ExpeditionBuild.hpp"
namespace dw {
namespace {
void validate(const Simulation &s,const RunSummary &pending) {
    using snapshot::require;
    require(s.expedition.floorCount>=1&&s.expedition.floorCount<=8&&s.floor>=0&&s.floor<s.expedition.floorCount);
    require(s.room>=0&&size_t(s.room)<s.rooms.size()&&s.rooms.size()==s.arena.rooms.size()&&s.rooms.size()<=64);
    require(s.expedition.seed==pending.seed&&s.floor==pending.floor&&s.summary().id==pending.id,"Expedition snapshot does not match campaign checkpoint");
    require(s.arena.shopRoom>=-1&&s.arena.shopRoom<int(s.rooms.size()));
    for(const auto &r:s.arena.rooms)for(int p:r.passages)require(p>=0&&size_t(p)<s.arena.passages.size());
    for(const auto &p:s.arena.passages)for(int r:p.rooms)require(r>=0&&size_t(r)<s.rooms.size());
    if(s.arena.canyon){const auto &c=*s.arena.canyon;require(c.width>1&&c.depth>1&&c.width<=4096&&c.depth<=4096&&c.step>0);require(c.heights.size()==size_t(c.width)*size_t(c.depth)&&c.boundaryHeights.size()==c.heights.size());}
    require(std::isfinite(s.player.hp)&&std::isfinite(s.player.position.x)&&std::isfinite(s.player.position.y)&&std::isfinite(s.player.position.z));
    require(!s.dead&&!s.finished,"Completed expeditions cannot resume");
    if(s.activeItem)s.activeItem->validate();
}
}
std::string encodeExpedition(const Simulation &run,const BalancePreset &applied,const BalancePreset &draft,const std::optional<BalancePreset> &next,HubKind hub) {
    applied.validate();draft.validate();if(next)next->validate();
    snapshot::Writer out;
    out(std::string("DEATHWARD LIVE 1"),std::string(SnapshotSchema),std::string(ExpeditionBuild),
        run.content->fingerprint(),run.content->regularHealthMultiplier(),hub,applied,draft,next,run);
    return std::move(out.bytes);
}
ExpeditionSave decodeExpedition(const std::string &bytes,const RunSummary &pending,std::shared_ptr<const MechanicsLibrary> mechanics) {
    snapshot::Reader in(bytes);std::string magic,schema,build,fingerprint;in(magic,schema,build,fingerprint);
    snapshot::require(magic=="DEATHWARD LIVE 1"&&schema==SnapshotSchema&&build==ExpeditionBuild,
        "Expedition was saved by an incompatible game build. Save preserved; use its original build to continue.");
    snapshot::require(fingerprint==mechanics->fingerprint(),"Expedition mechanics have changed. Save preserved.");
    float health=1;in(health);snapshot::require(std::isfinite(health)&&health>=.05f&&health<=4);
    ExpeditionSave result;in(result.hub,result.applied,result.draft,result.next);
    snapshot::require(int(result.hub)>=0&&int(result.hub)<=int(HubKind::Redstone));
    result.applied.validate();result.draft.validate();if(result.next)result.next->validate();
    snapshot::require(result.applied.mechanicsFingerprint==fingerprint&&result.draft.mechanicsFingerprint==fingerprint);
    result.run=SnapshotAccess::empty();in(*result.run);in.end();
    result.run->content=mechanics->withRegularHealthMultiplier(health);
    validate(*result.run,pending);SnapshotAccess::rebuild(*result.run);result.canyonRiver=SnapshotAccess::river(*result.run);
    return result;
}
}
