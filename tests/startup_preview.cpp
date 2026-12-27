#include "../startup/splash.hpp"
int main(int argc,char** argv){
    return argc==3&&towerdefense::startup::preview(argv[1],argv[2])?0:1;
}
