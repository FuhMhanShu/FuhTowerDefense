#include "../startup/sequence.hpp"
#include "../startup/movie.hpp"
#include <iostream>
#include <limits>

using namespace towerdefense::startup;
#define REQUIRE(condition) do { if(!(condition)){std::cerr<<"Failed: "<<#condition<<'\n';return 1;} } while(false)

int main(int argc,char** argv){
    REQUIRE(argc==2);
    Sequence seq;
    REQUIRE(seq.stage()==Stage::Engine);
    seq.advance(-1);seq.advance(std::numeric_limits<double>::quiet_NaN());
    REQUIRE(seq.elapsed()==0);
    seq.advance(6.4);REQUIRE(seq.stage()==Stage::Engine);
    seq.advance(.2);REQUIRE(seq.stage()==Stage::Libraries);
    seq.advance(9);REQUIRE(seq.stage()==Stage::Trailer);
    seq.advance(90);REQUIRE(seq.finished());
    seq.next();REQUIRE(seq.finished());
    Sequence skipped; skipped.next();skipped.next();skipped.next();REQUIRE(skipped.finished());
    const auto crossing=pose(3.8), final=pose(6);
    REQUIRE(crossing.left.x<crossing.right.x);
    REQUIRE(std::abs(crossing.left.x+crossing.right.x-1280)<1);
    REQUIRE(crossing.left.angle>0&&crossing.right.angle>0);
    REQUIRE(final.logoAlpha==1&&final.swordAlpha==0&&final.ninjaAlpha==0);
    auto widescreen=fit(1920,1080,1280,720), square=fit(1000,1000,1280,720);
    REQUIRE(widescreen.x==0&&widescreen.y==0&&widescreen.w==1920);
    REQUIRE(square.y>0&&square.w==1000);
    REQUIRE(fit(0,0,1280,720).w==0);
    Movie movie;std::string error;
    REQUIRE(!movie.open(std::filesystem::path(argv[1])/"not-found",error));
    REQUIRE(!error.empty());
    REQUIRE(movie.open(argv[1],error));
    REQUIRE(movie.width()==1280&&movie.height()==720&&movie.fps()==24);
    REQUIRE(movie.frames()==1&&movie.pixels().size()==1280u*720*4);
    for(int frame=1;frame<2160;++frame)movie.advanceTo(double(frame)/24);
    REQUIRE(movie.frames()>=2159&&movie.frames()<=2160);
    std::cout<<"Startup: state, sword alignment, aspect ratio, missing file, full video ("<<movie.frames()<<" frames) OK\n";
}
