#pragma once
#include <algorithm>
#include <cmath>
struct Motion {
  double x=0,y=0,then=0,start=0,anchorX=0,anchorY=0;
  bool dragging=false,down=false,first=true;
  int buttons=0,hit=0;
  void update(double mx,double my,int mask,int taps,double now,double dpi,int speed){
    const int pressed=(mask&~buttons)|taps;
    if(pressed)hit=pressed&4?3:pressed&2?2:1;
    buttons=mask;
    if(!(mask&1)) { down=false; dragging=false; }
    else if(!down){ down=true; start=now; anchorX=mx; anchorY=my; }
    else {
      double delta=std::hypot(mx-anchorX,my-anchorY)/dpi;
      dragging=dragging||now-start>=.22||(now-start>=.14&&delta>=4)||delta>=12;
    }
    double limit=std::clamp(now-then,0.,.05)*speed*dpi;
    double d=std::hypot(mx-x,my-y);
    if(!first && !dragging && speed<2500 && d>limit){
      x+=(mx-x)*limit/d; y+=(my-y)*limit/d;
    }else{x=mx;y=my;}
    first=false; then=now;
  }
};
