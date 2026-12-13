#include "core/BalancePreset.hpp"
#include "core/Types.hpp"
#include "platform/Browser.hpp"
#include <charconv>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <locale>
#include <map>
#include <sstream>
#include <stdexcept>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define NOGDI
#define NOUSER
#include <windows.h>
#endif

namespace dw {
namespace {
constexpr const char *Contract = "d14a34-source-floor-v75";
constexpr const char *Source = "The Binding of Isaac: Repentance 1.7.9b";
constexpr const char *SourceHash = "04469d0c3d3581936fcf85bea5f9f4f3a65b2ccf96b36310456c9626bac36dc6";
// Deliberately bounded JSON for this schema (objects, strings, finite numbers,
// booleans). Arrays/null are not part of the configuration contract.
struct Json {
    enum Kind { Object, String, Number, Boolean } kind = Object;
    std::map<std::string, Json> fields;
    std::string text;
    double number = 0;
    bool flag = false;
    const Json &at(const std::string &key) const {
        if (kind != Object || !fields.contains(key)) throw std::runtime_error("Missing preset field: " + key);
        return fields.at(key);
    }
    void keys(std::initializer_list<const char *> expected) const {
        if (kind != Object || fields.size() != expected.size()) throw std::runtime_error("Unexpected preset fields");
        for (const auto key : expected) (void)at(key);
    }
    void equal(const char *value) const {
        if (kind != String || text != value) throw std::runtime_error("Incompatible preset: expected " + std::string(value));
    }
    double numeric() const {
        if (kind != Number) throw std::runtime_error("Preset value must be a number");
        return number;
    }
};
class Parser {
    std::string data;
    size_t pos = 0;
    [[noreturn]] void fail() const { throw std::runtime_error("Invalid preset JSON near byte " + std::to_string(pos)); }
    void space() { while(pos<data.size() && (data[pos]==' '||data[pos]=='\n'||data[pos]=='\r'||data[pos]=='\t')) ++pos; }
    bool take(char c) { space();if(pos<data.size()&&data[pos]==c){++pos;return true;}return false; }
    std::string string() {
        if(!take('"'))fail();
        std::string result;
        while(pos<data.size()) {
            unsigned char c=data[pos++];
            if(c=='"')return result;
            if(c<32)fail();
            if(c=='\\') {
                if(pos>=data.size())fail();
                c=data[pos++];
                switch(c) {
                case '"':case '\\':case '/':result+=char(c);break;
                case 'b':result+='\b';break;case 'f':result+='\f';break;
                case 'n':result+='\n';break;case 'r':result+='\r';break;case 't':result+='\t';break;
                case 'u': {
                    // All schema strings are ASCII. Escaped ASCII is accepted;
                    // non-ASCII schema identifiers cannot be compatible here.
                    unsigned code=0;
                    for(int i=0;i<4;++i) {
                        if(pos>=data.size())fail();
                        const char h=data[pos++];
                        if(h>='0'&&h<='9')code=code*16+h-'0';
                        else if(h>='a'&&h<='f')code=code*16+h-'a'+10;
                        else if(h>='A'&&h<='F')code=code*16+h-'A'+10;
                        else fail();
                    }
                    if(code>127)fail();
                    result+=char(code);break;
                }
                default:fail();
                }
            } else result+=char(c);
        }
        fail();
    }
    Json value(int depth) {
        if(depth>12)fail();
        space();Json j;
        if(take('{')) {
            if(take('}'))return j;
            do {
                auto key=string();if(!take(':'))fail();auto child=value(depth+1);
                if(!j.fields.emplace(std::move(key),std::move(child)).second)fail();
                if(take('}'))return j;
            } while(take(','));
            fail();
        }
        if(pos<data.size()&&data[pos]=='"'){j.kind=Json::String;j.text=string();return j;}
        for(const auto &literal: {std::string("true"),std::string("false")})
            if(data.compare(pos,literal.size(),literal)==0){pos+=literal.size();j.kind=Json::Boolean;j.flag=literal=="true";return j;}
        const auto begin=pos;
        if(pos<data.size()&&data[pos]=='-')++pos;
        if(pos>=data.size())fail();
        if(data[pos]=='0')++pos;
        else {if(data[pos]<'1'||data[pos]>'9')fail();while(pos<data.size()&&data[pos]>='0'&&data[pos]<='9')++pos;}
        if(pos<data.size()&&data[pos]=='.') {
            ++pos;const auto first=pos;while(pos<data.size()&&data[pos]>='0'&&data[pos]<='9')++pos;if(pos==first)fail();
        }
        if(pos<data.size()&&(data[pos]=='e'||data[pos]=='E')) {
            ++pos;if(pos<data.size()&&(data[pos]=='+'||data[pos]=='-'))++pos;
            const auto first=pos;while(pos<data.size()&&data[pos]>='0'&&data[pos]<='9')++pos;if(pos==first)fail();
        }
        j.kind=Json::Number;
        auto parsed=std::from_chars(data.data()+begin,data.data()+pos,j.number);
        if(parsed.ec!=std::errc{}||parsed.ptr!=data.data()+pos||!std::isfinite(j.number))fail();
        return j;
    }
public:
    explicit Parser(std::string input):data(std::move(input)){}
    Json parse(){auto result=value(0);space();if(pos!=data.size())fail();return result;}
};
std::string quoted(const std::string &s) {
    std::string out="\"";
    for(unsigned char c:s) {
        if(c=='"'||c=='\\'){out+='\\';out+=char(c);}
        else if(c<32)throw std::runtime_error("Invalid preset metadata");
        else out+=char(c);
    }
    return out+'"';
}
std::string numericText(float value) {
    char buffer[64];const auto result=std::to_chars(buffer,buffer+sizeof(buffer),value);
    if(result.ec!=std::errc{})throw std::runtime_error("Could not serialize preset value");
    return {buffer,result.ptr};
}
std::string trinketJson(const TrinketTuning &t) {
    return "{\"cancer_strength\": "+numericText(t.cancerStrength)+", \"clear_rewards\": "+(t.clearRewards?"true":"false")+", \"binding\": "+std::to_string(t.binding)+", \"whip_strength\": "+numericText(t.whipStrength)+"}";
}
TrinketTuning readTrinkets(const Json &j,int version) {
    if(version>=40)j.keys({"cancer_strength","clear_rewards","binding","whip_strength"});
    else j.keys({"cancer_strength","clear_rewards","binding"});
    const double key=j.at("binding").numeric();const auto &enabled=j.at("clear_rewards");
    if(key<0||key>1||std::floor(key)!=key||enabled.kind!=Json::Boolean)throw std::runtime_error("Invalid trinket binding or rewards");
    TrinketTuning t{float(j.at("cancer_strength").numeric()),enabled.flag,int(key)};if(version>=40)t.whipStrength=float(j.at("whip_strength").numeric());t.validate();return t;
}
std::string yumJson(const YumHeartTuning &t) {
    return "{\"healing\": "+std::to_string(t.healing)+", \"recharge\": "+std::to_string(t.recharge)+", \"binding\": "+std::to_string(t.binding)+"}";
}
YumHeartTuning readYum(const Json &j) {
    j.keys({"healing","recharge","binding"});
    const auto number=[&](const char *key){const double v=j.at(key).numeric();if(v<0||v>6||std::floor(v)!=v)throw std::runtime_error("Invalid active tuning integer");return int(v);};
    YumHeartTuning t{number("healing"),number("recharge"),number("binding")};t.validate();return t;
}
std::string bookJson(const BookOfShadowsTuning &t) {
    return "{\"duration\": "+numericText(t.duration)+", \"recharge\": "+std::to_string(t.recharge)+"}";
}
BookOfShadowsTuning readBook(const Json &j) {
    j.keys({"duration","recharge"});const double r=j.at("recharge").numeric();
    if(r<0||r>3||std::floor(r)!=r)throw std::runtime_error("Invalid Book recharge");
    BookOfShadowsTuning t{float(j.at("duration").numeric()),int(r)};t.validate();return t;
}
std::string haloJson(const HaloOfFliesTuning &t) {
    return "{\"orbit_speed\": "+numericText(t.orbitSpeed)+", \"orbit_radius\": "+numericText(t.orbitRadius)+", \"contact_radius\": "+numericText(t.contactRadius)+"}";
}
HaloOfFliesTuning readHalo(const Json &j) {
    j.keys({"orbit_speed","orbit_radius","contact_radius"});
    HaloOfFliesTuning t{float(j.at("orbit_speed").numeric()),float(j.at("orbit_radius").numeric()),float(j.at("contact_radius").numeric())};
    t.validate();return t;
}
std::string roundWormJson(const RoundWormTuning &t) {
    return "{\"cycle_speed\": "+numericText(t.cycleSpeed)+", \"shot_speed\": "+numericText(t.shotSpeed)+"}";
}
RoundWormTuning readRoundWorm(const Json &j) {
    j.keys({"cycle_speed","shot_speed"});
    RoundWormTuning t{float(j.at("cycle_speed").numeric()),float(j.at("shot_speed").numeric())};t.validate();return t;
}
std::string fullFlyJson(const FullFlyTuning &t) {
    return "{\"movement\": "+numericText(t.movement)+", \"shot_speed\": "+numericText(t.shotSpeed)+"}";
}
FullFlyTuning readFullFly(const Json &j) {
    j.keys({"movement","shot_speed"});
    FullFlyTuning t{float(j.at("movement").numeric()),float(j.at("shot_speed").numeric())};t.validate();return t;
}
std::string propsJson(const RoomPropsTuning &t) {
    return "{\"layouts\": "+std::to_string(t.layouts)+", \"fire_damage_half_hearts\": "+std::to_string(t.fireDamageHalfHearts)+", \"rewards\": "+(t.rewards?"true":"false")+"}";
}
RoomPropsTuning readProps(const Json &j) {
    j.keys({"layouts","fire_damage_half_hearts","rewards"});
    const double layouts=j.at("layouts").numeric(),damage=j.at("fire_damage_half_hearts").numeric();
    const auto &rewards=j.at("rewards");
    if(layouts<0||layouts>2||layouts!=std::floor(layouts)||damage<0||damage>6||damage!=std::floor(damage)||rewards.kind!=Json::Boolean)
        throw std::runtime_error("Invalid ordinary prop settings");
    return {int(layouts),int(damage),rewards.flag};
}
std::string screwJson(const ScrewTuning &t) {
    return "{\"tears_strength\": "+numericText(t.tearsStrength)+", \"shot_speed_strength\": "+numericText(t.shotSpeedStrength)+"}";
}
ScrewTuning readScrew(const Json &j) {
    j.keys({"tears_strength","shot_speed_strength"});
    ScrewTuning t{float(j.at("tears_strength").numeric()),float(j.at("shot_speed_strength").numeric())};t.validate();return t;
}
std::string hangerJson(const WireCoatHangerTuning &t){return "{\"available\": "+std::string(t.available?"true":"false")+", \"tears_strength\": "+numericText(t.tearsStrength)+"}";}
WireCoatHangerTuning readHanger(const Json &j){
    j.keys({"available","tears_strength"});
    if(j.at("available").kind!=Json::Boolean)throw std::runtime_error("Invalid Wire Coat Hanger availability");
    WireCoatHangerTuning t{j.at("available").flag,float(j.at("tears_strength").numeric())};t.validate();return t;
}
std::string latchKeyJson(const LatchKeyTuning &t){return "{\"available\": "+std::string(t.available?"true":"false")+", \"luck_strength\": "+numericText(t.luckStrength)+", \"keys\": "+std::to_string(t.keys)+", \"soul_half_hearts\": "+std::to_string(t.soulHalfHearts)+"}";}
LatchKeyTuning readLatchKey(const Json &j){
    j.keys({"available","luck_strength","keys","soul_half_hearts"});
    const auto keys=j.at("keys").numeric(),hearts=j.at("soul_half_hearts").numeric();
    if(j.at("available").kind!=Json::Boolean||keys!=std::floor(keys)||keys<0||keys>4||hearts!=std::floor(hearts)||hearts<0||hearts>4)throw std::runtime_error("Invalid Latch Key controls");
    LatchKeyTuning t{j.at("available").flag,float(j.at("luck_strength").numeric()),int(keys),int(hearts)};t.validate();return t;
}
std::string squeezyJson(const SqueezyTuning &t){return "{\"available\": "+std::string(t.available?"true":"false")+", \"tears_strength\": "+numericText(t.tearsStrength)+", \"soul_hearts\": "+std::to_string(t.soulHearts)+"}";}
SqueezyTuning readSqueezy(const Json &j){
    j.keys({"available","tears_strength","soul_hearts"});
    const auto count=j.at("soul_hearts").numeric();
    if(j.at("available").kind!=Json::Boolean||count!=std::floor(count)||count<0||count>4)throw std::runtime_error("Invalid Squeezy controls");
    SqueezyTuning t{j.at("available").flag,float(j.at("tears_strength").numeric()),int(count)};t.validate();return t;
}
std::string goldenChestJson(const GoldenChestTuning &t){return "{\"enabled\": "+std::string(t.enabled?"true":"false")+", \"key_cost\": "+std::to_string(t.keyCost)+"}";}
GoldenChestTuning readGoldenChest(const Json &j){
    j.keys({"enabled","key_cost"});const auto cost=j.at("key_cost").numeric();
    if(j.at("enabled").kind!=Json::Boolean||cost!=std::floor(cost)||cost<0||cost>5)throw std::runtime_error("Invalid golden chest controls");
    GoldenChestTuning t{j.at("enabled").flag,int(cost)};t.validate();return t;
}
std::string grabBagJson(const GrabBagTuning &t){return "{\"enabled\": "+std::string(t.enabled?"true":"false")+", \"price\": "+std::to_string(t.price)+", \"bomb_fuse\": "+numericText(t.bombFuse)+", \"bomb_movement\": "+numericText(t.bombMovement)+", \"golden_keys\": "+(t.goldenKeys?"true":"false")+"}";}
GrabBagTuning readGrabBag(const Json &j,int version){
    if(version>=63)j.keys({"enabled","price","bomb_fuse","bomb_movement","golden_keys"});
    else if(version>=62)j.keys({"enabled","price","bomb_fuse","bomb_movement"});else j.keys({"enabled","price"});
    const auto p=j.at("price").numeric();if(j.at("enabled").kind!=Json::Boolean||p!=std::floor(p)||p<0||p>30)throw std::runtime_error("Invalid grab bag controls");
    GrabBagTuning t{j.at("enabled").flag,int(p)};
    if(version>=62){t.bombFuse=float(j.at("bomb_fuse").numeric());t.bombMovement=float(j.at("bomb_movement").numeric());}
    if(version>=63){if(j.at("golden_keys").kind!=Json::Boolean)throw std::runtime_error("Invalid golden key switch");t.goldenKeys=j.at("golden_keys").flag;}t.validate();return t;
}
std::string batteryJson(const BatteryTuning &t){return "{\"enabled\": "+std::string(t.enabled?"true":"false")+", \"charges\": "+std::to_string(t.charges)+", \"price\": "+std::to_string(t.price)+"}";}
BatteryTuning readBattery(const Json &j){j.keys({"enabled","charges","price"});const auto c=j.at("charges").numeric(),p=j.at("price").numeric();if(j.at("enabled").kind!=Json::Boolean||c!=std::floor(c)||c<1||c>12||p!=std::floor(p)||p<0||p>30)throw std::runtime_error("Invalid battery controls");BatteryTuning t{j.at("enabled").flag,int(c),int(p)};t.validate();return t;}
std::string sacrificeJson(const SacrificeTuning &t){return "{\"enabled\": "+std::string(t.enabled?"true":"false")+", \"health_cost\": "+std::to_string(t.healthCost)+"}";}
SacrificeTuning readSacrifice(const Json &j){
    j.keys({"enabled","health_cost"});const auto cost=j.at("health_cost").numeric();
    if(j.at("enabled").kind!=Json::Boolean||cost<0||cost>6||cost!=std::floor(cost))throw std::runtime_error("Invalid sacrifice controls");
    SacrificeTuning t{j.at("enabled").flag,int(cost)};t.validate();return t;
}
std::string coinBeggarJson(const CoinBeggarTuning &t) {
    return "{\"enabled\": "+std::string(t.enabled?"true":"false")+", \"cost\": "+std::to_string(t.cost)+", \"cycle_speed\": "+numericText(t.cycleSpeed)+", \"outcome\": "+std::to_string(t.outcome)+", \"destructible\": "+(t.destructible?"true":"false")+", \"blast_rewards\": "+(t.blastRewards?"true":"false")+", \"blast_outcome\": "+std::to_string(t.blastOutcome)+"}";
}
CoinBeggarTuning readCoinBeggar(const Json &j,int version) {
    if(version>=73)j.keys({"enabled","cost","cycle_speed","outcome","destructible","blast_rewards","blast_outcome"});else j.keys({"enabled","cost","cycle_speed","outcome"});const auto c=j.at("cost").numeric(),o=j.at("outcome").numeric();
    if(j.at("enabled").kind!=Json::Boolean||c<0||c>10||c!=std::floor(c)||o<0||o>7||o!=std::floor(o))throw std::runtime_error("Invalid coin beggar controls");
    CoinBeggarTuning t{j.at("enabled").flag,int(c),float(j.at("cycle_speed").numeric()),int(o)};
    if(version>=73){const auto n=j.at("blast_outcome").numeric();if(j.at("destructible").kind!=Json::Boolean||j.at("blast_rewards").kind!=Json::Boolean||n<0||n>9||n!=std::floor(n))throw std::runtime_error("Invalid beggar destruction controls");t.destructible=j.at("destructible").flag;t.blastRewards=j.at("blast_rewards").flag;t.blastOutcome=int(n);}
    t.validate();return t;
}
std::string donationJson(const CoinDonationTuning &t) {
    return "{\"enabled\": "+std::string(t.enabled?"true":"false")+", \"destructible\": "+(t.destructible?"true":"false")+", \"cycle_speed\": "+numericText(t.cycleSpeed)+", \"jam_scale\": "+numericText(t.jamScale)+", \"outcome\": "+std::to_string(t.outcome)+"}";
}
CoinDonationTuning readDonation(const Json &j) {
    j.keys({"enabled","destructible","cycle_speed","jam_scale","outcome"});const double n=j.at("outcome").numeric();
    if(n<0||n>2||n!=std::floor(n)||j.at("enabled").kind!=Json::Boolean||j.at("destructible").kind!=Json::Boolean)throw std::runtime_error("Invalid coin donation controls");
    CoinDonationTuning t{j.at("enabled").flag,j.at("destructible").flag,float(j.at("cycle_speed").numeric()),float(j.at("jam_scale").numeric()),int(n)};t.validate();return t;
}
std::string keeperJson(const KeeperTuning &t) {
    return "{\"destructible\": "+std::string(t.destructible?"true":"false")+", \"rewards\": "+(t.rewards?"true":"false")+", \"outcome\": "+std::to_string(t.outcome)+"}";
}
KeeperTuning readKeeper(const Json &j) {
    j.keys({"destructible","rewards","outcome"});const auto n=j.at("outcome").numeric();
    if(n<0||n>4||n!=std::floor(n))throw std::runtime_error("Invalid keeper outcome");
    if(j.at("destructible").kind!=Json::Boolean||j.at("rewards").kind!=Json::Boolean)throw std::runtime_error("Invalid keeper switches");
    KeeperTuning t{j.at("destructible").flag,j.at("rewards").flag,int(n)};t.validate();return t;
}
std::string bloodExplosionsJson(const BloodExplosionTuning &t) {
    return "{\"destructible\": "+std::string(t.destructible?"true":"false")+", \"rewards\": "+(t.rewards?"true":"false")+", \"outcome\": "+std::to_string(t.outcome)+"}";
}
BloodExplosionTuning readBloodExplosions(const Json &j) {
    j.keys({"destructible","rewards","outcome"});const auto n=j.at("outcome").numeric();
    if(n<0||n>3||n!=std::floor(n))throw std::runtime_error("Invalid blood-machine explosion outcome");
    if(j.at("destructible").kind!=Json::Boolean||j.at("rewards").kind!=Json::Boolean)throw std::runtime_error("Invalid blood-machine explosion switches");
    BloodExplosionTuning t{j.at("destructible").flag,j.at("rewards").flag,int(n)};t.validate();return t;
}
std::string temperanceJson(const BloodMachineTuning &t) {
    return "{\"card_price\": "+std::to_string(t.cardPrice)+", \"health_cost\": "+std::to_string(t.healthCost)+", \"cycle_speed\": "+numericText(t.cycleSpeed)+", \"payout_scale\": "+numericText(t.payoutScale)+", \"break_scale\": "+numericText(t.breakScale)+", \"blood_bag_strength\": "+numericText(t.bloodBagStrength)+", \"iv_cooldown\": "+numericText(t.ivCooldown)+", \"outcome\": "+std::to_string(t.outcome)+"}";
}
BloodMachineTuning readTemperance(const Json &j) {
    j.keys({"card_price","health_cost","cycle_speed","payout_scale","break_scale","blood_bag_strength","iv_cooldown","outcome"});
    const auto price=j.at("card_price").numeric(),cost=j.at("health_cost").numeric(),outcome=j.at("outcome").numeric();
    if(price<0||price>30||price!=std::floor(price)||cost<0||cost>4||cost!=std::floor(cost)||outcome<0||outcome>3||outcome!=std::floor(outcome))throw std::runtime_error("Invalid Temperance integer setting");
    BloodMachineTuning t{int(price),int(cost),float(j.at("cycle_speed").numeric()),float(j.at("payout_scale").numeric()),float(j.at("break_scale").numeric()),float(j.at("blood_bag_strength").numeric()),float(j.at("iv_cooldown").numeric()),int(outcome)};t.validate();return t;
}
std::string pillsJson(const PillTuning &t) {
    return "{\"purse_count\": "+std::to_string(t.purseCount)+", \"stat_strength\": "+numericText(t.statStrength)+", \"binding\": "+std::to_string(t.binding)+"}";
}
PillTuning readPills(const Json &j) {
    j.keys({"purse_count","stat_strength","binding"});
    const double count=j.at("purse_count").numeric(),binding=j.at("binding").numeric(),strength=j.at("stat_strength").numeric();
    if(count<1||count>8||count!=std::floor(count)||binding<0||binding>1||binding!=std::floor(binding)||strength<0||strength>2)throw std::runtime_error("Invalid pill tuning");
    PillTuning t{int(count),float(strength),int(binding)};t.validate();return t;
}
std::string dukeJson(const DukeTuning &t) {
    return "{\"enabled\": "+std::string(t.enabled?"true":"false")+", \"health\": "+numericText(t.health)+
        ", \"movement\": "+numericText(t.movement)+", \"fly_speed\": "+numericText(t.flySpeed)+"}";
}
DukeTuning readDuke(const Json &j) {
    j.keys({"enabled","health","movement","fly_speed"});
    if(j.at("enabled").kind!=Json::Boolean)throw std::runtime_error("Duke enabled must be boolean");
    DukeTuning t{j.at("enabled").flag,float(j.at("health").numeric()),float(j.at("movement").numeric()),float(j.at("fly_speed").numeric())};
    t.validate();return t;
}
std::string monstroJson(const MonstroTuning &t) {
    return "{\"enabled\": "+std::string(t.enabled?"true":"false")+", \"health\": "+numericText(t.health)+
        ", \"movement\": "+numericText(t.movement)+", \"shot_speed\": "+numericText(t.shotSpeed)+"}";
}
MonstroTuning readMonstro(const Json &j) {
    j.keys({"enabled","health","movement","shot_speed"});
    if(j.at("enabled").kind!=Json::Boolean)throw std::runtime_error("Boss enabled must be boolean");
    MonstroTuning t{j.at("enabled").flag,float(j.at("health").numeric()),float(j.at("movement").numeric()),float(j.at("shot_speed").numeric())};
    t.validate();return t;
}
std::string bobbyJson(const BrotherBobbyTuning &t) {
    return "{\"movement\": "+numericText(t.movement)+", \"interval\": "+numericText(t.interval)+
        ", \"damage\": "+numericText(t.damage)+", \"shot_speed\": "+numericText(t.shotSpeed)+"}";
}
BrotherBobbyTuning readBobby(const Json &j) {
    j.keys({"movement","interval","damage","shot_speed"});
    BrotherBobbyTuning t{float(j.at("movement").numeric()),float(j.at("interval").numeric()),float(j.at("damage").numeric()),float(j.at("shot_speed").numeric())};
    t.validate();return t;
}
std::string bombJson(const InventoryBombTuning &t) {
    return "{\"fuse_multiplier\": "+numericText(t.fuseMultiplier)+", \"radius_multiplier\": "+numericText(t.radiusMultiplier)+
        ", \"damage\": "+numericText(t.damage)+", \"self_damage_half_hearts\": "+std::to_string(t.selfDamageHalfHearts)+", \"rocks_block_blast\": "+(t.rocksBlockBlast?"true":"false")+"}";
}
InventoryBombTuning readBombTuning(Json j,bool rockSetting) {
    bool shielding=false;
    if(rockSetting) {
        const auto &entry=j.at("rocks_block_blast");
        if(entry.kind!=Json::Boolean)throw std::runtime_error("Rock shielding must be boolean");
        shielding=entry.flag;j.fields.erase("rocks_block_blast");
    }
    j.keys({"fuse_multiplier","radius_multiplier","damage","self_damage_half_hearts"});
    const double self=j.at("self_damage_half_hearts").numeric();
    if(self< -1||self>12||std::floor(self)!=self)throw std::runtime_error("Dynamite self damage must be Auto or whole half-hearts");
    InventoryBombTuning t{float(j.at("fuse_multiplier").numeric()),float(j.at("radius_multiplier").numeric()),float(j.at("damage").numeric()),int(self),shielding};
    t.validate();return t;
}
}
void BalancePreset::validate() const {
    if(shopLevelOverride < -1||shopLevelOverride>4)throw std::runtime_error("Invalid shop level override");
    sacrifice.validate();coinBeggar.validate();latchKey.validate();squeezy.validate();wireCoatHanger.validate();goldenChests.validate();grabBags.validate();batteries.validate();coinDonation.validate();pills.validate();bloodExplosions.validate();keeper.validate();temperance.validate();
    if(!std::isfinite(attackFlyMovementMultiplier)||attackFlyMovementMultiplier<.1f||attackFlyMovementMultiplier>2)throw std::runtime_error("Attack Fly movement must be between 10% and 200%");
    if(!std::isfinite(frowningMovementMultiplier)||frowningMovementMultiplier<MinGaperMovement||frowningMovementMultiplier>MaxGaperMovement)throw std::runtime_error("Frowning movement must be between 10% and 200%");
    if(!std::isfinite(momsEyeChanceMultiplier)||momsEyeChanceMultiplier<0||momsEyeChanceMultiplier>2)throw std::runtime_error("Mom's Eye chance multiplier must be 0-200%");
    roundWorm.validate();fullFly.validate();roomProps.validate();validateBossRewardItem(bossRewardItem);screw.validate();duke.validate();monstro.validate();
    bookOfShadows.validate();haloOfFlies.validate();brotherBobby.validate();yumHeart.validate();trinkets.validate();
    if(treasureCollectiblePool<0||treasureCollectiblePool>7)throw std::runtime_error("Treasure pool must be 0-7");
    if(!std::isfinite(cricketHeadStrength)||cricketHeadStrength<0||cricketHeadStrength>2)throw std::runtime_error("Cricket strength must be 0-200%");
    if(shopCollectiblePool<0||shopCollectiblePool>3)throw std::runtime_error("Shop collectible pool must be 0-3");
    if(shopSoulHeartPrice<0||shopSoulHeartPrice>15)throw std::runtime_error("Shop soul-heart price must be 0-15 coins");
    if(shopBombPrice<0||shopBombPrice>15)throw std::runtime_error("Shop dynamite price must be 0-15 coins");
    inventoryBombs.validate();
    if(shopUpgradePrice<0||shopUpgradePrice>30)throw std::runtime_error("Shop upgrade price must be 0-30 coins");
    if(shopKeyPrice<0||shopKeyPrice>15)throw std::runtime_error("Shop key price must be 0-15 coins");
    if(shopHeartPrice<0||shopHeartPrice>15)throw std::runtime_error("Shop heart price must be 0-15 coins");
    if(!std::isfinite(sadOnionStrength)||sadOnionStrength<0||sadOnionStrength>2)throw std::runtime_error("Sad Onion strength must be between 0% and 200%");
    if(keyedDoorCost<0||keyedDoorCost>5)throw std::runtime_error("Keyed door cost must be 0-5 whole keys");
    if(roomHeartLayouts<0||roomHeartLayouts>2)throw std::runtime_error("Room heart layouts must be off, source pool or full/half test");
    if(!std::isfinite(redHeartAppearanceSpeed)||redHeartAppearanceSpeed<MinHeartAppearanceSpeed||redHeartAppearanceSpeed>MaxHeartAppearanceSpeed)
        throw std::runtime_error("Heart appearance speed must be between 25% and 400%");
    if(!std::isfinite(playerLuck)||playerLuck<MinLuck||playerLuck>MaxLuck)throw std::runtime_error("Luck must be between -3 and 20");
    if(!std::isfinite(playerDamage)||playerDamage<MinDamage||playerDamage>MaxDamage||
       !std::isfinite(regularHealthMultiplier)||regularHealthMultiplier<MinRegularHealth||regularHealthMultiplier>MaxRegularHealth)
        throw std::runtime_error("Damage must be 0.1-50; regular enemy HP must be 5-400%");
    if(!std::isfinite(pooterMovementMultiplier)||pooterMovementMultiplier<MinPooterMovement||pooterMovementMultiplier>MaxPooterMovement||
       !std::isfinite(pooterShotSpeedMultiplier)||pooterShotSpeedMultiplier<MinPooterShotSpeed||pooterShotSpeedMultiplier>MaxPooterShotSpeed||
       !std::isfinite(pooterAttackIntervalMultiplier)||pooterAttackIntervalMultiplier<MinPooterInterval||pooterAttackIntervalMultiplier>MaxPooterInterval)
        throw std::runtime_error("Pooter movement/shot speed must be 10-200%, attack delay 25-200%");
    if(!std::isfinite(spiderMovementMultiplier)||spiderMovementMultiplier<MinSpiderMovement||spiderMovementMultiplier>MaxSpiderMovement)
        throw std::runtime_error("Spider movement must be between 10% and 200%");
    if(!std::isfinite(gaperMovementMultiplier)||gaperMovementMultiplier<MinGaperMovement||gaperMovementMultiplier>MaxGaperMovement)
        throw std::runtime_error("Gaper movement must be between 10% and 200%");
    if(!std::isfinite(tearsPerSecond)||tearsPerSecond<MinTears||tearsPerSecond>MaxTears)
        throw std::runtime_error("Tears must be between 0.10 and 10.00 shots per second");
    if(!std::isfinite(shotSpeed)||shotSpeed<MinShotSpeed||shotSpeed>MaxShotSpeed)
        throw std::runtime_error("Shot Speed must be between 0.10 and 3.00");
    if(!std::isfinite(rangeTiles)||rangeTiles<MinRange||rangeTiles>MaxRange)
        throw std::runtime_error("Range must be between 0.50 and 20.00 tiles");
    if(!std::isfinite(defaultZoomPercent)||defaultZoomPercent<MinZoom||defaultZoomPercent>MaxZoom)
        throw std::runtime_error("Default zoom must be between 25% and 500%");
    if(!std::isfinite(playerSpeed)||playerSpeed<MinSpeed||playerSpeed>MaxSpeed)
        throw std::runtime_error("Speed must be between 0.10 and 2.00");
    if(!std::isfinite(routeLengthScale)||routeLengthScale<.25f||routeLengthScale>2)
        throw std::runtime_error("Route length must be between 25% and 200%");
    if(!std::isfinite(roomSizeScale)||roomSizeScale<.75f||roomSizeScale>1.5f)
        throw std::runtime_error("Room size must be between 75% and 150%");
    if((roomMinHalfTiles||roomMaxHalfTiles)&&(roomMinHalfTiles<5||roomMaxHalfTiles<roomMinHalfTiles||roomMaxHalfTiles>10))
        throw std::runtime_error("Room range must be 10-20 tiles, minimum no larger than maximum");
    if(mechanicsFingerprint.empty()||mechanicsFingerprint.size()>128)
        throw std::runtime_error("Preset needs a mechanics fingerprint");
}
std::string BalancePreset::json() const {
    validate();std::ostringstream out;out.imbue(std::locale::classic());out<<std::setprecision(9);
    out<<"{\n  \"format\": \"deathward.balance\",\n  \"schema_version\": 75,\n"
       <<"  \"compatibility\": {\"contract\": "<<quoted(Contract)<<", \"content_version\": "<<quoted(ContentVersion)
       <<", \"mechanics_fingerprint\": "<<quoted(mechanicsFingerprint)<<"},\n"
       <<"  \"reference\": {\"source\": "<<quoted(Source)<<", \"executable_sha256\": "<<quoted(SourceHash)
       <<", \"source_floor_contents\": true, \"sacrifice\": "<<sacrificeJson(SacrificeTuning{})<<", \"source_sacrifice_rooms\": true, \"coin_beggar\": "<<coinBeggarJson(CoinBeggarTuning{})<<", \"source_super_secret_rooms\": true, \"source_secret_rooms\": true, \"latch_key\": "<<latchKeyJson(LatchKeyTuning{})<<", \"squeezy\": "<<squeezyJson(SqueezyTuning{})<<", \"source_chest_pool_history\": true, \"wire_coat_hanger\": "<<hangerJson(WireCoatHangerTuning{})<<", \"source_wooden_chest_loot\": true, \"golden_chests\": "<<goldenChestJson(GoldenChestTuning{})<<", \"grab_bags\": "<<grabBagJson(GrabBagTuning{})<<", \"grab_bag_policy\": \"ordinary-shop-bounded-contents-v1\", \"batteries\": "<<batteryJson(BatteryTuning{})<<", \"battery_policy\": \"ordinary-six-charge-shop-v1\", \"shop_level_override\": -1, \"shop_progress_policy\": \"donation-milestones-four-tiers-v1\", \"coin_donation\": "<<donationJson(CoinDonationTuning{})<<", \"coin_donation_policy\": \"ordinary-campaign-bank-v1\", \"blood_machine_explosions\": "<<bloodExplosionsJson(BloodExplosionTuning{})<<", \"blood_machine_explosion_policy\": \"ordinary-blood-machine-blast-v1\", \"keeper\": "<<keeperJson(KeeperTuning{})<<", \"keeper_policy\": \"ordinary-recorded-steam-sale-only-v1\", \"temperance\": "<<temperanceJson(BloodMachineTuning{})<<", \"temperance_policy\": \"normal-blood-machine-bounded-v1\", \"pills\": "<<pillsJson(PillTuning{})<<", \"pill_pool_policy\": \"health-stat-14-bounded-v1\", \"moms_eye_chance_multiplier\": 1, \"moms_eye_calibration\": \"ordinary-volley-luck-v1\", \"attack_fly_movement_multiplier\": 1, \"attack_fly_calibration\": \"player-relative-ordinary-fly-v1\", \"frowning_movement_multiplier\": 1, \"frowning_calibration\": \"player-relative-head-after-ai-v1\", \"round_worm\": "<<roundWormJson(RoundWormTuning{})<<", \"full_fly\": "<<fullFlyJson(FullFlyTuning{})<<", \"room_props\": "<<propsJson(RoomPropsTuning{})<<", \"boss_reward_policy\": \"breakfast-screw-fixed-v1\", \"boss_reward_item\": 25, \"screw\": "<<screwJson(ScrewTuning{})<<", \"opening_boss_policy\": \"supported-basement-monstro-duke-seeded-v1\", \"seeded_bosses\": true, \"duke\": "<<dukeJson(DukeTuning{})<<", \"monstro\": "<<monstroJson(MonstroTuning{})<<", \"book_of_shadows\": "<<bookJson(BookOfShadowsTuning{})<<", \"halo_of_flies\": "<<haloJson(HaloOfFliesTuning{})<<", \"trinkets\": "<<trinketJson(TrinketTuning{})<<", \"yum_heart\": "<<yumJson(YumHeartTuning{})<<", \"brother_bobby\": "<<bobbyJson(BrotherBobbyTuning{})<<", \"treasure_collectible_policy\": \"onion-cricket-bobby-halo-yum-eye-book-bounded-v6\", \"treasure_collectible_pool\": 1, \"cricket_head_strength\": 1, \"shop_collectible_policy\": \"steam-sale-purse-bogo-bounded-v2\", \"shop_collectible_pool\": 1, \"shop_soul_heart_price\": 5, \"shop_bomb_price\": 5, \"shop_stock_policy\": \"basic-level0-recorded-shop-v3\", \"shop_upgrade_price\": 15, \"steam_sale_discounts\": true, \"shop_key_policy\": \"basic-shop-slot-key-v1\", \"shop_key_price\": 5, \"shop_heart_policy\": \"basic-shop-slot-red-heart-v1\", \"shop_heart_price\": 3, \"treasure_upgrade_policy\": \"sad-onion-ordinary-tears-v1\", \"sad_onion_strength\": 1, \"room_lock_policy\": \"ordinary-stage1-free-shops-treasure-v1\", \"keyed_door_policy\": \"ordinary-one-key-v1\", \"keyed_door_cost\": 1, \"inventory_bomb_calibration\": \"source-countdown-shooting-space-v1\", \"inventory_bombs\": "<<bombJson(InventoryBombTuning{})<<", \"coverage\": \"Player, combat, enemy, map and camera configuration; native balance pending\", \"player_speed\": 1, \"walking_pace_at_speed_one\": 4.8, \"room_size_scale\": 1, \"room_size_baseline\": \"larger-compact-v1\", \"route_length_scale\": 1, \"default_zoom_percent\": 160, \"tears_per_second\": "<<numericText(ReferenceTears)<<", \"shot_speed\": 1, \"range_tiles\": 6.5, \"shooting_calibration\": \"accepted-independent-v1\", \"gaper_movement_multiplier\": 1, \"gaper_calibration\": \"player-relative-v1\", \"spider_movement_multiplier\": 1, \"spider_calibration\": \"player-relative-burst-v1\", \"pooter_movement_multiplier\": 1, \"pooter_shot_speed_multiplier\": 1, \"pooter_attack_interval_multiplier\": 1, \"pooter_calibration\": \"player-relative-mode0-v1\", \"player_damage\": 3.5, \"regular_health_multiplier\": 1, \"damage_calibration\": \"source-damage-internal-hp-v1\", \"health_units_per_source\": 3.2, \"combat_room_template\": \"basement-1.47.0-canyon-v1\", \"red_heart_reward_policy\": \"ordinary-normal-rare-gates-off-v1\", \"player_luck\": 0, \"red_heart_timing\": \"appear33-drop25-collect12-30hz-v1\", \"red_heart_appearance_speed\": 1, \"bomb_reward_policy\": \"ordinary-normal-golden-gate-off-cap99-v1\", \"key_reward_policy\": \"ordinary-normal-charged-gate-off-v1\", \"chest_reward_policy\": \"pickup-batches-adapted-v1\", \"coin_reward_policy\": \"ordinary-normal-rare-gates-off-v1\", \"room_heart_layout_policy\": \"basement-native-descriptor-bomb32-v11\", \"room_heart_layouts\": 1},\n"
       <<"  \"resolved\": {\"source_floor_contents\": "<<(sourceFloorContents?"true":"false")<<", \"sacrifice\": "<<sacrificeJson(sacrifice)<<", \"source_sacrifice_rooms\": "<<(sourceSacrificeRooms?"true":"false")<<", \"coin_beggar\": "<<coinBeggarJson(coinBeggar)<<", \"source_super_secret_rooms\": "<<(sourceSuperSecretRooms?"true":"false")<<", \"source_secret_rooms\": "<<(sourceSecretRooms?"true":"false")<<", \"latch_key\": "<<latchKeyJson(latchKey)<<", \"squeezy\": "<<squeezyJson(squeezy)<<", \"source_chest_pool_history\": "<<(sourceChestPoolHistory?"true":"false")<<", \"wire_coat_hanger\": "<<hangerJson(wireCoatHanger)<<", \"source_wooden_chest_loot\": "<<(sourceWoodenChestLoot?"true":"false")<<", \"golden_chests\": "<<goldenChestJson(goldenChests)<<", \"grab_bags\": "<<grabBagJson(grabBags)<<", \"batteries\": "<<batteryJson(batteries)<<", \"shop_level_override\": "<<shopLevelOverride<<", \"coin_donation\": "<<donationJson(coinDonation)<<", \"blood_machine_explosions\": "<<bloodExplosionsJson(bloodExplosions)<<", \"keeper\": "<<keeperJson(keeper)<<", \"temperance\": "<<temperanceJson(temperance)<<", \"pills\": "<<pillsJson(pills)<<", \"moms_eye_chance_multiplier\": "<<numericText(momsEyeChanceMultiplier)<<", \"attack_fly_movement_multiplier\": "<<numericText(attackFlyMovementMultiplier)<<", \"frowning_movement_multiplier\": "<<numericText(frowningMovementMultiplier)<<", \"round_worm\": "<<roundWormJson(roundWorm)<<", \"full_fly\": "<<fullFlyJson(fullFly)<<", \"room_props\": "<<propsJson(roomProps)<<", \"boss_reward_item\": "<<bossRewardItem<<", \"screw\": "<<screwJson(screw)<<", \"seeded_bosses\": "<<(seededBosses?"true":"false")<<", \"duke\": "<<dukeJson(duke)<<", \"monstro\": "<<monstroJson(monstro)<<", \"book_of_shadows\": "<<bookJson(bookOfShadows)<<", \"halo_of_flies\": "<<haloJson(haloOfFlies)<<", \"trinkets\": "<<trinketJson(trinkets)<<", \"yum_heart\": "<<yumJson(yumHeart)<<", \"brother_bobby\": "<<bobbyJson(brotherBobby)<<", \"player_speed\": "<<numericText(playerSpeed)<<", \"room_size_scale\": "<<numericText(roomSizeScale)<<", \"room_min_half_tiles\": "<<roomMinHalfTiles<<", \"room_max_half_tiles\": "<<roomMaxHalfTiles<<", \"route_length_scale\": "<<numericText(routeLengthScale)<<", \"default_zoom_percent\": "<<numericText(defaultZoomPercent)<<", \"tears_per_second\": "<<numericText(tearsPerSecond)<<", \"shot_speed\": "<<numericText(shotSpeed)<<", \"range_tiles\": "<<numericText(rangeTiles)<<", \"gaper_movement_multiplier\": "<<numericText(gaperMovementMultiplier)<<", \"spider_movement_multiplier\": "<<numericText(spiderMovementMultiplier)<<", \"pooter_movement_multiplier\": "<<numericText(pooterMovementMultiplier)<<", \"pooter_shot_speed_multiplier\": "<<numericText(pooterShotSpeedMultiplier)<<", \"pooter_attack_interval_multiplier\": "<<numericText(pooterAttackIntervalMultiplier)<<", \"player_damage\": "<<numericText(playerDamage)<<", \"regular_health_multiplier\": "<<numericText(regularHealthMultiplier)<<", \"source_combat_room\": "<<(sourceCombatRoom?"true":"false")<<", \"red_heart_clear_rewards\": "<<(redHeartClearRewards?"true":"false")<<", \"player_luck\": "<<numericText(playerLuck)<<", \"red_heart_appearance_speed\": "<<numericText(redHeartAppearanceSpeed)<<", \"room_heart_layouts\": "<<roomHeartLayouts<<", \"coin_clear_rewards\": "<<(coinClearRewards?"true":"false")<<", \"bomb_clear_rewards\": "<<(bombClearRewards?"true":"false")<<", \"key_clear_rewards\": "<<(keyClearRewards?"true":"false")<<", \"chest_clear_rewards\": "<<(chestClearRewards?"true":"false")<<", \"inventory_bombs\": "<<bombJson(inventoryBombs)<<", \"keyed_door_cost\": "<<keyedDoorCost<<", \"source_room_locks\": "<<(sourceRoomLocks?"true":"false")<<", \"source_treasure_upgrade\": "<<(sourceTreasureUpgrade?"true":"false")<<", \"sad_onion_strength\": "<<numericText(sadOnionStrength)<<", \"source_shop_heart\": "<<(sourceShopHeart?"true":"false")<<", \"shop_heart_price\": "<<shopHeartPrice<<", \"source_shop_key\": "<<(sourceShopKey?"true":"false")<<", \"shop_key_price\": "<<shopKeyPrice<<", \"source_shop_variation\": "<<(sourceShopVariation?"true":"false")<<", \"steam_sale_discounts\": "<<(steamSaleDiscounts?"true":"false")<<", \"shop_soul_heart_price\": "<<shopSoulHeartPrice<<", \"shop_bomb_price\": "<<shopBombPrice<<", \"shop_upgrade_price\": "<<shopUpgradePrice<<", \"shop_collectible_pool\": "<<shopCollectiblePool<<", \"treasure_collectible_pool\": "<<treasureCollectiblePool<<", \"cricket_head_strength\": "<<numericText(cricketHeadStrength)<<"},\n  \"overrides\": {";
    bool comma=false;
    const auto field=[&](const char *key,float value){out<<(comma?", ":"")<<quoted(key)<<": "<<numericText(value);comma=true;};
    if(trinkets.custom()){out<<"\"trinkets\": "<<trinketJson(trinkets);comma=true;}
    if(yumHeart.custom()){if(comma)out<<", ";out<<"\"yum_heart\": "<<yumJson(yumHeart);comma=true;}
    if(bossRewardItem!=25)field("boss_reward_item",float(bossRewardItem));
    if(attackFlyMovementMultiplier!=1)field("attack_fly_movement_multiplier",attackFlyMovementMultiplier);
    if(frowningMovementMultiplier!=1)field("frowning_movement_multiplier",frowningMovementMultiplier);
    if(roundWorm.custom()){out<<(comma?", ":"")<<"\"round_worm\": "<<roundWormJson(roundWorm);comma=true;}
    if(fullFly.custom()){out<<(comma?", ":"")<<"\"full_fly\": "<<fullFlyJson(fullFly);comma=true;}
    if(roomProps.custom()){out<<(comma?", ":"")<<"\"room_props\": "<<propsJson(roomProps);comma=true;}
    if(screw.custom()){out<<(comma?", ":"")<<"\"screw\": "<<screwJson(screw);comma=true;}
    if(!seededBosses){out<<(comma?", ":"")<<"\"seeded_bosses\": false";comma=true;}
    if(duke.custom()){out<<(comma?", ":"")<<"\"duke\": "<<dukeJson(duke);comma=true;}
    if(monstro.custom()){out<<(comma?", ":"")<<"\"monstro\": "<<monstroJson(monstro);comma=true;}
    if(bookOfShadows.custom()){out<<(comma?", ":"")<<"\"book_of_shadows\": "<<bookJson(bookOfShadows);comma=true;}
    if(haloOfFlies.custom()){out<<(comma?", ":"")<<"\"halo_of_flies\": "<<haloJson(haloOfFlies);comma=true;}
    if(brotherBobby.custom()){out<<(comma?", ":"")<<"\"brother_bobby\": "<<bobbyJson(brotherBobby);comma=true;}
    if(inventoryBombs.custom()){out<<(comma?", ":"")<<"\"inventory_bombs\": "<<bombJson(inventoryBombs);comma=true;}
    if(!sourceShopVariation){out<<(comma?", ":"")<<"\"source_shop_variation\": false";comma=true;}
    if(!steamSaleDiscounts){out<<(comma?", ":"")<<"\"steam_sale_discounts\": false";comma=true;}
    if(sacrifice.custom()){out<<(comma?", ":"")<<"\"sacrifice\": "<<sacrificeJson(sacrifice);comma=true;}
    if(!sourceFloorContents){out<<(comma?", ":"")<<"\"source_floor_contents\": false";comma=true;}
    if(!sourceSacrificeRooms){out<<(comma?", ":"")<<"\"source_sacrifice_rooms\": false";comma=true;}
    if(coinBeggar.custom()){out<<(comma?", ":"")<<"\"coin_beggar\": "<<coinBeggarJson(coinBeggar);comma=true;}
    if(!sourceSuperSecretRooms){out<<(comma?", ":"")<<"\"source_super_secret_rooms\": false";comma=true;}
    if(!sourceSecretRooms){out<<(comma?", ":"")<<"\"source_secret_rooms\": false";comma=true;}
    if(latchKey.custom()){out<<(comma?", ":"")<<"\"latch_key\": "<<latchKeyJson(latchKey);comma=true;}
    if(squeezy.custom()){out<<(comma?", ":"")<<"\"squeezy\": "<<squeezyJson(squeezy);comma=true;}
    if(!sourceChestPoolHistory){out<<(comma?", ":"")<<"\"source_chest_pool_history\": false";comma=true;}
    if(wireCoatHanger.custom()){out<<(comma?", ":"")<<"\"wire_coat_hanger\": "<<hangerJson(wireCoatHanger);comma=true;}
    if(!sourceWoodenChestLoot){out<<(comma?", ":"")<<"\"source_wooden_chest_loot\": false";comma=true;}
    if(goldenChests.custom()){out<<(comma?", ":"")<<"\"golden_chests\": "<<goldenChestJson(goldenChests);comma=true;}
    if(grabBags.custom()){out<<(comma?", ":"")<<"\"grab_bags\": "<<grabBagJson(grabBags);comma=true;}
    if(batteries.custom()){out<<(comma?", ":"")<<"\"batteries\": "<<batteryJson(batteries);comma=true;}
    if(shopLevelOverride!=-1){out<<(comma?", ":"")<<"\"shop_level_override\": "<<shopLevelOverride;comma=true;}
    if(coinDonation.custom()){out<<(comma?", ":"")<<"\"coin_donation\": "<<donationJson(coinDonation);comma=true;}
    if(bloodExplosions.custom()){out<<(comma?", ":"")<<"\"blood_machine_explosions\": "<<bloodExplosionsJson(bloodExplosions);comma=true;}
    if(keeper.custom()){out<<(comma?", ":"")<<"\"keeper\": "<<keeperJson(keeper);comma=true;}
    if(temperance.custom()){out<<(comma?", ":"")<<"\"temperance\": "<<temperanceJson(temperance);comma=true;}
    if(pills.custom()){out<<(comma?", ":"")<<"\"pills\": "<<pillsJson(pills);comma=true;}
    if(momsEyeChanceMultiplier!=1)field("moms_eye_chance_multiplier",momsEyeChanceMultiplier);
    if(treasureCollectiblePool!=1)field("treasure_collectible_pool",float(treasureCollectiblePool));
    if(cricketHeadStrength!=1)field("cricket_head_strength",cricketHeadStrength);
    if(shopCollectiblePool!=1)field("shop_collectible_pool",float(shopCollectiblePool));
    if(shopSoulHeartPrice!=5)field("shop_soul_heart_price",float(shopSoulHeartPrice));
    if(shopBombPrice!=5)field("shop_bomb_price",float(shopBombPrice));
    if(shopUpgradePrice!=15)field("shop_upgrade_price",float(shopUpgradePrice));
    if(!sourceShopKey){out<<(comma?", ":"")<<"\"source_shop_key\": false";comma=true;}
    if(shopKeyPrice!=5)field("shop_key_price",float(shopKeyPrice));
    if(!sourceShopHeart){out<<(comma?", ":"")<<"\"source_shop_heart\": false";comma=true;}
    if(shopHeartPrice!=3)field("shop_heart_price",float(shopHeartPrice));
    if(!sourceTreasureUpgrade){out<<(comma?", ":"")<<"\"source_treasure_upgrade\": false";comma=true;}
    if(sadOnionStrength!=1)field("sad_onion_strength",sadOnionStrength);
    if(!sourceRoomLocks){out<<(comma?", ":"")<<"\"source_room_locks\": false";comma=true;}
    if(keyedDoorCost!=1)field("keyed_door_cost",float(keyedDoorCost));
    if(!coinClearRewards){out<<(comma?", ":"")<<"\"coin_clear_rewards\": false";comma=true;}
    if(!bombClearRewards){out<<(comma?", ":"")<<"\"bomb_clear_rewards\": false";comma=true;}
    if(!keyClearRewards){out<<(comma?", ":"")<<"\"key_clear_rewards\": false";comma=true;}
    if(!chestClearRewards){out<<(comma?", ":"")<<"\"chest_clear_rewards\": false";comma=true;}
    if(!redHeartClearRewards){out<<(comma?", ":"")<<"\"red_heart_clear_rewards\": false";comma=true;}
    if(roomHeartLayouts!=1)field("room_heart_layouts",roomHeartLayouts);
    if(redHeartAppearanceSpeed!=1)field("red_heart_appearance_speed",redHeartAppearanceSpeed);
    if(playerLuck!=ReferenceLuck)field("player_luck",playerLuck);
    if(!sourceCombatRoom){out<<(comma?", ":"")<<"\"source_combat_room\": false";comma=true;}
    if(playerDamage!=ReferenceDamage)field("player_damage",playerDamage);
    if(regularHealthMultiplier!=1)field("regular_health_multiplier",regularHealthMultiplier);
    if(playerSpeed!=1)field("player_speed",playerSpeed);
    if(roomSizeScale!=1)field("room_size_scale",roomSizeScale);
    if(roomMinHalfTiles){field("room_min_half_tiles",float(roomMinHalfTiles));field("room_max_half_tiles",float(roomMaxHalfTiles));}
    if(routeLengthScale!=1)field("route_length_scale",routeLengthScale);
    if(defaultZoomPercent!=ReferenceZoom)field("default_zoom_percent",defaultZoomPercent);
    if(tearsPerSecond!=ReferenceTears)field("tears_per_second",tearsPerSecond);
    if(shotSpeed!=ReferenceShotSpeed)field("shot_speed",shotSpeed);
    if(rangeTiles!=ReferenceRange)field("range_tiles",rangeTiles);
    if(gaperMovementMultiplier!=ReferenceGaperMovement)field("gaper_movement_multiplier",gaperMovementMultiplier);
    if(spiderMovementMultiplier!=ReferenceSpiderMovement)field("spider_movement_multiplier",spiderMovementMultiplier);
    if(pooterMovementMultiplier!=1)field("pooter_movement_multiplier",pooterMovementMultiplier);
    if(pooterShotSpeedMultiplier!=1)field("pooter_shot_speed_multiplier",pooterShotSpeedMultiplier);
    if(pooterAttackIntervalMultiplier!=1)field("pooter_attack_interval_multiplier",pooterAttackIntervalMultiplier);
    out<<"},\n  \"exceptions\": {\"isometric\": true, \"eight_direction_controls\": true, \"universal_dodge\": true, \"immediate_stopping\": true, \"canyon_room_geometry\": true, \"canyon_connections\": true}\n}\n";
    return out.str();
}
std::string BalancePreset::revision() const {
    uint64_t hash=14695981039346656037ULL;
    for(unsigned char c:json()){hash^=c;hash*=1099511628211ULL;}
    std::ostringstream out;out<<std::hex<<std::setw(16)<<std::setfill('0')<<hash;return out.str();
}
void BalancePreset::save(const std::filesystem::path &path) const {
    const auto bytes=json();
    if(path.empty())throw std::runtime_error("Choose a preset file");
    if(!path.parent_path().empty())std::filesystem::create_directories(path.parent_path());
    auto temporary=path;temporary+=".tmp-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    try {
        std::ofstream out(temporary,std::ios::binary|std::ios::trunc);
        out.write(bytes.data(),std::streamsize(bytes.size()));out.close();
        if(!out)throw std::runtime_error("Could not write preset: "+path.string());
#ifdef _WIN32
        if(!MoveFileExW(temporary.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))
            throw std::runtime_error("Could not replace preset: "+path.string());
#else
        std::filesystem::rename(temporary,path);
#endif
        persistBrowserFiles();
    } catch(...) {std::error_code ignored;std::filesystem::remove(temporary,ignored);throw;}
}
bool BalancePreset::sameFloorSettings(const BalancePreset &o) const {
    return shopLevelOverride==o.shopLevelOverride&&roomSizeScale==o.roomSizeScale&&roomMinHalfTiles==o.roomMinHalfTiles&&roomMaxHalfTiles==o.roomMaxHalfTiles&&sourceFloorContents==o.sourceFloorContents&&sourceSacrificeRooms==o.sourceSacrificeRooms&&sourceSuperSecretRooms==o.sourceSuperSecretRooms&&sourceSecretRooms==o.sourceSecretRooms&&roomProps.layouts==o.roomProps.layouts&&bossRewardItem==o.bossRewardItem&&seededBosses==o.seededBosses&&duke.enabled==o.duke.enabled&&monstro.enabled==o.monstro.enabled&&routeLengthScale==o.routeLengthScale&&sourceCombatRoom==o.sourceCombatRoom&&roomHeartLayouts==o.roomHeartLayouts&&sourceRoomLocks==o.sourceRoomLocks&&sourceTreasureUpgrade==o.sourceTreasureUpgrade&&sourceShopHeart==o.sourceShopHeart&&sourceShopKey==o.sourceShopKey&&sourceShopVariation==o.sourceShopVariation&&shopCollectiblePool==o.shopCollectiblePool&&treasureCollectiblePool==o.treasureCollectiblePool;
}
void BalancePreset::copyFloorSettings(const BalancePreset &o) {
    shopLevelOverride=o.shopLevelOverride;
    roomSizeScale=o.roomSizeScale;
    roomMinHalfTiles=o.roomMinHalfTiles;
    roomMaxHalfTiles=o.roomMaxHalfTiles;
    sourceFloorContents=o.sourceFloorContents;
    sourceSacrificeRooms=o.sourceSacrificeRooms;
    sourceSuperSecretRooms=o.sourceSuperSecretRooms;
    sourceSecretRooms=o.sourceSecretRooms;
    roomProps.layouts=o.roomProps.layouts;
    bossRewardItem=o.bossRewardItem;
    seededBosses=o.seededBosses;
    duke.enabled=o.duke.enabled;
    monstro.enabled=o.monstro.enabled;
    routeLengthScale=o.routeLengthScale;
    sourceCombatRoom=o.sourceCombatRoom;
    roomHeartLayouts=o.roomHeartLayouts;
    sourceRoomLocks=o.sourceRoomLocks;
    sourceTreasureUpgrade=o.sourceTreasureUpgrade;
    sourceShopHeart=o.sourceShopHeart;
    sourceShopKey=o.sourceShopKey;
    sourceShopVariation=o.sourceShopVariation;
    shopCollectiblePool=o.shopCollectiblePool;
    treasureCollectiblePool=o.treasureCollectiblePool;
}
BalancePreset BalancePreset::load(const std::filesystem::path &path,const std::string &fingerprint) {
    std::ifstream in(path,std::ios::binary);
    if(!in)throw std::runtime_error("Could not open preset: "+path.string());
    std::string bytes(65537,'\0');in.read(bytes.data(),std::streamsize(bytes.size()));bytes.resize(size_t(in.gcount()));
    if(bytes.size()>65536||in.bad())throw std::runtime_error("Preset unreadable or larger than 64 KiB");
    return parse(bytes,fingerprint);
}
BalancePreset BalancePreset::parse(const std::string &bytes,const std::string &fingerprint) {
    if(bytes.size()>65536)throw std::runtime_error("Preset larger than 64 KiB");
    auto root=Parser(std::move(bytes)).parse();
    root.keys({"format","schema_version","compatibility","reference","resolved","overrides","exceptions"});
    root.at("format").equal("deathward.balance");
    const auto version=root.at("schema_version").numeric();
    if(version!=1&&version!=2&&version!=3&&version!=4&&version!=5&&version!=6&&version!=7&&version!=8&&version!=9&&version!=10&&version!=11&&version!=12&&version!=13&&version!=14&&version!=15&&version!=16&&version!=17&&version!=18&&version!=19&&version!=20&&version!=21&&version!=22&&version!=23&&version!=24&&version!=25&&version!=26&&version!=27&&version!=28&&version!=29&&version!=30&&version!=31&&version!=32&&version!=33&&version!=34&&version!=35&&version!=36&&version!=37&&version!=38&&version!=39&&version!=40&&version!=41&&version!=42&&version!=43&&version!=44&&version!=45&&version!=46&&version!=47&&version!=48&&version!=49&&version!=50&&version!=51&&version!=52&&version!=53&&version!=54&&version!=55&&version!=56&&version!=57&&version!=58&&version!=59&&version!=60&&version!=61&&version!=62&&version!=63&&version!=64&&version!=65&&version!=66&&version!=67&&version!=68&&version!=69&&version!=70&&version!=71&&version!=72&&version!=73&&version!=74&&version!=75)throw std::runtime_error("Unsupported balance preset schema");
    const bool legacy=version==1;
    const auto &compat=root.at("compatibility");compat.keys({"contract","content_version","mechanics_fingerprint"});
    compat.at("contract").equal(legacy?"d01-speed-v1":version==2?"d02-room-size-v2":version==3?"d02-map-v3":version==4?"d02-view-v4":version==5?"d03-shooting-v5":version==6?"d04-gaper-v6":version==7?"d05-spider-v7":version==8?"d06-pooter-v8":version==9?"d07-combat-v9":version==10?"d08-source-room-v10":version==11?"d09a-red-hearts-v11":version==12?"d09a-heart-timing-v12":version==13?"d09a-room-hearts-v13":version==14?"d09a-room-selection-v14":version==15?"d09a-heart-rock-room-v15":version==16?"d09a-room-descriptor-v16":version==17?"d09a-combat-rock-room-v17":version==18?"d09a-four-gaper-room-v18":version==19?"d09b-ordinary-coins-v19":version==20?"ordinary-chests-v20":version==21?"preplaced-chests-v21":version==22?"preplaced-coins-v22":version==23?"d09c-ordinary-keys-v23":version==24?"d09d-ordinary-bombs-v24":version==25?"d10a-inventory-bombs-v25":version==26?"d10b-rock-demolition-v26":version==27?"d10c-keyed-doors-v27":version==28?"d10d-room-locks-v28":version==29?"d11a-sad-onion-v29":version==30?"d12a-shop-heart-v30":version==31?"d12b-shop-key-v31":version==32?"d12c-shop-stock-v32":version==33?"d12d-shop-dynamite-v33":version==34?"d12e-shop-soul-heart-v34":version==35?"d12f-shop-collectibles-v35":version==36?"d11b-treasure-variety-v36":version==37?"pw-f01-brother-bobby-v37":version==38?"pw-a01-yum-heart-v38":version==39?"pw-t01-cancer-v39":version==40?"pw-t02-whip-worm-v40":version==41?"pw-f02-halo-of-flies-v41":version==42?"pw-a02-book-of-shadows-v42":version==43?"d13a-monstro-loop-v43":version==44?"d13b-duke-loop-v44":version==45?"d13c-seeded-bosses-v45":version==46?"d14a1-screw-reward-v46":version==47?"ordinary-room-props-v47":version==48?"d14a2-full-fly-v48":version==49?"d14a3-round-worm-v49":version==50?"d14a4-frowning-room-v50":version==51?"d14a5-mixed-flies-v51":version==52?"d14a7-moms-eye-v52":version==53?"d14a8-coin-purse-v53":version==54?"d14a9-temperance-v54":version==55?"d14a10-recorded-shop-v55":version==56?"d14a11-shopkeeper-v56":version==57?"d14a12-blood-explosions-v57":version==58?"d14a14-coin-donation-v58":version==59?"d14a15-shop-milestones-v59":version==60?"d14a16-shop-batteries-v60":version==61?"d14a17-shop-grab-bags-v61":version==62?"d14a18-bag-bombs-v62":version==63?"d14a19-golden-keys-v63":version==64?"d14a20-golden-chests-v64":version==65?"d14a21-wooden-chest-loot-v65":version==66?"d14a22-wire-coat-hanger-v66":version==67?"d14a23-chest-pool-history-v67":version==68?"d14a24-squeezy-v68":version==69?"d14a25-latch-key-v69":version==70?"d14a26-secret-access-v70":version==71?"d14a28-super-secret-v71":version==72?"d14a30-coin-beggar-v72":version==73?"d14a31-beggar-explosions-v73":version==74?"d14a32-sacrifice-spikes-v74":Contract);compat.at("content_version").equal(ContentVersion);
    // Exact additive item-catalog migrations only; arbitrary content changes fail.
    const auto &storedFingerprint=compat.at("mechanics_fingerprint");
    const bool oldBase=version<=28&&storedFingerprint.kind==Json::String&&storedFingerprint.text=="2ccd5b1c274a302e";
    const bool oldOnion=version<=31&&storedFingerprint.kind==Json::String&&storedFingerprint.text=="57e101e53ba57102";
    const bool oldSale=version<=34&&storedFingerprint.kind==Json::String&&storedFingerprint.text=="53ab4ae76cff6d8";
    const bool oldBogo=version<=35&&storedFingerprint.kind==Json::String&&storedFingerprint.text=="1058a67f0b03cff3";
    const bool oldCricket=version<=36&&storedFingerprint.kind==Json::String&&storedFingerprint.text=="2c70255f590fb92f";
    const bool oldBobby=version<=37&&storedFingerprint.kind==Json::String&&storedFingerprint.text=="eb6516e350a813e7";
    const bool oldYum=version<=38&&storedFingerprint.kind==Json::String&&storedFingerprint.text=="955371c9553b4b4f";
    const bool oldCancer=version<=39&&storedFingerprint.kind==Json::String&&storedFingerprint.text=="44310290ea6adb1f";
    const bool oldWhip=version<=40&&storedFingerprint.kind==Json::String&&storedFingerprint.text=="3df18721421b70ad";
    const bool oldHalo=version<=41&&storedFingerprint.kind==Json::String&&storedFingerprint.text=="7475c3faee57bd46";
    const bool oldBook=version<=42&&storedFingerprint.kind==Json::String&&storedFingerprint.text=="80e8405b577845d2";
    const bool oldMonstro=version<=43&&storedFingerprint.kind==Json::String&&storedFingerprint.text=="2c3f2a99dc3331bf";
    const bool oldDuke=version<=45&&storedFingerprint.kind==Json::String&&storedFingerprint.text=="471220612b68af40";
    const bool oldScrew=version<=47&&storedFingerprint.kind==Json::String&&storedFingerprint.text=="859917e69e266ce4";
    const bool oldFullFly=version<=48&&storedFingerprint.kind==Json::String&&storedFingerprint.text=="6379db35e7cf0d23";
    const bool oldRoundWorm=version<=51&&storedFingerprint.kind==Json::String&&storedFingerprint.text=="112a252173ba98d0";
    const bool oldMomsEye=version<=52&&storedFingerprint.kind==Json::String&&storedFingerprint.text=="ff9ac597a5f92395";
    const bool oldPurse=version<=53&&storedFingerprint.kind==Json::String&&storedFingerprint.text=="983f9891046b7e94";
    const bool oldBeforeHanger=version<=65&&storedFingerprint.kind==Json::String&&storedFingerprint.text=="6e7b8382ade04b60";
    const bool oldBeforeSqueezy=version<=67&&storedFingerprint.kind==Json::String&&storedFingerprint.text=="162eac0ee3e7f012";
    const bool oldBeforeLatchKey=version<=68&&storedFingerprint.kind==Json::String&&storedFingerprint.text=="cb96b1960c3b4872";
    const bool oldBeforeBeggar=version<=71&&storedFingerprint.kind==Json::String&&storedFingerprint.text=="8585a1cbaea89574";
    const bool additiveMigration=((oldBase||oldOnion||oldSale||oldBogo||oldCricket||oldBobby||oldYum||oldCancer||oldWhip||oldHalo||oldBook||oldMonstro||oldDuke||oldScrew||oldFullFly||oldRoundWorm||oldMomsEye||oldPurse||oldBeforeHanger||oldBeforeSqueezy||oldBeforeLatchKey||oldBeforeBeggar)&&fingerprint=="fd4d1164aa46305e")||((oldBase||oldOnion||oldSale||oldBogo||oldCricket||oldBobby||oldYum||oldCancer||oldWhip||oldHalo||oldBook||oldMonstro||oldDuke||oldScrew||oldFullFly||oldRoundWorm||oldMomsEye||oldPurse||oldBeforeHanger||oldBeforeSqueezy||oldBeforeLatchKey)&&fingerprint=="8585a1cbaea89574")||((oldBase||oldOnion||oldSale||oldBogo||oldCricket||oldBobby||oldYum||oldCancer||oldWhip||oldHalo||oldBook||oldMonstro||oldDuke||oldScrew||oldFullFly||oldRoundWorm||oldMomsEye||oldPurse||oldBeforeHanger||oldBeforeSqueezy)&&fingerprint=="cb96b1960c3b4872")||((oldBase||oldOnion||oldSale||oldBogo||oldCricket||oldBobby||oldYum||oldCancer||oldWhip||oldHalo||oldBook||oldMonstro||oldDuke||oldScrew||oldFullFly||oldRoundWorm||oldMomsEye||oldPurse||oldBeforeHanger)&&fingerprint=="162eac0ee3e7f012")||((oldBase||oldOnion||oldSale||oldBogo||oldCricket||oldBobby||oldYum||oldCancer||oldWhip||oldHalo||oldBook||oldMonstro||oldDuke||oldScrew||oldFullFly||oldRoundWorm||oldMomsEye||oldPurse)&&fingerprint=="6e7b8382ade04b60")||((oldBase||oldOnion||oldSale||oldBogo||oldCricket||oldBobby||oldYum||oldCancer||oldWhip||oldHalo||oldBook||oldMonstro||oldDuke||oldScrew||oldFullFly||oldRoundWorm||oldMomsEye)&&fingerprint=="983f9891046b7e94")||((oldBase||oldOnion||oldSale||oldBogo||oldCricket||oldBobby||oldYum||oldCancer||oldWhip||oldHalo||oldBook||oldMonstro||oldDuke||oldScrew||oldFullFly||oldRoundWorm)&&fingerprint=="ff9ac597a5f92395")||((oldBase||oldOnion||oldSale||oldBogo||oldCricket||oldBobby||oldYum||oldCancer||oldWhip||oldHalo||oldBook||oldMonstro||oldDuke||oldScrew||oldFullFly)&&fingerprint=="112a252173ba98d0")||((oldBase||oldOnion||oldSale||oldBogo||oldCricket||oldBobby||oldYum||oldCancer||oldWhip||oldHalo||oldBook||oldMonstro||oldDuke||oldScrew)&&fingerprint=="6379db35e7cf0d23")||((oldBase||oldOnion||oldSale||oldBogo||oldCricket||oldBobby||oldYum||oldCancer||oldWhip||oldHalo||oldBook||oldMonstro||oldDuke)&&fingerprint=="859917e69e266ce4")||((oldBase||oldOnion||oldSale||oldBogo||oldCricket||oldBobby||oldYum||oldCancer||oldWhip||oldHalo||oldBook||oldMonstro)&&fingerprint=="471220612b68af40")||((oldBase||oldOnion||oldSale||oldBogo||oldCricket||oldBobby||oldYum||oldCancer||oldWhip||oldHalo||oldBook)&&fingerprint=="2c3f2a99dc3331bf")||((oldBase||oldOnion||oldSale||oldBogo||oldCricket||oldBobby||oldYum||oldCancer||oldWhip||oldHalo)&&fingerprint=="80e8405b577845d2")||((oldBase||oldOnion||oldSale||oldBogo||oldCricket||oldBobby||oldYum||oldCancer||oldWhip)&&fingerprint=="7475c3faee57bd46")||((oldBase||oldOnion||oldSale||oldBogo||oldCricket||oldBobby||oldYum||oldCancer)&&fingerprint=="3df18721421b70ad")||((oldBase||oldOnion||oldSale||oldBogo||oldCricket||oldBobby||oldYum)&&fingerprint=="44310290ea6adb1f")||((oldBase||oldOnion||oldSale||oldBogo||oldCricket||oldBobby)&&fingerprint=="955371c9553b4b4f")||((oldBase||oldOnion||oldSale||oldBogo||oldCricket)&&fingerprint=="eb6516e350a813e7")||(oldBase&&(fingerprint=="57e101e53ba57102"||fingerprint=="53ab4ae76cff6d8"||fingerprint=="1058a67f0b03cff3"||fingerprint=="2c70255f590fb92f"))||
        (oldOnion&&(fingerprint=="53ab4ae76cff6d8"||fingerprint=="1058a67f0b03cff3"||fingerprint=="2c70255f590fb92f"))||
        (oldSale&&(fingerprint=="1058a67f0b03cff3"||fingerprint=="2c70255f590fb92f"))||
        (oldBogo&&fingerprint=="2c70255f590fb92f");
    if(!additiveMigration)storedFingerprint.equal(fingerprint.c_str());
    auto ref=root.at("reference");
    if(version>=75){const auto &v=ref.at("source_floor_contents");if(v.kind!=Json::Boolean||!v.flag)throw std::runtime_error("Whole-room reference cannot change");ref.fields.erase("source_floor_contents");}
    if(version>=74){if(readSacrifice(ref.at("sacrifice"))!=SacrificeTuning{})throw std::runtime_error("Sacrifice reference cannot change");ref.fields.erase("sacrifice");const auto &v=ref.at("source_sacrifice_rooms");if(v.kind!=Json::Boolean||!v.flag)throw std::runtime_error("Sacrifice room reference cannot change");ref.fields.erase("source_sacrifice_rooms");}
    if(version>=72){if(readCoinBeggar(ref.at("coin_beggar"),int(version))!=CoinBeggarTuning{})throw std::runtime_error("Coin beggar reference cannot change");ref.fields.erase("coin_beggar");}
    if(version>=71){const auto &v=ref.at("source_super_secret_rooms");if(v.kind!=Json::Boolean||!v.flag)throw std::runtime_error("Super-secret reference cannot change");ref.fields.erase("source_super_secret_rooms");}
    if(version>=70){const auto &v=ref.at("source_secret_rooms");if(v.kind!=Json::Boolean||!v.flag)throw std::runtime_error("Secret access reference cannot change");ref.fields.erase("source_secret_rooms");}
    if(version>=69){if(readLatchKey(ref.at("latch_key"))!=LatchKeyTuning{})throw std::runtime_error("Latch Key reference cannot change");ref.fields.erase("latch_key");}
    if(version>=68){if(readSqueezy(ref.at("squeezy"))!=SqueezyTuning{})throw std::runtime_error("Squeezy reference cannot change");ref.fields.erase("squeezy");}
    if(version>=67){const auto &v=ref.at("source_chest_pool_history");if(v.kind!=Json::Boolean||!v.flag)throw std::runtime_error("Chest pool reference cannot change");ref.fields.erase("source_chest_pool_history");}
    if(version>=66){if(readHanger(ref.at("wire_coat_hanger"))!=WireCoatHangerTuning{})throw std::runtime_error("Wire Coat Hanger reference cannot change");ref.fields.erase("wire_coat_hanger");}
    if(version>=65){const auto &v=ref.at("source_wooden_chest_loot");if(v.kind!=Json::Boolean||!v.flag)throw std::runtime_error("Wooden chest reference cannot change");ref.fields.erase("source_wooden_chest_loot");}
    if(version>=64){if(readGoldenChest(ref.at("golden_chests"))!=GoldenChestTuning{})throw std::runtime_error("Golden chest reference cannot change");ref.fields.erase("golden_chests");}
    if(version>=61){if(readGrabBag(ref.at("grab_bags"),int(version))!=GrabBagTuning{})throw std::runtime_error("Grab bag reference cannot change");ref.at("grab_bag_policy").equal("ordinary-shop-bounded-contents-v1");ref.fields.erase("grab_bags");ref.fields.erase("grab_bag_policy");}
    if(version>=60){if(readBattery(ref.at("batteries"))!=BatteryTuning{})throw std::runtime_error("Battery reference cannot change");ref.at("battery_policy").equal("ordinary-six-charge-shop-v1");ref.fields.erase("batteries");ref.fields.erase("battery_policy");}
    if(version>=59){if(ref.at("shop_level_override").numeric()!=-1)throw std::runtime_error("Reference shop level cannot change");ref.at("shop_progress_policy").equal("donation-milestones-four-tiers-v1");ref.fields.erase("shop_level_override");ref.fields.erase("shop_progress_policy");}
    if(version>=58){if(readDonation(ref.at("coin_donation")).custom())throw std::runtime_error("Reference coin donation cannot change");ref.at("coin_donation_policy").equal("ordinary-campaign-bank-v1");ref.fields.erase("coin_donation");ref.fields.erase("coin_donation_policy");}
    if(version>=57){if(readBloodExplosions(ref.at("blood_machine_explosions")).custom())throw std::runtime_error("Reference blood-machine explosions cannot change");ref.at("blood_machine_explosion_policy").equal("ordinary-blood-machine-blast-v1");ref.fields.erase("blood_machine_explosions");ref.fields.erase("blood_machine_explosion_policy");}
    if(version>=56){if(readKeeper(ref.at("keeper")).custom())throw std::runtime_error("Reference keeper cannot change");ref.at("keeper_policy").equal("ordinary-recorded-steam-sale-only-v1");ref.fields.erase("keeper");ref.fields.erase("keeper_policy");}
    if(version>=54){if(readTemperance(ref.at("temperance")).custom())throw std::runtime_error("Reference Temperance cannot change");ref.at("temperance_policy").equal("normal-blood-machine-bounded-v1");ref.fields.erase("temperance");ref.fields.erase("temperance_policy");}
    if(version>=53){if(readPills(ref.at("pills")).custom())throw std::runtime_error("Reference pills cannot change");ref.at("pill_pool_policy").equal("health-stat-14-bounded-v1");ref.fields.erase("pills");ref.fields.erase("pill_pool_policy");}
    if(version>=52) {
        if(ref.at("moms_eye_chance_multiplier").numeric()!=1)throw std::runtime_error("Reference Mom's Eye chance cannot change");
        ref.at("moms_eye_calibration").equal("ordinary-volley-luck-v1");
        ref.fields.erase("moms_eye_chance_multiplier");ref.fields.erase("moms_eye_calibration");
    }
    if(version>=51) {
        if(ref.at("attack_fly_movement_multiplier").numeric()!=1)throw std::runtime_error("Reference Attack Fly movement cannot change");
        ref.at("attack_fly_calibration").equal("player-relative-ordinary-fly-v1");
        ref.fields.erase("attack_fly_movement_multiplier");ref.fields.erase("attack_fly_calibration");
    }
    if(version>=50) {
        if(ref.at("frowning_movement_multiplier").numeric()!=1)throw std::runtime_error("Reference Frowning movement cannot change");
        ref.at("frowning_calibration").equal("player-relative-head-after-ai-v1");
        ref.fields.erase("frowning_movement_multiplier");ref.fields.erase("frowning_calibration");
    }
    if(version>=49){if(readRoundWorm(ref.at("round_worm")).custom())throw std::runtime_error("Reference Round Worm cannot change");ref.fields.erase("round_worm");}
    if(version>=48){if(readFullFly(ref.at("full_fly")).custom())throw std::runtime_error("Reference Full Fly cannot change");ref.fields.erase("full_fly");}
    if(version>=47) {
        if(readProps(ref.at("room_props")).custom())throw std::runtime_error("Reference props cannot change");
        ref.fields.erase("room_props");
    }
    if(version>=46) {
        ref.at("boss_reward_policy").equal("breakfast-screw-fixed-v1");
        if(ref.at("boss_reward_item").numeric()!=25||readScrew(ref.at("screw")).custom())throw std::runtime_error("Reference boss reward cannot change");
        ref.fields.erase("boss_reward_policy");ref.fields.erase("boss_reward_item");ref.fields.erase("screw");
    }
    if(version>=45) {
        ref.at("opening_boss_policy").equal("supported-basement-monstro-duke-seeded-v1");
        const auto &enabled=ref.at("seeded_bosses");
        if(enabled.kind!=Json::Boolean||!enabled.flag)throw std::runtime_error("Reference boss selection cannot change");
        ref.fields.erase("opening_boss_policy");ref.fields.erase("seeded_bosses");
    }
    if(version>=44){if(readDuke(ref.at("duke")).custom())throw std::runtime_error("Reference Duke values cannot change");ref.fields.erase("duke");}
    if(version>=43){if(readMonstro(ref.at("monstro")).custom())throw std::runtime_error("Reference boss values cannot change");ref.fields.erase("monstro");}
    if(version>=42){if(readBook(ref.at("book_of_shadows")).custom())throw std::runtime_error("Reference protection values cannot change");ref.fields.erase("book_of_shadows");}
    if(version>=41){if(readHalo(ref.at("halo_of_flies")).custom())throw std::runtime_error("Reference orbital values cannot change");ref.fields.erase("halo_of_flies");}
    if(version>=39){if(readTrinkets(ref.at("trinkets"),int(version)).custom())throw std::runtime_error("Reference trinkets cannot change");ref.fields.erase("trinkets");}
    if(version>=38){if(readYum(ref.at("yum_heart")).custom())throw std::runtime_error("Reference active values cannot change");ref.fields.erase("yum_heart");}
    if(version>=37) {
        if(readBobby(ref.at("brother_bobby")).custom())throw std::runtime_error("Reference familiar values cannot change");
        ref.fields.erase("brother_bobby");
    }
    if(version>=36) {
        ref.at("treasure_collectible_policy").equal(version>=52?"onion-cricket-bobby-halo-yum-eye-book-bounded-v6":version>=42?"onion-cricket-bobby-halo-yum-book-bounded-v5":version>=41?"onion-cricket-bobby-halo-yum-bounded-v4":version>=38?"onion-cricket-bobby-yum-bounded-v3":version>=37?"onion-cricket-bobby-bounded-v2":"onion-cricket-bounded-v1");
        if(ref.at("treasure_collectible_pool").numeric()!=1||ref.at("cricket_head_strength").numeric()!=1)throw std::runtime_error("Reference treasure values cannot change");
        ref.fields.erase("treasure_collectible_policy");ref.fields.erase("treasure_collectible_pool");ref.fields.erase("cricket_head_strength");
    }
    if(version>=35) {
        ref.at("shop_collectible_policy").equal(version>=53?"steam-sale-purse-bogo-bounded-v2":"steam-sale-bogo-bounded-v1");
        if(ref.at("shop_collectible_pool").numeric()!=1)throw std::runtime_error("Reference shop pool cannot change");
        ref.fields.erase("shop_collectible_policy");ref.fields.erase("shop_collectible_pool");
    }
    if(version>=34) {
        if(ref.at("shop_soul_heart_price").numeric()!=5)throw std::runtime_error("Reference soul-heart price cannot change");
        ref.fields.erase("shop_soul_heart_price");
    }
    if(version>=33) {
        if(ref.at("shop_bomb_price").numeric()!=5)throw std::runtime_error("Reference dynamite price cannot change");
        ref.fields.erase("shop_bomb_price");
    }
    if(version>=32) {
        ref.at("shop_stock_policy").equal(version>=55?"basic-level0-recorded-shop-v3":version>=35?"basic-level0-supported-categories-v2":"basic-level0-steam-sale-bounded-v1");
        if(ref.at("shop_upgrade_price").numeric()!=15||ref.at("steam_sale_discounts").kind!=Json::Boolean||!ref.at("steam_sale_discounts").flag)
            throw std::runtime_error("Reference shop stock values cannot change");
        ref.fields.erase("shop_stock_policy");ref.fields.erase("shop_upgrade_price");ref.fields.erase("steam_sale_discounts");
    }
    if(version>=31) {
        ref.at("shop_key_policy").equal("basic-shop-slot-key-v1");
        if(ref.at("shop_key_price").numeric()!=5)throw std::runtime_error("Reference shop key price cannot change");
        ref.fields.erase("shop_key_policy");ref.fields.erase("shop_key_price");
    }
    if(version>=30) {
        ref.at("shop_heart_policy").equal("basic-shop-slot-red-heart-v1");
        if(ref.at("shop_heart_price").numeric()!=3)throw std::runtime_error("Reference shop heart price cannot change");
        ref.fields.erase("shop_heart_policy");ref.fields.erase("shop_heart_price");
    }
    if(version>=29) {
        ref.at("treasure_upgrade_policy").equal("sad-onion-ordinary-tears-v1");
        if(ref.at("sad_onion_strength").numeric()!=1)throw std::runtime_error("Reference Sad Onion strength cannot change");
        ref.fields.erase("treasure_upgrade_policy");ref.fields.erase("sad_onion_strength");
    }
    if(version>=28){ref.at("room_lock_policy").equal("ordinary-stage1-free-shops-treasure-v1");ref.fields.erase("room_lock_policy");}
    if(version>=27) {
        ref.at("keyed_door_policy").equal("ordinary-one-key-v1");
        if(ref.at("keyed_door_cost").numeric()!=1)throw std::runtime_error("Reference key cost cannot change");
        ref.fields.erase("keyed_door_policy");ref.fields.erase("keyed_door_cost");
    }
    if(version>=25) {
        ref.at("inventory_bomb_calibration").equal("source-countdown-shooting-space-v1");
        if(readBombTuning(ref.at("inventory_bombs"),version>=26).custom())throw std::runtime_error("Reference dynamite values cannot change");
        ref.fields.erase("inventory_bomb_calibration");ref.fields.erase("inventory_bombs");
    }
    if(version>=24){ref.at("bomb_reward_policy").equal("ordinary-normal-golden-gate-off-cap99-v1");ref.fields.erase("bomb_reward_policy");}
    if(version>=23){ref.at("key_reward_policy").equal("ordinary-normal-charged-gate-off-v1");ref.fields.erase("key_reward_policy");}
    if(version>=20){ref.at("chest_reward_policy").equal("pickup-batches-adapted-v1");ref.fields.erase("chest_reward_policy");}
    if(version>=19){ref.at("coin_reward_policy").equal("ordinary-normal-rare-gates-off-v1");ref.fields.erase("coin_reward_policy");}
    if(version>=13) {
        ref.at("room_heart_layout_policy").equal(version==13?"basement-normal-1to5-heart-layer-v1":version==14?"basement-normal-1to5-native-selector-v2":version==15?"basement-native-selector-rock-room91-v3":version==16?"basement-native-descriptor-rock-room91-v4":version==17?"basement-native-descriptor-rooms4-91-v5":version==18?"basement-native-descriptor-rooms4-91-108-v6":version<=20?"basement-native-descriptor-gaper-rocks-v7":version==21?"basement-native-descriptor-chest31-v8":version==22?"basement-native-descriptor-coin30-v9":version==23?"basement-native-descriptor-key214-v10":"basement-native-descriptor-bomb32-v11");
        if(ref.at("room_heart_layouts").numeric()!=1)throw std::runtime_error("Reference room-heart policy cannot change");
        ref.fields.erase("room_heart_layout_policy");ref.fields.erase("room_heart_layouts");
    }
    if(version>=12) {
        ref.at("red_heart_timing").equal("appear33-drop25-collect12-30hz-v1");
        if(ref.at("red_heart_appearance_speed").numeric()!=1)throw std::runtime_error("Reference heart appearance speed cannot change");
        ref.fields.erase("red_heart_timing");ref.fields.erase("red_heart_appearance_speed");
    }
    if(version>=11) {
        ref.at("red_heart_reward_policy").equal("ordinary-normal-rare-gates-off-v1");
        if(ref.at("player_luck").numeric()!=ReferenceLuck)throw std::runtime_error("Reference Luck cannot change");
        ref.fields.erase("red_heart_reward_policy");ref.fields.erase("player_luck");
    }
    if(version>=10) {
        ref.at("combat_room_template").equal("basement-1.47.0-canyon-v1");
        ref.fields.erase("combat_room_template");
    }
    if(legacy)ref.keys({"source","executable_sha256","coverage","player_speed","walking_pace_at_speed_one"});
    else {
        if(version==2)ref.keys({"source","executable_sha256","coverage","player_speed","walking_pace_at_speed_one","room_size_scale","room_size_baseline"});
        else {
            if(version==3)ref.keys({"source","executable_sha256","coverage","player_speed","walking_pace_at_speed_one","room_size_scale","room_size_baseline","route_length_scale"});
            else {
                if(version==4)ref.keys({"source","executable_sha256","coverage","player_speed","walking_pace_at_speed_one","room_size_scale","room_size_baseline","route_length_scale","default_zoom_percent"});
                else {
                    if(version==5)ref.keys({"source","executable_sha256","coverage","player_speed","walking_pace_at_speed_one","room_size_scale","room_size_baseline","route_length_scale","default_zoom_percent","tears_per_second","shot_speed","range_tiles","shooting_calibration"});
                    else if(version==6)ref.keys({"source","executable_sha256","coverage","player_speed","walking_pace_at_speed_one","room_size_scale","room_size_baseline","route_length_scale","default_zoom_percent","tears_per_second","shot_speed","range_tiles","shooting_calibration","gaper_movement_multiplier","gaper_calibration"});
                    else if(version==7)ref.keys({"source","executable_sha256","coverage","player_speed","walking_pace_at_speed_one","room_size_scale","room_size_baseline","route_length_scale","default_zoom_percent","tears_per_second","shot_speed","range_tiles","shooting_calibration","gaper_movement_multiplier","gaper_calibration","spider_movement_multiplier","spider_calibration"});
                    else if(version==8)ref.keys({"source","executable_sha256","coverage","player_speed","walking_pace_at_speed_one","room_size_scale","room_size_baseline","route_length_scale","default_zoom_percent","tears_per_second","shot_speed","range_tiles","shooting_calibration","gaper_movement_multiplier","gaper_calibration","spider_movement_multiplier","spider_calibration","pooter_movement_multiplier","pooter_shot_speed_multiplier","pooter_attack_interval_multiplier","pooter_calibration"});
                    else ref.keys({"source","executable_sha256","coverage","player_speed","walking_pace_at_speed_one","room_size_scale","room_size_baseline","route_length_scale","default_zoom_percent","tears_per_second","shot_speed","range_tiles","shooting_calibration","gaper_movement_multiplier","gaper_calibration","spider_movement_multiplier","spider_calibration","pooter_movement_multiplier","pooter_shot_speed_multiplier","pooter_attack_interval_multiplier","pooter_calibration","player_damage","regular_health_multiplier","damage_calibration","health_units_per_source"});
                    if(version>=6) {
                        ref.at("gaper_calibration").equal("player-relative-v1");
                        if(ref.at("gaper_movement_multiplier").numeric()!=ReferenceGaperMovement)throw std::runtime_error("Reference Gaper movement cannot be overridden");
                    }
                    if(version>=7) {
                        ref.at("spider_calibration").equal("player-relative-burst-v1");
                        if(ref.at("spider_movement_multiplier").numeric()!=ReferenceSpiderMovement)throw std::runtime_error("Reference Spider movement cannot be overridden");
                    }
                    if(version>=8) {
                        ref.at("pooter_calibration").equal("player-relative-mode0-v1");
                        for(const auto key:{"pooter_movement_multiplier","pooter_shot_speed_multiplier","pooter_attack_interval_multiplier"})
                            if(ref.at(key).numeric()!=1)throw std::runtime_error("Reference Pooter values cannot be overridden");
                    }
                    ref.at("shooting_calibration").equal("accepted-independent-v1");
                    if(float(ref.at("tears_per_second").numeric())!=ReferenceTears||ref.at("shot_speed").numeric()!=ReferenceShotSpeed||ref.at("range_tiles").numeric()!=ReferenceRange)
                        throw std::runtime_error("Reference shooting values cannot be overridden");
                }
                if(ref.at("default_zoom_percent").numeric()!=ReferenceZoom)throw std::runtime_error("Reference zoom cannot be overridden");}
            if(ref.at("route_length_scale").numeric()!=1)throw std::runtime_error("Reference route length cannot be overridden");}
        ref.at("room_size_baseline").equal("larger-compact-v1");
        if(ref.at("room_size_scale").numeric()!=1)throw std::runtime_error("Reference room size cannot be overridden");}
    if(version>=9) {
        ref.at("damage_calibration").equal("source-damage-internal-hp-v1");
        if(ref.at("player_damage").numeric()!=ReferenceDamage||ref.at("regular_health_multiplier").numeric()!=1||ref.at("health_units_per_source").numeric()!=3.2)
            throw std::runtime_error("Reference damage/HP values cannot be overridden");
    }
    ref.at("source").equal(Source);ref.at("executable_sha256").equal(SourceHash);
    ref.at("coverage").equal(legacy?"Speed configuration only; native balance pending":version==2?"Speed and room-size configuration; native balance pending":version==3?"Speed and map configuration; native balance pending":version==4?"Speed, map and camera configuration; native balance pending":version==5?"Player, shooting, map and camera configuration; native balance pending":version==6?"Player, shooting, Gaper, map and camera configuration; native balance pending":version==7?"Player, shooting, Gaper, Spider, map and camera configuration; native balance pending":version==8?"Player, shooting, Gaper, Spider, Pooter, map and camera configuration; native balance pending":"Player, combat, enemy, map and camera configuration; native balance pending");
    if(ref.at("player_speed").numeric()!=1||ref.at("walking_pace_at_speed_one").numeric()!=4.8)
        throw std::runtime_error("Reference values cannot be overridden; edit resolved and overrides");
    auto resolved=root.at("resolved");
    bool wholeRooms=true;
    if(version>=75){const auto &v=resolved.at("source_floor_contents");if(v.kind!=Json::Boolean)throw std::runtime_error("Invalid whole-room setting");wholeRooms=v.flag;resolved.fields.erase("source_floor_contents");}
    bool sacrificeRooms=true;SacrificeTuning sacrifice;
    if(version>=74){sacrifice=readSacrifice(resolved.at("sacrifice"));resolved.fields.erase("sacrifice");const auto &v=resolved.at("source_sacrifice_rooms");if(v.kind!=Json::Boolean)throw std::runtime_error("Invalid sacrifice room setting");sacrificeRooms=v.flag;resolved.fields.erase("source_sacrifice_rooms");}
    bool superSecretRooms=true;
    CoinBeggarTuning coinBeggar;
    if(version>=72){coinBeggar=readCoinBeggar(resolved.at("coin_beggar"),int(version));resolved.fields.erase("coin_beggar");}
    if(version>=71){const auto &v=resolved.at("source_super_secret_rooms");if(v.kind!=Json::Boolean)throw std::runtime_error("Invalid super-secret setting");superSecretRooms=v.flag;resolved.fields.erase("source_super_secret_rooms");}
    bool secretRooms=true;
    if(version>=70){const auto &v=resolved.at("source_secret_rooms");if(v.kind!=Json::Boolean)throw std::runtime_error("Invalid secret access setting");secretRooms=v.flag;resolved.fields.erase("source_secret_rooms");}
    LatchKeyTuning latchKey;
    if(version>=69){latchKey=readLatchKey(resolved.at("latch_key"));resolved.fields.erase("latch_key");}
    SqueezyTuning squeezy;
    if(version>=68){squeezy=readSqueezy(resolved.at("squeezy"));resolved.fields.erase("squeezy");}
    bool poolHistory=true;
    if(version>=67){const auto &v=resolved.at("source_chest_pool_history");if(v.kind!=Json::Boolean)throw std::runtime_error("Invalid chest pool history control");poolHistory=v.flag;resolved.fields.erase("source_chest_pool_history");}
    WireCoatHangerTuning hanger;
    if(version>=66){hanger=readHanger(resolved.at("wire_coat_hanger"));resolved.fields.erase("wire_coat_hanger");}
    bool sourceWooden=true;
    if(version>=65){const auto &v=resolved.at("source_wooden_chest_loot");if(v.kind!=Json::Boolean)throw std::runtime_error("Invalid wooden chest control");sourceWooden=v.flag;resolved.fields.erase("source_wooden_chest_loot");}
    GoldenChestTuning goldenChests;
    if(version>=64){goldenChests=readGoldenChest(resolved.at("golden_chests"));resolved.fields.erase("golden_chests");}
    GrabBagTuning grabBags;
    if(version>=61){grabBags=readGrabBag(resolved.at("grab_bags"),int(version));resolved.fields.erase("grab_bags");}
    BatteryTuning batteries;
    if(version>=60){batteries=readBattery(resolved.at("batteries"));resolved.fields.erase("batteries");}
    int shopLevel=-1;
    if(version>=59){const auto n=resolved.at("shop_level_override").numeric();if(n < -1||n>4||n!=std::floor(n))throw std::runtime_error("Invalid shop level");shopLevel=int(n);resolved.fields.erase("shop_level_override");}
    CoinDonationTuning coinDonation;
    if(version>=58){coinDonation=readDonation(resolved.at("coin_donation"));resolved.fields.erase("coin_donation");}
    BloodExplosionTuning bloodExplosions;
    if(version>=57){bloodExplosions=readBloodExplosions(resolved.at("blood_machine_explosions"));resolved.fields.erase("blood_machine_explosions");}
    KeeperTuning keeper;
    if(version>=56){keeper=readKeeper(resolved.at("keeper"));resolved.fields.erase("keeper");}
    BloodMachineTuning temperance;
    if(version>=54){temperance=readTemperance(resolved.at("temperance"));resolved.fields.erase("temperance");}
    PillTuning pills;
    if(version>=53){pills=readPills(resolved.at("pills"));resolved.fields.erase("pills");}
    double momsEye=1;
    if(version>=52){momsEye=resolved.at("moms_eye_chance_multiplier").numeric();resolved.fields.erase("moms_eye_chance_multiplier");}
    if(momsEye<0||momsEye>2)throw std::runtime_error("Invalid Mom's Eye multiplier");
    double attackFly=1;
    if(version>=51){attackFly=resolved.at("attack_fly_movement_multiplier").numeric();resolved.fields.erase("attack_fly_movement_multiplier");}
    if(attackFly<.1||attackFly>2)throw std::runtime_error("Attack Fly movement must be between 10% and 200%");
    double frowning=1;
    if(version>=50){frowning=resolved.at("frowning_movement_multiplier").numeric();resolved.fields.erase("frowning_movement_multiplier");}
    if(frowning<.1||frowning>2)throw std::runtime_error("Frowning movement must be between 10% and 200%");
    RoundWormTuning roundWorm;
    if(version>=49){roundWorm=readRoundWorm(resolved.at("round_worm"));resolved.fields.erase("round_worm");}
    FullFlyTuning fullFly;
    if(version>=48){fullFly=readFullFly(resolved.at("full_fly"));resolved.fields.erase("full_fly");}
    RoomPropsTuning props;
    if(version>=47){props=readProps(resolved.at("room_props"));resolved.fields.erase("room_props");}
    int bossRewardItem=25;ScrewTuning screw;
    if(version>=46) {
        const double reward=resolved.at("boss_reward_item").numeric();
        if(reward!=25&&reward!=255)throw std::runtime_error("Unsupported boss reward");
        bossRewardItem=int(reward);screw=readScrew(resolved.at("screw"));
        resolved.fields.erase("boss_reward_item");resolved.fields.erase("screw");
    }
    bool seededBosses=false; // Schemas1-44 retain the previously selected fixed boss.
    if(version>=45) {
        const auto &enabled=resolved.at("seeded_bosses");
        if(enabled.kind!=Json::Boolean)throw std::runtime_error("Seeded boss selection must be boolean");
        seededBosses=enabled.flag;resolved.fields.erase("seeded_bosses");
    }
    DukeTuning duke;
    if(version>=44){duke=readDuke(resolved.at("duke"));resolved.fields.erase("duke");}
    MonstroTuning monstro;
    if(version>=43){monstro=readMonstro(resolved.at("monstro"));resolved.fields.erase("monstro");}
    BookOfShadowsTuning book;
    if(version>=42){book=readBook(resolved.at("book_of_shadows"));resolved.fields.erase("book_of_shadows");}
    HaloOfFliesTuning halo;
    if(version>=41){halo=readHalo(resolved.at("halo_of_flies"));resolved.fields.erase("halo_of_flies");}
    TrinketTuning trinkets;
    if(version>=39){trinkets=readTrinkets(resolved.at("trinkets"),int(version));resolved.fields.erase("trinkets");}
    YumHeartTuning yum;
    if(version>=38){yum=readYum(resolved.at("yum_heart"));resolved.fields.erase("yum_heart");}
    BrotherBobbyTuning bobby;
    if(version>=37){bobby=readBobby(resolved.at("brother_bobby"));resolved.fields.erase("brother_bobby");}
    double treasurePool=1,cricketStrength=1;
    if(version>=36) {
        treasurePool=resolved.at("treasure_collectible_pool").numeric();cricketStrength=resolved.at("cricket_head_strength").numeric();
        if(treasurePool<0||treasurePool>(version>=52?7:version>=42?6:version>=41?5:version>=38?4:version>=37?3:2)||std::floor(treasurePool)!=treasurePool||cricketStrength<0||cricketStrength>2)throw std::runtime_error("Invalid treasure pool or Cricket strength");
        resolved.fields.erase("treasure_collectible_pool");resolved.fields.erase("cricket_head_strength");
    }
    double shopCollectiblePool=1;
    if(version>=35) {
        shopCollectiblePool=resolved.at("shop_collectible_pool").numeric();
        if(shopCollectiblePool<0||shopCollectiblePool>(version>=53?3:2)||std::floor(shopCollectiblePool)!=shopCollectiblePool)throw std::runtime_error("Shop collectible pool must be a supported whole selection");
        resolved.fields.erase("shop_collectible_pool");
    }
    double shopSoulHeartPrice=5;
    if(version>=34) {
        shopSoulHeartPrice=resolved.at("shop_soul_heart_price").numeric();
        if(shopSoulHeartPrice<0||shopSoulHeartPrice>15||std::floor(shopSoulHeartPrice)!=shopSoulHeartPrice)throw std::runtime_error("Shop soul-heart price must be 0-15 whole coins");
        resolved.fields.erase("shop_soul_heart_price");
    }
    double shopBombPrice=5;
    if(version>=33) {
        shopBombPrice=resolved.at("shop_bomb_price").numeric();
        if(shopBombPrice<0||shopBombPrice>15||std::floor(shopBombPrice)!=shopBombPrice)throw std::runtime_error("Shop dynamite price must be 0-15 whole coins");
        resolved.fields.erase("shop_bomb_price");
    }
    bool sourceShopVariation=true,steamSaleDiscounts=true;double shopUpgradePrice=15;
    if(version>=32) {
        const auto &variation=resolved.at("source_shop_variation"),&discounts=resolved.at("steam_sale_discounts");
        if(variation.kind!=Json::Boolean||discounts.kind!=Json::Boolean)throw std::runtime_error("Shop stock modes must be boolean");
        sourceShopVariation=variation.flag;steamSaleDiscounts=discounts.flag;
        shopUpgradePrice=resolved.at("shop_upgrade_price").numeric();
        if(shopUpgradePrice<0||shopUpgradePrice>30||std::floor(shopUpgradePrice)!=shopUpgradePrice)throw std::runtime_error("Shop upgrade price must be 0-30 whole coins");
        resolved.fields.erase("source_shop_variation");resolved.fields.erase("steam_sale_discounts");resolved.fields.erase("shop_upgrade_price");
    }
    bool sourceShopKey=true;double shopKeyPrice=5;
    if(version>=31) {
        const auto &entry=resolved.at("source_shop_key");
        if(entry.kind!=Json::Boolean)throw std::runtime_error("Shop key mode must be boolean");
        sourceShopKey=entry.flag;shopKeyPrice=resolved.at("shop_key_price").numeric();
        if(shopKeyPrice<0||shopKeyPrice>15||std::floor(shopKeyPrice)!=shopKeyPrice)throw std::runtime_error("Shop key price must be 0-15 whole coins");
        resolved.fields.erase("source_shop_key");resolved.fields.erase("shop_key_price");
    }
    bool sourceShopHeart=true;double shopHeartPrice=3;
    if(version>=30) {
        const auto &entry=resolved.at("source_shop_heart");
        if(entry.kind!=Json::Boolean)throw std::runtime_error("Shop heart mode must be boolean");
        sourceShopHeart=entry.flag;shopHeartPrice=resolved.at("shop_heart_price").numeric();
        if(shopHeartPrice<0||shopHeartPrice>15||std::floor(shopHeartPrice)!=shopHeartPrice)throw std::runtime_error("Shop heart price must be 0-15 whole coins");
        resolved.fields.erase("source_shop_heart");resolved.fields.erase("shop_heart_price");
    }
    bool treasureUpgrade=true;double onionStrength=1;
    if(version>=29) {
        const auto &entry=resolved.at("source_treasure_upgrade");
        if(entry.kind!=Json::Boolean)throw std::runtime_error("Treasure upgrade mode must be boolean");
        treasureUpgrade=entry.flag;onionStrength=resolved.at("sad_onion_strength").numeric();
        if(onionStrength<0||onionStrength>2)throw std::runtime_error("Sad Onion strength outside supported range");
        resolved.fields.erase("source_treasure_upgrade");resolved.fields.erase("sad_onion_strength");
    }
    bool roomLocks=true;
    if(version>=28) {
        const auto &entry=resolved.at("source_room_locks");
        if(entry.kind!=Json::Boolean)throw std::runtime_error("Room lock rules must be boolean");
        roomLocks=entry.flag;resolved.fields.erase("source_room_locks");
    }
    double keyCost=1;
    if(version>=27) {
        keyCost=resolved.at("keyed_door_cost").numeric();
        if(keyCost<0||keyCost>5||std::floor(keyCost)!=keyCost)throw std::runtime_error("Invalid keyed door cost");
        resolved.fields.erase("keyed_door_cost");
    }
    InventoryBombTuning inventoryBombs;
    if(version>=25) {
        inventoryBombs=readBombTuning(resolved.at("inventory_bombs"),version>=26);resolved.fields.erase("inventory_bombs");
    }
    double heartLayouts=1;
    if(version>=13) {
        heartLayouts=resolved.at("room_heart_layouts").numeric();
        if(heartLayouts<0||heartLayouts>2||std::floor(heartLayouts)!=heartLayouts)throw std::runtime_error("Invalid room-heart layout mode");
        resolved.fields.erase("room_heart_layouts");
    }
    double heartAppearanceSpeed=1;
    if(version>=12) {
        heartAppearanceSpeed=resolved.at("red_heart_appearance_speed").numeric();
        if(heartAppearanceSpeed<MinHeartAppearanceSpeed||heartAppearanceSpeed>MaxHeartAppearanceSpeed)throw std::runtime_error("Heart appearance speed outside supported range");
        resolved.fields.erase("red_heart_appearance_speed");
    }
    bool bombRewards=true;
    if(version>=24) {
        const auto &entry=resolved.at("bomb_clear_rewards");
        if(entry.kind!=Json::Boolean)throw std::runtime_error("Bomb rewards must be boolean");
        bombRewards=entry.flag;resolved.fields.erase("bomb_clear_rewards");
    }
    bool keyRewards=true;
    if(version>=23) {
        const auto &entry=resolved.at("key_clear_rewards");
        if(entry.kind!=Json::Boolean)throw std::runtime_error("Key rewards must be boolean");
        keyRewards=entry.flag;resolved.fields.erase("key_clear_rewards");
    }
    bool chestRewards=true;
    if(version>=20) {
        const auto &entry=resolved.at("chest_clear_rewards");
        if(entry.kind!=Json::Boolean)throw std::runtime_error("Chest rewards must be boolean");
        chestRewards=entry.flag;resolved.fields.erase("chest_clear_rewards");
    }
    bool coinRewards=true;
    if(version>=19) {
        const auto &entry=resolved.at("coin_clear_rewards");
        if(entry.kind!=Json::Boolean)throw std::runtime_error("Coin rewards must be boolean");
        coinRewards=entry.flag;resolved.fields.erase("coin_clear_rewards");
    }
    bool heartRewards=true;double luck=ReferenceLuck;
    if(version>=11) {
        const auto &entry=resolved.at("red_heart_clear_rewards");
        if(entry.kind!=Json::Boolean)throw std::runtime_error("Red heart rewards must be boolean");
        heartRewards=entry.flag;luck=resolved.at("player_luck").numeric();
        if(luck<MinLuck||luck>MaxLuck)throw std::runtime_error("Luck outside supported range");
        resolved.fields.erase("red_heart_clear_rewards");resolved.fields.erase("player_luck");
    }
    bool sourceRoom=true;
    if(version>=10) {
        const auto &entry=resolved.at("source_combat_room");
        if(entry.kind!=Json::Boolean)throw std::runtime_error("Source combat room must be boolean");
        sourceRoom=entry.flag;resolved.fields.erase("source_combat_room");
    }
    if(legacy)resolved.keys({"player_speed"});
    else if(version==2)resolved.keys({"player_speed","room_size_scale","room_min_half_tiles","room_max_half_tiles"});
    else if(version==3)resolved.keys({"player_speed","room_size_scale","room_min_half_tiles","room_max_half_tiles","route_length_scale"});
    else if(version==4)resolved.keys({"player_speed","room_size_scale","room_min_half_tiles","room_max_half_tiles","route_length_scale","default_zoom_percent"});
    else if(version==5)resolved.keys({"player_speed","room_size_scale","room_min_half_tiles","room_max_half_tiles","route_length_scale","default_zoom_percent","tears_per_second","shot_speed","range_tiles"});
    else if(version==6)resolved.keys({"player_speed","room_size_scale","room_min_half_tiles","room_max_half_tiles","route_length_scale","default_zoom_percent","tears_per_second","shot_speed","range_tiles","gaper_movement_multiplier"});
    else if(version==7)resolved.keys({"player_speed","room_size_scale","room_min_half_tiles","room_max_half_tiles","route_length_scale","default_zoom_percent","tears_per_second","shot_speed","range_tiles","gaper_movement_multiplier","spider_movement_multiplier"});
    else if(version==8)resolved.keys({"player_speed","room_size_scale","room_min_half_tiles","room_max_half_tiles","route_length_scale","default_zoom_percent","tears_per_second","shot_speed","range_tiles","gaper_movement_multiplier","spider_movement_multiplier","pooter_movement_multiplier","pooter_shot_speed_multiplier","pooter_attack_interval_multiplier"});
    else resolved.keys({"player_speed","room_size_scale","room_min_half_tiles","room_max_half_tiles","route_length_scale","default_zoom_percent","tears_per_second","shot_speed","range_tiles","gaper_movement_multiplier","spider_movement_multiplier","pooter_movement_multiplier","pooter_shot_speed_multiplier","pooter_attack_interval_multiplier","player_damage","regular_health_multiplier"});
    const double damage=version<9?ReferenceDamage:resolved.at("player_damage").numeric();
    const double health=version<9?ReferenceRegularHealth:resolved.at("regular_health_multiplier").numeric();
    if(damage<.1||damage>MaxDamage||health<.05||health>MaxRegularHealth)throw std::runtime_error("Damage/HP outside supported ranges");
    const double pooterMove=version<8?1:resolved.at("pooter_movement_multiplier").numeric();
    const double pooterShot=version<8?1:resolved.at("pooter_shot_speed_multiplier").numeric();
    const double pooterInterval=version<8?1:resolved.at("pooter_attack_interval_multiplier").numeric();
    if(pooterMove<.1||pooterMove>2||pooterShot<.1||pooterShot>2||pooterInterval<.25||pooterInterval>2)
        throw std::runtime_error("Pooter tuning values outside supported ranges");
    const double spider=version<7?ReferenceSpiderMovement:resolved.at("spider_movement_multiplier").numeric();
    if(spider<.1||spider>MaxSpiderMovement)throw std::runtime_error("Spider movement must be between 10% and 200%");
    const double gaper=version<6?ReferenceGaperMovement:resolved.at("gaper_movement_multiplier").numeric();
    if(gaper<.1||gaper>MaxGaperMovement)throw std::runtime_error("Gaper movement must be between 10% and 200%");
    const double tears=version<5?ReferenceTears:resolved.at("tears_per_second").numeric();
    const double shotSpeed=version<5?ReferenceShotSpeed:resolved.at("shot_speed").numeric();
    const double range=version<5?ReferenceRange:resolved.at("range_tiles").numeric();
    if(tears<.1||tears>MaxTears||shotSpeed<.1||shotSpeed>MaxShotSpeed||range<MinRange||range>MaxRange)
        throw std::runtime_error("Shooting values outside the supported tuning ranges");
    // The nominal 30/11 rate is stored as a float. Its shortest JSON decimal
    // must classify as the same baseline, rather than a phantom override.
    const bool customTears=float(tears)!=ReferenceTears;
    const double zoom=version<4?ReferenceZoom:resolved.at("default_zoom_percent").numeric();
    if(zoom<MinZoom||zoom>MaxZoom)throw std::runtime_error("Default zoom must be between 25% and 500%");
    const double routeScale=version<3?1:resolved.at("route_length_scale").numeric();
    if(routeScale<.25||routeScale>2)throw std::runtime_error("Route length must be between 25% and 200%");
    const double minimum=legacy?0:resolved.at("room_min_half_tiles").numeric();
    const double maximum=legacy?0:resolved.at("room_max_half_tiles").numeric();
    if((minimum!=0||maximum!=0)&&(minimum<5||maximum<minimum||maximum>10||std::floor(minimum)!=minimum||std::floor(maximum)!=maximum))
        throw std::runtime_error("Invalid room-size range");
    const double roomScale=legacy?1:resolved.at("room_size_scale").numeric();
    if(roomScale<.75||roomScale>1.5)throw std::runtime_error("Room size must be between 75% and 150%");
    const double speed=resolved.at("player_speed").numeric();
    if(speed<.1||speed>2)throw std::runtime_error("Speed must be between 0.10 and 2.00");
    const auto &overrides=root.at("overrides");
    if(overrides.kind!=Json::Object||overrides.fields.size()!=size_t(!wholeRooms+sacrifice.custom()+!sacrificeRooms+coinBeggar.custom()+!superSecretRooms+!secretRooms+latchKey.custom()+squeezy.custom()+!poolHistory+hanger.custom()+!sourceWooden+goldenChests.custom()+grabBags.custom()+batteries.custom()+(shopLevel!=-1)+coinDonation.custom()+bloodExplosions.custom()+keeper.custom()+temperance.custom()+pills.custom()+(momsEye!=1)+(attackFly!=1)+(frowning!=1)+roundWorm.custom()+fullFly.custom()+props.custom()+(bossRewardItem!=25)+screw.custom()+(version>=45&&!seededBosses)+duke.custom()+monstro.custom()+book.custom()+halo.custom()+trinkets.custom()+yum.custom()+bobby.custom()+(treasurePool!=1)+(cricketStrength!=1)+(shopCollectiblePool!=1)+(shopSoulHeartPrice!=5)+(shopBombPrice!=5)+(!sourceShopVariation)+(!steamSaleDiscounts)+(shopUpgradePrice!=15)+(!sourceShopKey)+(shopKeyPrice!=5)+(!sourceShopHeart)+(shopHeartPrice!=3)+(!treasureUpgrade)+(onionStrength!=1)+(!roomLocks)+(keyCost!=1)+inventoryBombs.custom()+(speed!=1)+(!legacy&&roomScale!=1)+(minimum!=0?2:0)+(routeScale!=1)+(zoom!=ReferenceZoom)+customTears+(shotSpeed!=ReferenceShotSpeed)+(range!=ReferenceRange)+(gaper!=ReferenceGaperMovement)+(spider!=ReferenceSpiderMovement)+(pooterMove!=1)+(pooterShot!=1)+(pooterInterval!=1)+(damage!=ReferenceDamage)+(health!=1)+(!sourceRoom)+(!heartRewards)+(!coinRewards)+(!chestRewards)+(!keyRewards)+(!bombRewards)+(luck!=ReferenceLuck)+(heartAppearanceSpeed!=1)+(heartLayouts!=1)))
        throw std::runtime_error("Unexpected preset overrides");
    if(!sourceShopVariation&&(overrides.at("source_shop_variation").kind!=Json::Boolean||overrides.at("source_shop_variation").flag))throw std::runtime_error("Shop stock override disagrees");
    if(!steamSaleDiscounts&&(overrides.at("steam_sale_discounts").kind!=Json::Boolean||overrides.at("steam_sale_discounts").flag))throw std::runtime_error("Shop discount override disagrees");
    if(!superSecretRooms&&(overrides.at("source_super_secret_rooms").kind!=Json::Boolean||overrides.at("source_super_secret_rooms").flag))throw std::runtime_error("Super-secret override disagrees");
    if(!secretRooms&&(overrides.at("source_secret_rooms").kind!=Json::Boolean||overrides.at("source_secret_rooms").flag))throw std::runtime_error("Secret access override disagrees");
    if(!poolHistory&&(overrides.at("source_chest_pool_history").kind!=Json::Boolean||overrides.at("source_chest_pool_history").flag))throw std::runtime_error("Chest pool override disagrees");
    if(latchKey.custom()&&readLatchKey(overrides.at("latch_key"))!=latchKey)throw std::runtime_error("Latch Key override disagrees");
    if(squeezy.custom()&&readSqueezy(overrides.at("squeezy"))!=squeezy)throw std::runtime_error("Squeezy override disagrees");
    if(hanger.custom()&&readHanger(overrides.at("wire_coat_hanger"))!=hanger)throw std::runtime_error("Wire Coat Hanger override disagrees");
    if(!sourceWooden&&(overrides.at("source_wooden_chest_loot").kind!=Json::Boolean||overrides.at("source_wooden_chest_loot").flag))throw std::runtime_error("Wooden chest override disagrees");
    if(goldenChests.custom()&&readGoldenChest(overrides.at("golden_chests"))!=goldenChests)throw std::runtime_error("Golden chest override disagrees");
    if(grabBags.custom()&&readGrabBag(overrides.at("grab_bags"),int(version))!=grabBags)throw std::runtime_error("Grab bag override disagrees");
    if(batteries.custom()&&readBattery(overrides.at("batteries"))!=batteries)throw std::runtime_error("Battery override disagrees");
    if(shopLevel!=-1&&overrides.at("shop_level_override").numeric()!=shopLevel)throw std::runtime_error("Shop level override disagrees");
    if(sacrifice.custom()&&readSacrifice(overrides.at("sacrifice"))!=sacrifice)throw std::runtime_error("Sacrifice override disagrees");
    if(!wholeRooms&&(overrides.at("source_floor_contents").kind!=Json::Boolean||overrides.at("source_floor_contents").flag))throw std::runtime_error("Whole-room override disagrees");
    if(!sacrificeRooms&&(overrides.at("source_sacrifice_rooms").kind!=Json::Boolean||overrides.at("source_sacrifice_rooms").flag))throw std::runtime_error("Sacrifice room override disagrees");
    if(coinBeggar.custom()&&readCoinBeggar(overrides.at("coin_beggar"),int(version))!=coinBeggar)throw std::runtime_error("Coin beggar override disagrees");
    if(coinDonation.custom()&&readDonation(overrides.at("coin_donation"))!=coinDonation)throw std::runtime_error("Coin donation override disagrees");
    if(bloodExplosions.custom()&&readBloodExplosions(overrides.at("blood_machine_explosions"))!=bloodExplosions)throw std::runtime_error("Blood-machine explosion override disagrees");
    if(keeper.custom()&&readKeeper(overrides.at("keeper"))!=keeper)throw std::runtime_error("Keeper override disagrees");
    if(temperance.custom()&&readTemperance(overrides.at("temperance"))!=temperance)throw std::runtime_error("Temperance override disagrees");
    if(pills.custom()&&readPills(overrides.at("pills"))!=pills)throw std::runtime_error("Pill override disagrees");
    if(momsEye!=1&&overrides.at("moms_eye_chance_multiplier").numeric()!=momsEye)throw std::runtime_error("Mom's Eye override disagrees");
    if(treasurePool!=1&&overrides.at("treasure_collectible_pool").numeric()!=treasurePool)throw std::runtime_error("Treasure pool override disagrees");
    if(version>=45&&!seededBosses&&(overrides.at("seeded_bosses").kind!=Json::Boolean||overrides.at("seeded_bosses").flag))throw std::runtime_error("Boss-selection override disagrees");
    if(bossRewardItem!=25&&overrides.at("boss_reward_item").numeric()!=bossRewardItem)throw std::runtime_error("Boss reward override disagrees");
    if(attackFly!=1&&overrides.at("attack_fly_movement_multiplier").numeric()!=attackFly)throw std::runtime_error("Attack Fly movement override disagrees");
    if(frowning!=1&&overrides.at("frowning_movement_multiplier").numeric()!=frowning)throw std::runtime_error("Frowning movement override disagrees");
    if(roundWorm.custom()&&readRoundWorm(overrides.at("round_worm"))!=roundWorm)throw std::runtime_error("Round Worm override disagrees");
    if(fullFly.custom()&&readFullFly(overrides.at("full_fly"))!=fullFly)throw std::runtime_error("Full Fly override disagrees");
    if(props.custom()&&readProps(overrides.at("room_props"))!=props)throw std::runtime_error("Prop override disagrees");
    if(screw.custom()&&readScrew(overrides.at("screw"))!=screw)throw std::runtime_error("Screw override disagrees");
    if(duke.custom()&&readDuke(overrides.at("duke"))!=duke)throw std::runtime_error("Duke override disagrees");
    if(monstro.custom()&&readMonstro(overrides.at("monstro"))!=monstro)throw std::runtime_error("Boss override disagrees");
    if(book.custom()&&readBook(overrides.at("book_of_shadows"))!=book)throw std::runtime_error("Protection override disagrees");
    if(halo.custom()&&readHalo(overrides.at("halo_of_flies"))!=halo)throw std::runtime_error("Orbital override disagrees");
    if(trinkets.custom()&&readTrinkets(overrides.at("trinkets"),int(version))!=trinkets)throw std::runtime_error("Trinket override disagrees");
    if(yum.custom()&&readYum(overrides.at("yum_heart"))!=yum)throw std::runtime_error("Active override disagrees");
    if(bobby.custom()&&readBobby(overrides.at("brother_bobby"))!=bobby)throw std::runtime_error("Familiar override disagrees");
    if(cricketStrength!=1&&overrides.at("cricket_head_strength").numeric()!=cricketStrength)throw std::runtime_error("Cricket strength override disagrees");
    if(shopCollectiblePool!=1&&overrides.at("shop_collectible_pool").numeric()!=shopCollectiblePool)throw std::runtime_error("Shop pool override disagrees");
    if(shopSoulHeartPrice!=5&&overrides.at("shop_soul_heart_price").numeric()!=shopSoulHeartPrice)throw std::runtime_error("Shop soul-heart price override disagrees");
    if(shopBombPrice!=5&&overrides.at("shop_bomb_price").numeric()!=shopBombPrice)throw std::runtime_error("Shop dynamite price override disagrees");
    if(shopUpgradePrice!=15&&overrides.at("shop_upgrade_price").numeric()!=shopUpgradePrice)throw std::runtime_error("Shop upgrade price override disagrees");
    if(!sourceShopKey) {
        const auto &entry=overrides.at("source_shop_key");
        if(entry.kind!=Json::Boolean||entry.flag)throw std::runtime_error("Shop key override disagrees");
    }
    if(shopKeyPrice!=5&&overrides.at("shop_key_price").numeric()!=shopKeyPrice)throw std::runtime_error("Shop key price override disagrees");
    if(!sourceShopHeart) {
        const auto &entry=overrides.at("source_shop_heart");
        if(entry.kind!=Json::Boolean||entry.flag)throw std::runtime_error("Shop heart override disagrees");
    }
    if(shopHeartPrice!=3&&overrides.at("shop_heart_price").numeric()!=shopHeartPrice)throw std::runtime_error("Shop price override disagrees");
    if(!treasureUpgrade) {
        const auto &entry=overrides.at("source_treasure_upgrade");
        if(entry.kind!=Json::Boolean||entry.flag)throw std::runtime_error("Treasure upgrade override disagrees");
    }
    if(onionStrength!=1&&overrides.at("sad_onion_strength").numeric()!=onionStrength)throw std::runtime_error("Sad Onion override disagrees");
    if(!roomLocks) {
        const auto &entry=overrides.at("source_room_locks");
        if(entry.kind!=Json::Boolean||entry.flag)throw std::runtime_error("Room lock override disagrees");
    }
    if(keyCost!=1&&overrides.at("keyed_door_cost").numeric()!=keyCost)throw std::runtime_error("Key cost override disagrees");
    if(inventoryBombs.custom()&&bombJson(readBombTuning(overrides.at("inventory_bombs"),version>=26))!=bombJson(inventoryBombs))
        throw std::runtime_error("Dynamite override disagrees");
    if(!bombRewards) {
        const auto &entry=overrides.at("bomb_clear_rewards");
        if(entry.kind!=Json::Boolean||entry.flag)throw std::runtime_error("Bomb reward override disagrees");
    }
    if(!keyRewards) {
        const auto &entry=overrides.at("key_clear_rewards");
        if(entry.kind!=Json::Boolean||entry.flag)throw std::runtime_error("Key reward override disagrees");
    }
    if(!chestRewards) {
        const auto &entry=overrides.at("chest_clear_rewards");
        if(entry.kind!=Json::Boolean||entry.flag)throw std::runtime_error("Chest reward override disagrees");
    }
    if(!coinRewards) {
        const auto &entry=overrides.at("coin_clear_rewards");
        if(entry.kind!=Json::Boolean||entry.flag)throw std::runtime_error("Coin reward override disagrees");
    }
    if(!heartRewards) {
        const auto &entry=overrides.at("red_heart_clear_rewards");
        if(entry.kind!=Json::Boolean||entry.flag)throw std::runtime_error("Red heart reward override disagrees");
    }
    if(heartLayouts!=1&&overrides.at("room_heart_layouts").numeric()!=heartLayouts)throw std::runtime_error("Room-heart layout override disagrees");
    if(heartAppearanceSpeed!=1&&overrides.at("red_heart_appearance_speed").numeric()!=heartAppearanceSpeed)throw std::runtime_error("Heart appearance speed override disagrees");
    if(luck!=ReferenceLuck&&overrides.at("player_luck").numeric()!=luck)throw std::runtime_error("Luck override disagrees");
    if(!sourceRoom) {
        const auto &entry=overrides.at("source_combat_room");
        if(entry.kind!=Json::Boolean||entry.flag)throw std::runtime_error("Source room override disagrees");
    }
    if(speed!=1&&overrides.at("player_speed").numeric()!=speed)throw std::runtime_error("Resolved Speed and override disagree");
    if(!legacy&&roomScale!=1&&overrides.at("room_size_scale").numeric()!=roomScale)throw std::runtime_error("Resolved room size and override disagree");
    if(minimum!=0&&(overrides.at("room_min_half_tiles").numeric()!=minimum||overrides.at("room_max_half_tiles").numeric()!=maximum))
        throw std::runtime_error("Resolved room range and overrides disagree");
    if(routeScale!=1&&overrides.at("route_length_scale").numeric()!=routeScale)
        throw std::runtime_error("Resolved route length and override disagree");
    if(zoom!=ReferenceZoom&&overrides.at("default_zoom_percent").numeric()!=zoom)
        throw std::runtime_error("Resolved default zoom and override disagree");
    if(customTears&&overrides.at("tears_per_second").numeric()!=tears)
        throw std::runtime_error("Resolved Tears and override disagree");
    if(shotSpeed!=ReferenceShotSpeed&&overrides.at("shot_speed").numeric()!=shotSpeed)
        throw std::runtime_error("Resolved Shot Speed and override disagree");
    if(range!=ReferenceRange&&overrides.at("range_tiles").numeric()!=range)
        throw std::runtime_error("Resolved Range and override disagree");
    if(gaper!=ReferenceGaperMovement&&overrides.at("gaper_movement_multiplier").numeric()!=gaper)
        throw std::runtime_error("Resolved Gaper movement and override disagree");
    if(spider!=ReferenceSpiderMovement&&overrides.at("spider_movement_multiplier").numeric()!=spider)
        throw std::runtime_error("Resolved Spider movement and override disagree");
    if(pooterMove!=1&&overrides.at("pooter_movement_multiplier").numeric()!=pooterMove)throw std::runtime_error("Pooter movement override disagrees");
    if(pooterShot!=1&&overrides.at("pooter_shot_speed_multiplier").numeric()!=pooterShot)throw std::runtime_error("Pooter shot speed override disagrees");
    if(pooterInterval!=1&&overrides.at("pooter_attack_interval_multiplier").numeric()!=pooterInterval)throw std::runtime_error("Pooter attack delay override disagrees");
    if(damage!=ReferenceDamage&&overrides.at("player_damage").numeric()!=damage)throw std::runtime_error("Damage override disagrees");
    if(health!=1&&overrides.at("regular_health_multiplier").numeric()!=health)throw std::runtime_error("HP override disagrees");
    auto exceptions=root.at("exceptions");
    if(version>=16) {
        for(const char *name:{"canyon_room_geometry","canyon_connections"}) {
            const auto &entry=exceptions.at(name);
            if(entry.kind!=Json::Boolean||!entry.flag)throw std::runtime_error("Retained room exception cannot change: "+std::string(name));
            exceptions.fields.erase(name);
        }
    }
    exceptions.keys({"isometric","eight_direction_controls","universal_dodge","immediate_stopping"});
    for(const auto &[name,entry]:exceptions.fields)
        if(entry.kind!=Json::Boolean||!entry.flag)throw std::runtime_error("Retained control exception cannot change: "+name);
    BalancePreset preset{float(speed),fingerprint,float(roomScale),int(minimum),int(maximum),float(routeScale),float(zoom),float(tears),float(shotSpeed),float(range),float(gaper),float(spider),float(pooterMove),float(pooterShot),float(pooterInterval),float(damage),float(health),sourceRoom,heartRewards,float(luck),float(heartAppearanceSpeed),int(heartLayouts),coinRewards,chestRewards,keyRewards,bombRewards,inventoryBombs,int(keyCost),roomLocks,treasureUpgrade,float(onionStrength),sourceShopHeart,int(shopHeartPrice),sourceShopKey,int(shopKeyPrice),sourceShopVariation,steamSaleDiscounts,int(shopUpgradePrice),int(shopBombPrice),int(shopSoulHeartPrice),int(shopCollectiblePool),int(treasurePool),float(cricketStrength),bobby,yum,trinkets,halo,book,monstro,duke,seededBosses,bossRewardItem,screw,props,fullFly,roundWorm,float(frowning),float(attackFly),float(momsEye),pills,temperance,keeper,bloodExplosions,coinDonation,shopLevel,batteries,grabBags};preset.sourceFloorContents=wholeRooms;preset.sourceSacrificeRooms=sacrificeRooms;preset.sacrifice=sacrifice;preset.coinBeggar=coinBeggar;preset.sourceSuperSecretRooms=superSecretRooms;preset.sourceSecretRooms=secretRooms;preset.latchKey=latchKey;preset.squeezy=squeezy;preset.sourceChestPoolHistory=poolHistory;preset.wireCoatHanger=hanger;preset.goldenChests=goldenChests;preset.sourceWoodenChestLoot=sourceWooden;preset.validate();return preset;
}
} // namespace dw
