#include "../scheduler.hpp"
#include <cassert>
int main(){
 for(int hz:{60,75,90,120,144,165,240}){
   FrameSchedule schedule;schedule.refresh(hz);
   int n=std::min(hz,144);
   double now=10;
   for(int i=1;i<=n*5;i++){
     schedule.advance(now,schedule.hz);
     assert(std::abs(schedule.next-10.-i/double(n))<1e-8);
     now=schedule.next+(i%3)*.00021;
   }
   now+=3.0;
   schedule.advance(now,schedule.hz);
   assert(schedule.next>now&&schedule.next-now<=1./n+1e-9);
 }
}
