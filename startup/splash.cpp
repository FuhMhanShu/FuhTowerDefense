#include "splash.hpp"
#include "sequence.hpp"
#include "movie.hpp"
#include "../comicfont.hpp"

#include <fuhgl/window.hpp>
#include <fuhgl/gl/state.hpp>
#include <fuhgl/gl/framebuffer.hpp>
#include <fuhglgraphics/ui/batch2d.hpp>
#include <fuhgame/audio/device.hpp>
#include <fuhgame/audio/ogg_decoder.hpp>
#include <atomic>
#include <chrono>
#include <fstream>
#include <iostream>
#include <thread>

#ifndef TD_STARTUP_BULLET
#define TD_STARTUP_BULLET 1
#endif
#ifndef TD_STARTUP_MINIAUDIO
#define TD_STARTUP_MINIAUDIO 1
#endif
#ifndef TD_STARTUP_VORBIS
#define TD_STARTUP_VORBIS 1
#endif

namespace towerdefense::startup {
namespace {
using namespace fuhgl;
using Color=math::Vec4;
constexpr Color gold{1,.75f,.15f,1}, white{.95f,.95f,1,1}, muted{.63f,.68f,.8f,1},
    navy{.07f,.09f,.18f,1}, dark{.025f,.034f,.07f,1}, skin{1,.78f,.53f,1};
Color alpha(Color c,float a){c.w*=a;return c;}

// All assets are uploaded with the same top-left UV convention as Batch2D.
bool upload(Texture& tex,int w,int h,const void* pixels) {
    if(!tex && !tex.create(Texture::Target::Tex2D)) return false;
    tex.bind();
    tex.setImage2D(0,gl::GL_RGBA8,w,h,gl::GL_RGBA,gl::GL_UNSIGNED_BYTE,pixels);
    tex.setParameteri(gl::GL_TEXTURE_MIN_FILTER,gl::GL_LINEAR);
    tex.setParameteri(gl::GL_TEXTURE_MAG_FILTER,gl::GL_LINEAR);
    tex.setParameteri(gl::GL_TEXTURE_WRAP_S,gl::GL_CLAMP_TO_EDGE);
    tex.setParameteri(gl::GL_TEXTURE_WRAP_T,gl::GL_CLAMP_TO_EDGE);
    return true;
}

// The same logical canvas is used on all aspect ratios and HiDPI screens.
class Canvas {
public:
    bool create(const std::filesystem::path& dir) {
        font=comicfont::font();
        std::vector<unsigned char> rgba(font.coverage.size()*4,255);
        for(size_t i=0;i<font.coverage.size();++i)rgba[i*4+3]=font.coverage[i];
        if(!batch.create()||!upload(fontTexture,font.width,font.height,rgba.data()))return false;
        auto image=fuhgame::hud::loadHudPicture((dir/"FuhGameEngine.png").string(),"engine");
        if(image)upload(logo,image->size,image->height?image->height:image->size,image->rgba.data());
        return true;
    }
    void begin(int w,int h) {
        box=fit(float(w),float(h),1280,720);scale=box.w/1280;
        gl::viewport(0,0,w,h);gl::clearColor(0,0,0,1);gl::clear(gl::ClearBit::Color);
        batch.begin(w,h);
    }
    void end(){batch.end();}
    void rect(float x,float y,float w,float h,Color c,float radius=0,const Texture* tex=nullptr) {
        batch.fillRect({box.x+x*scale,box.y+y*scale,w*scale,h*scale},c,tex,{0,0,1,1},radius*scale);
    }
    void circle(float x,float y,float r,Color c){batch.fillCircle(box.x+x*scale,box.y+y*scale,r*scale,c);}
    void ring(float x,float y,float r,Color c,float thick){batch.strokeCircle(box.x+x*scale,box.y+y*scale,r*scale,c,thick*scale);}
    void line(float x,float y,float xx,float yy,Color c,float thick) {
        batch.line(box.x+x*scale,box.y+y*scale,box.x+xx*scale,box.y+yy*scale,c,thick*scale);
    }
    void text(const std::string& str,float x,float y,float size,Color c,bool centered=false) {
        if(centered)x-=font.textWidth(str,size)*.5f;
        const float k=size/font.em;
        for(auto* glyph:font.layout(str)){
            if(!glyph)continue;
            if(glyph->w>0 && glyph->h>0)
                batch.fillRect({box.x+(x+glyph->left*k)*scale,box.y+(y+glyph->top*k)*scale,glyph->w*k*scale,glyph->h*k*scale},
                    c,&fontTexture,{glyph->x/font.width,glyph->y/font.height,glyph->w/font.width,glyph->h/font.height});
            x+=glyph->advance*k;
        }
    }
    void background(){
        rect(0,0,1280,720,dark);
        for(int i=14;i>0;--i)circle(640,320,i*28,{.08f,.11f,.22f,.065f});
        line(70,662,1210,662,alpha(gold,.28f),1);
    }
    Texture logo, video;
private:
    fuhglgraphics::ui::Batch2D batch;
    fuhgame::hud::HudFont font;
    Texture fontTexture;
    Box box{}; float scale=1;
};

// Graphic construction, no animation asset or separate animation library required.
void sword(Canvas& c,const Sword& s,float opacity) {
    const float dx=std::cos(s.angle),dy=std::sin(s.angle);
    const auto at=[&](float t){return std::pair<float,float>{s.x+t*dx,s.y+t*dy};};
    auto [hx,hy]=at(-67); auto [bx,by]=at(13); auto [tx,ty]=at(s.length);
    c.line(hx,hy,s.x,s.y,alpha(gold,opacity),20);
    c.line(hx,hy,s.x,s.y,alpha(dark,opacity),12);
    for(int i=18;i<=58;i+=12){auto [x,y]=at(-float(i));c.line(x-dy*7,y+dx*7,x+dy*7,y-dx*7,alpha(gold,opacity),3);}
    c.line(bx,by,tx,ty,alpha(white,opacity),11);
    c.line(bx,by,tx-dx*8,ty-dy*8,alpha(gold,opacity),2);
    c.circle(s.x,s.y,13,alpha(gold,opacity));c.circle(s.x,s.y,9,alpha(dark,opacity));
}
void engine(Canvas& c,double t) {
    c.background();const Pose p=pose(t);const float y=p.bodyY,a=p.ninjaAlpha;
    if(a>.001f){
        // Ghost trails are sampled from the same sword poses, giving continuous arcs.
        for(int i=8;i>=1;--i){auto trail=pose(std::max(0.,t-i*.027));
            for(auto s:{trail.left,trail.right})
                c.line(s.x,s.y,s.x+std::cos(s.angle)*s.length,s.y+std::sin(s.angle)*s.length,alpha(gold,a*(9-i)*.025f),4);
        }
        c.rect(562,y+100,156,22,alpha(dark,a*.8f),11);
        c.rect(581,y+40,48,58,alpha(navy,a),18);c.rect(651,y+40,48,58,alpha(navy,a),18);
        c.rect(564,y-21,152,95,alpha(navy,a),33);
        c.rect(567,y+20,146,17,alpha(gold,a),6);
        c.line(588,y+7,p.left.x,p.left.y,alpha(navy,a),33);
        c.line(692,y+7,p.right.x,p.right.y,alpha(navy,a),33);
        c.circle(640,y-91,97,alpha(dark,a));c.circle(640,y-94,90,alpha(navy,a));
        c.rect(560,y-113,160,63,alpha(skin,a),29);
        c.circle(603,y-84,13,alpha(dark,a));c.circle(677,y-84,13,alpha(dark,a));
        c.circle(607,y-89,4,alpha(white,a));c.circle(681,y-89,4,alpha(white,a));
        c.rect(559,y-36,162,20,alpha(gold,a),7);
        c.line(703,y-27,755,y-44+12*std::sin(t*8),alpha(gold,a),17);
        c.line(701,y-23,736,y+5+9*std::sin(t*8),alpha(gold,a),11);
        c.circle(p.left.x,p.left.y,18,alpha(navy,a));c.circle(p.right.x,p.right.y,18,alpha(navy,a));
    }
    if(p.swordAlpha>.001f){sword(c,p.left,p.swordAlpha);sword(c,p.right,p.swordAlpha);}
    if(c.logo && p.logoAlpha>0)c.rect(logoLeft,logoTop,logoSize,logoSize,alpha(white,p.logoAlpha),0,&c.logo);
    const float b=p.textAlpha;
    c.text("Powered by",640,509,22,alpha(muted,b),true);
    c.text("FuhGameEngine",640,539,50,alpha(gold,b),true);
    c.text("by FuhMhanShu",640,598,26,alpha(white,b),true);
    c.text("PolyForm Noncommercial 1.0.0  |  Alle Rechte vorbehalten",640,633,19,alpha(muted,b),true);
}
void libraries(Canvas& c) {
    c.background();
    c.text("Powered by",640,40,22,muted,true);
    c.text("Technologie & Lizenzen",640,75,47,gold,true);
    c.text("Verwendete Bibliotheken und Schrift",640,137,23,white,true);
    struct Credit {const char* name;const char* license;};
    const Credit entries[]={
        {"FuhGameEngine","FuhMhanShu · PolyForm Noncommercial 1.0.0"},
        {"FuhGlGraphics","FuhMhanShu · PolyForm Noncommercial 1.0.0"},
        {"FuhGLCore","FuhMhanShu · PolyForm Noncommercial 1.0.0"},
#if TD_STARTUP_BULLET
        {"Bullet Physics","zlib · weitere MIT- und BSD-Hinweise"},
#endif
#if TD_STARTUP_MINIAUDIO
        {"miniaudio","David Reid · MIT-0 / Public Domain"},
#endif
#if TD_STARTUP_VORBIS
        {"stb_vorbis","Sean Barrett · MIT / Public Domain"},
#endif
        {"PL_MPEG","Dominic Szablewski · MIT"},
        {"Comic Relief","Comic Relief Project Authors · SIL OFL 1.1"}
    };
    int index=0;
    for(const auto& item:entries){
        float x=82+570*(index%2),y=188+94*(index/2);++index;
        c.rect(x,y,546,82,{.085f,.11f,.19f,1},11);
        c.rect(x,y+12,3,58,gold,1);
        c.text(item.name,x+19,y+6,30,white);
        c.text(item.license,x+19,y+44,17,muted);
    }
    c.text("Geodaten: © OpenStreetMap contributors (ODbL) · GeoSN (dl-de/by-2-0, Daten verändert)",640,578,19,white,true);
    c.text("Terrain Tiles: Mapzen/Tilezen · EU-DEM, USGS, NOAA · font8x8: Public Domain",640,606,19,muted,true);
    c.text("Vollständige Urheber- und Lizenztexte: CREDITS.md und licenses/",640,635,18,gold,true);
}
void skipHint(Canvas& c){c.text("Leertaste / Enter / Esc: Weiter",640,678,19,muted,true);}

// The audio callback is lock-free and never allocates. The consumed sample
// clock keeps the video close to the soundtrack; unavailable audio is harmless.
class Soundtrack {
public:
    ~Soundtrack(){if(device)device->stop();}
    bool start(const std::filesystem::path& path,float gain){
        volume=std::clamp(gain,0.f,1.f);
        if(!fuhgame::audio::decodeOggFile(path.string(),48000,sound)||sound.channels==0)return false;
        device=fuhgame::audio::createMiniaudioDevice();
        if(!device)return false;
        device->setMixCallback(mixAudio,this);
        return device->start(48000,2,fuhgame::audio::SampleFormat::Float32,0);
    }
    double position()const{return double(consumed.load(std::memory_order_relaxed))/48000.;}
private:
    static void mixAudio(float* out,size_t count,unsigned channels,void* context){
        auto& self=*static_cast<Soundtrack*>(context);
        const size_t start=self.consumed.load(std::memory_order_relaxed),total=self.sound.samples.size()/self.sound.channels;
        for(size_t i=0;i<count;++i)for(unsigned ch=0;ch<channels;++ch)
            out[i*channels+ch]=(start+i<total?self.sound.samples[(start+i)*self.sound.channels+std::min(ch,self.sound.channels-1)]:0.f)*self.volume;
        self.consumed.store(start+count,std::memory_order_relaxed);
    }
    fuhgame::audio::Sound sound;std::atomic<size_t> consumed{0};float volume=1;
    std::unique_ptr<fuhgame::audio::Device> device;
};
void film(Canvas& c,const Movie& movie){
    auto r=fit(1280,720,float(movie.width()),float(movie.height()));
    c.rect(r.x,r.y,r.w,r.h,white,0,&c.video);
}
}
Result show(const std::filesystem::path& root,float musicVolume){
    const auto dir=root/"assets/startup";
    Window window;
    if(!window.create("Call of the Vogt",1280,720))return Result::Continue;
    Canvas c;if(!c.create(dir))return Result::Continue;
    Sequence sequence;Movie movie;std::unique_ptr<Soundtrack> soundtrack;
    bool skip=false,started=false,audioActive=false;
    using Clock=std::chrono::steady_clock;
    auto last=Clock::now(),filmStart=last;
    window.setKeyCallback([&](Key key,Action action){if(action==Action::Press&&(key==Key::Escape||key==Key::Space||key==Key::Enter))skip=true;});
    while(!sequence.finished()&&!window.shouldClose()){
        window.pollEvents();if(window.shouldClose())break;
        auto now=Clock::now();double dt=std::chrono::duration<double>(now-last).count();last=now;
        if(skip){sequence.next();skip=false;}
        else if(sequence.stage()!=Stage::Trailer)sequence.advance(dt);
        if(sequence.finished())break;
        if(sequence.stage()==Stage::Trailer&&!started){
            started=true;std::string error;
            if(!movie.open(dir,error)||!upload(c.video,movie.width(),movie.height(),movie.pixels().data())){
                std::cerr<<"Trailer nicht verfuegbar: "<<error<<'\n';sequence.next();continue;
            }
            soundtrack=std::make_unique<Soundtrack>();audioActive=soundtrack->start(dir/"trailer.ogg",musicVolume);
            if(!audioActive)std::cerr<<"Trailer-Audio nicht verfuegbar, Wiedergabe ohne Ton\n";
            filmStart=Clock::now();last=filmStart;now=filmStart;
        }
        if(sequence.stage()==Stage::Trailer){
            double wall=std::chrono::duration<double>(now-filmStart).count();
            double elapsed=audioActive?std::clamp(soundtrack->position(),std::max(0.,wall-.5),wall+.1):wall;
            if(elapsed>=trailerSeconds){sequence.next();continue;}
            if(movie.advanceTo(elapsed)){c.video.bind();c.video.setSubImage2D(0,0,0,movie.width(),movie.height(),gl::GL_RGBA,gl::GL_UNSIGNED_BYTE,movie.pixels().data());}
        }
        int w=window.framebufferWidth(),h=window.framebufferHeight();
        if(w>0&&h>0){
            c.begin(w,h);
            if(sequence.stage()==Stage::Engine){engine(c,sequence.elapsed());skipHint(c);}
            else if(sequence.stage()==Stage::Libraries){libraries(c);skipHint(c);}
            else film(c,movie);
            c.end();window.swapBuffers();
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(8));
    }
    return window.shouldClose()?Result::Quit:Result::Continue;
}

// Reproducible, lossless frame snapshots for visual regression tests.
bool preview(const std::filesystem::path& root,const std::filesystem::path& output){
    Window window;if(!window.create("Splash preview",1280,720))return false;
    Canvas c;if(!c.create(root/"assets/startup"))return false;
    // Surfaceless EGL has no default framebuffer. Use an explicit color target
    // so the screenshots also work on machines without a display.
    Texture target; Framebuffer framebuffer;
    if(!upload(target,1280,720,nullptr)||!framebuffer.create())return false;
    framebuffer.bind();
    framebuffer.attachTexture2D(Framebuffer::Attachment::Color0,target);
    if(!framebuffer.isComplete())return false;
    std::filesystem::create_directories(output);
    auto save=[&](const char* name){
        int w=1280,h=720;
        std::vector<unsigned char> rgba(size_t(w)*h*4);
        gl::readPixels(0,0,w,h,gl::GL_RGBA,gl::GL_UNSIGNED_BYTE,rgba.data());
        std::ofstream file(output/name,std::ios::binary);file<<"P6\n"<<w<<" "<<h<<"\n255\n";
        for(int y=h-1;y>=0;--y)for(int x=0;x<w;++x)file.write(reinterpret_cast<char*>(rgba.data()+(size_t(y)*w+x)*4),3);
        return bool(file);
    };
    for(auto time:{.9,3.8,5.5}){
        c.begin(1280,720);engine(c,time);skipHint(c);c.end();
        if(!save(time<1?"01-ninja.ppm":time<4?"02-cross.ppm":"03-logo.ppm"))return false;
    }
    c.begin(1280,720);libraries(c);skipHint(c);c.end();if(!save("04-libraries.ppm"))return false;
    Movie movie;std::string error;if(!movie.open(root/"assets/startup",error))return false;
    while(movie.frames()<size_t(movie.fps()*12)&&!movie.ended())movie.advanceTo(12);
    if(!upload(c.video,movie.width(),movie.height(),movie.pixels().data()))return false;
    c.begin(1280,720);film(c,movie);c.end();return save("05-trailer.ppm");
}
}
