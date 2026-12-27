#include "../pixels.hpp"
#include <cassert>
int main(){
 for(unsigned a=0;a<256;++a)for(unsigned r=0;r<256;++r)for(unsigned b=0;b<256;++b){
   unsigned g=(r+b*31)&255;
   auto prem=[&](unsigned c){return (c*a+127)/255;};
   unsigned expected=(a<<24)|(prem(r)<<16)|(prem(g)<<8)|prem(b);
   unsigned char value[4]={(unsigned char)r,(unsigned char)g,(unsigned char)b,(unsigned char)a};
   uint32_t out;
   copyLayer(&out,value,1);
   assert(out==expected);
 }
}
