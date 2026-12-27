#pragma once
#include <cstdint>
#include <cstring>

// Chromium supplies unpremultiplied RGBA, UpdateLayeredWindow takes premultiplied BGRA.
// Process R and B together in two 16-bit lanes. Integer rounding is exact for a byte / 255.
inline uint32_t layerPixel(uint32_t rgba) {
  uint32_t a=rgba>>24;
  if(!a)return 0;
  uint32_t rb=((rgba&255u)<<16)|((rgba>>16)&255u);
  if(a==255)return rb|(rgba&0xff00ff00u);
  rb=rb*a+0x00800080u;
  rb=((rb+((rb>>8)&0x00ff00ffu))>>8)&0x00ff00ffu;
  uint32_t g=((rgba>>8)&255u)*a+128;
  return (a<<24)|rb|((g+(g>>8))&0xff00u);
}
inline void copyLayer(void *dest,const unsigned char *src,int count){
  auto out=static_cast<uint32_t*>(dest);
  for(int i=0;i<count;i++){
    uint32_t p;
    std::memcpy(&p,src+4*i,4);
    out[i]=layerPixel(p);
  }
}
