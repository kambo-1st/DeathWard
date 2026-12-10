#include "TrailerPlayer.hpp"
#include <algorithm>
#include <cmath>
#include <vector>
#define PL_MPEG_IMPLEMENTATION
#include "../third_party/pl_mpeg.h"

namespace dw {
struct TrailerPlayer::Impl {
    plm_t *decoder=nullptr;
    Texture2D texture{};
    Music music{};
    std::vector<unsigned char> rgb;
    double lastAudioTime=0;
    uint64_t decodedFrames=0;
    unsigned repeats=0;
    bool failed=false;
    void upload(plm_frame_t *frame) {
        plm_frame_to_rgb(frame,rgb.data(),int(frame->width)*3);
        UpdateTexture(texture,rgb.data());
        ++decodedFrames;
    }
};
TrailerPlayer::TrailerPlayer():impl_(std::make_unique<Impl>()) {}
TrailerPlayer::~TrailerPlayer() { stop(); }
bool TrailerPlayer::playing() const { return impl_->decoder!=nullptr; }
bool TrailerPlayer::hasAudio() const { return impl_->music.ctxData!=nullptr; }
uint64_t TrailerPlayer::frames() const { return impl_->decodedFrames; }
unsigned TrailerPlayer::loops() const { return impl_->repeats; }
double TrailerPlayer::time() const { return playing()?plm_get_time(impl_->decoder):0; }
bool TrailerPlayer::start(const std::filesystem::path &directory) {
    if(playing())return true;
    if(impl_->failed)return false;
    auto &p=*impl_;
    p.decoder=plm_create_with_filename((directory/"trailer.mpg").string().c_str());
    if(p.decoder)plm_set_audio_enabled(p.decoder,0);
    auto *frame=p.decoder?plm_decode_video(p.decoder):nullptr;
    if(!frame||frame->width==0||frame->height==0||frame->width>1920||frame->height>1080) {
        stop();p.failed=true;
        TraceLog(LOG_WARNING,"GDS: Trailer unavailable; retaining the start screen");
        return false;
    }
    p.rgb.resize(size_t(frame->width)*frame->height*3);
    plm_frame_to_rgb(frame,p.rgb.data(),int(frame->width)*3);
    Image image{p.rgb.data(),int(frame->width),int(frame->height),1,PIXELFORMAT_UNCOMPRESSED_R8G8B8};
    p.texture=LoadTextureFromImage(image);
    if(!p.texture.id) {stop();p.failed=true;return false;}
    SetTextureFilter(p.texture,TEXTURE_FILTER_BILINEAR);
    p.decodedFrames=1;p.repeats=0;p.lastAudioTime=0;
    plm_set_loop(p.decoder,0);
    plm_set_video_decode_callback(p.decoder,[](plm_t *,plm_frame_t *next,void *user) {
        static_cast<Impl *>(user)->upload(next);
    },&p);
    if(IsAudioDeviceReady()) {
        p.music=LoadMusicStream((directory/"trailer.ogg").string().c_str());
        if(hasAudio()) {
            p.music.looping=true;
            SetMusicVolume(p.music,0); // Apply the user's volume before the first sound.
            PlayMusicStream(p.music);
        }
    }
    TraceLog(LOG_INFO,"GDS: Attract trailer started");
    return true;
}
void TrailerPlayer::update(double dt,float volume) {
    if(!playing())return;
    auto &p=*impl_;
    if(hasAudio()) {
        SetMusicVolume(p.music,std::clamp(volume,0.f,1.f));
        UpdateMusicStream(p.music);
        const double target=GetMusicTimePlayed(p.music);
        // The streamed soundtrack is the clock, so stalls cannot accumulate A/V drift.
        if(target+.1<p.lastAudioTime) {plm_rewind(p.decoder);++p.repeats;}
        p.lastAudioTime=target;
        plm_decode(p.decoder,std::max(0.0,target-plm_get_time(p.decoder)));
    } else {
        if(plm_has_ended(p.decoder)) {plm_rewind(p.decoder);++p.repeats;}
        plm_decode(p.decoder,std::clamp(dt,0.0,.25));
    }
}
Rectangle TrailerPlayer::fit(Rectangle bounds,int width,int height) {
    if(width<=0||height<=0)return {};
    const float scale=std::min(bounds.width/width,bounds.height/height);
    return {bounds.x+(bounds.width-width*scale)*.5f,bounds.y+(bounds.height-height*scale)*.5f,width*scale,height*scale};
}
void TrailerPlayer::draw(Rectangle bounds) const {
    if(!playing())return;
    const auto &t=impl_->texture;
    DrawTexturePro(t,{0,0,float(t.width),float(t.height)},fit(bounds,t.width,t.height),{0,0},0,WHITE);
}
void TrailerPlayer::stop() {
    auto &p=*impl_;
    if(hasAudio()) {StopMusicStream(p.music);UnloadMusicStream(p.music);p.music={};}
    if(p.texture.id) {UnloadTexture(p.texture);p.texture={};}
    if(p.decoder) {plm_destroy(p.decoder);p.decoder=nullptr;}
    std::vector<unsigned char>().swap(p.rgb);
}
}
