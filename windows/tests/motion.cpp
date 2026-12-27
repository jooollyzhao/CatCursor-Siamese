#include <cassert>
#include <cmath>
#include "../motion.hpp"
int main(){
 Motion m;
 m.update(-100,80,0,0,0,1,300);assert(m.x==-100&&m.y==80);
 m.update(-40,160,0,0,.02,1,300);assert(std::abs(m.x+96.4)<.01);
 m.update(-40,160,1,0,.03,1,300);assert(m.hit==1&&!m.dragging);
 m.hit=0;m.update(-41,160,1,0,.04,1,300);assert(m.hit==0);
 m.update(-15,159,1,0,.05,1,300);assert(m.dragging&&m.x==-15&&m.y==159);
 m.update(1900,-120,0,0,.06,1,2500);assert(!m.dragging&&m.x==1900&&m.y==-120);
 m.update(1900,-120,2,0,.07,1,2500);assert(m.hit==2);
 m.update(1900,-120,4,0,.08,1,2500);assert(m.hit==3);
 m.update(1900,-120,0,1,.09,1,2500);assert(m.hit==1);
 m.update(1900,-120,1,0,.10,1.5,2500);m.update(1900,-120,1,0,.34,1.5,2500);assert(m.dragging);
}
