#pragma once
#include <cmath>
#include <algorithm>

// Absolute deadlines avoid drift. Coalesce missed deadlines instead of replaying
// stale mouse input or waiting a second full refresh after a slightly late frame.
struct FrameSchedule {
  double next=0;
  double hz=60;
  bool waiting=false;
  void refresh(int rate) { hz=(rate>=30&&rate<=360)?std::min(rate,144):60; }
  void advance(double now,double requested){
    const double period=1.0/requested;
    if(next<=0||now-next>period*2||next-now>period)next=now;
    next+=period;
    if(next<=now)next=now+period;
  }
};
