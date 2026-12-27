#include "movie.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <sstream>
#define PL_MPEG_IMPLEMENTATION
#include "../third_party/pl_mpeg/pl_mpeg.h"
namespace towerdefense::startup {
namespace {
constexpr size_t partBytes=8u*1024u*1024u;
struct Delete {void operator()(plm_t* p) const {if(p)plm_destroy(p);}};
}
struct Movie::Impl {
    // Source bytes must outlive the decoder, which borrows the memory.
    std::vector<uint8_t> source;
    std::unique_ptr<plm_t,Delete> decoder;
    std::vector<uint8_t> rgba;
    int w=0,h=0; double fps=0.; size_t frames=0; bool ended=false;
};
Movie::Movie():data_(std::make_unique<Impl>()){} Movie::~Movie()=default;
bool Movie::open(const std::filesystem::path& dir,std::string& error) {
    data_=std::make_unique<Impl>(); auto& d=*data_;
    std::ifstream index(dir/"trailer.parts");int count=0;
    if(!(index>>count)||count<1||count>16){error="Fehlender oder ungueltiger Trailer-Index";return false;}
    for(int i=1;i<=count;++i){
        std::ostringstream name;name<<"trailer.mpg."<<std::setfill('0')<<std::setw(3)<<i;
        std::ifstream in(dir/name.str(),std::ios::binary|std::ios::ate);
        auto n=in?in.tellg():std::streampos(-1);
        if(n<=0||uint64_t(n)>partBytes||(i<count&&size_t(n)!=partBytes)){error="Fehlender/ungueltiger Teil: "+name.str();return false;}
        auto offset=d.source.size();d.source.resize(offset+size_t(n));in.seekg(0);
        if(!in.read(reinterpret_cast<char*>(d.source.data()+offset),std::streamsize(n))){error="Lesefehler";return false;}
    }
    if(d.source.size()<4||d.source[0]!=0||d.source[1]!=0||d.source[2]!=1||d.source[3]!=0xba){error="Kein MPEG-Programmstream";return false;}
    d.decoder.reset(plm_create_with_memory(d.source.data(),d.source.size(),0));
    if(!d.decoder){error="Decoder fehlt";return false;}
    plm_set_audio_enabled(d.decoder.get(),0);
    if(!plm_has_headers(d.decoder.get())){error="MPEG-Kopf fehlt";return false;}
    d.w=plm_get_width(d.decoder.get());d.h=plm_get_height(d.decoder.get());d.fps=plm_get_framerate(d.decoder.get());
    if(d.w<2||d.h<2||d.w>1920||d.h>1080||d.w%2||d.h%2||!std::isfinite(d.fps)||d.fps<1||d.fps>60){error="Nicht unterstuetztes Format";return false;}
    d.rgba.assign(size_t(d.w)*d.h*4,255);
    if(!advanceTo(0)){error="Erstes Bild nicht dekodierbar";return false;}
    error.clear();return true;
}
bool Movie::advanceTo(double seconds) {
    auto& d=*data_;
    if(!d.decoder||d.ended||!std::isfinite(seconds)||seconds<0)return false;
    size_t target=std::min(size_t(std::min(seconds,180.)*d.fps)+1,d.frames+48);
    bool changed=false;
    while(d.frames<target){
        auto* frame=plm_decode_video(d.decoder.get());
        if(!frame||frame->width!=unsigned(d.w)||frame->height!=unsigned(d.h)){d.ended=true;break;}
        ++d.frames;
        if(d.frames==target){plm_frame_to_rgba(frame,d.rgba.data(),d.w*4);changed=true;}
    }
    return changed;
}
int Movie::width()const{return data_->w;} int Movie::height()const{return data_->h;}
double Movie::fps()const{return data_->fps;} size_t Movie::frames()const{return data_->frames;}
bool Movie::ended()const{return data_->ended;} const std::vector<uint8_t>& Movie::pixels()const{return data_->rgba;}
}
