// Run inside the temporary build directory on macOS with the actual pinned release.
#include <CommonCrypto/CommonDigest.h>
#include <cassert>
#include <iostream>
#include "../player.hpp"
namespace fs=std::filesystem;
using std::string;
static bool check(const string &data,const char *digest) {
  if(data.empty())return false;
  unsigned char raw[CC_SHA256_DIGEST_LENGTH];
  CC_SHA256(data.data(),CC_LONG(data.size()),raw);
  const char *hex="0123456789abcdef";
  string out;
  for(unsigned char b:raw){out+=hex[b>>4];out+=hex[b&15];}
  return out==digest;
}
int main(int argc,char** argv) {
  assert(argc==2);
  using namespace player;
  std::wstring host,path;
  assert(splitURL(releaseURL,host,path)&&host==L"github.com");
  assert(splitURL(L"https://release-assets.githubusercontent.com/a?b=%3A&c=d",host,path));
  assert(path==L"/a?b=%3A&c=d");
  for(auto bad:{L"http://github.com/test",L"https://github.com.example.org/a",L"https://github.com@other/a",
                L"https://other/a",L"https://github.com:80/a",L"https://github.com/\r\n" })
    assert(!splitURL(bad,host,path));
  const auto good=player::read(argv[1],releaseSize);
  assert(good.size()==releaseSize);
  auto bad=good;
  bad[releaseSize/3]^=1;
  const auto scripts=archiveScripts(good,check);
  assert(!scripts.empty());
  assert(archiveScripts(bad,check).empty());
  assert(archiveScripts(good.substr(0,good.size()-1),check).empty());
  assert(archiveScripts(good,[](const string& d,const char* h){
    return h==releaseHash && check(d,h);
  }).empty());
  fs::path home="测试缓存",folder="便携目录";
  auto cache=home/"Upstream"/releaseVersion/archiveName;
  int calls=0;
  auto fetch=[&](){++calls;return good;};
  auto offline=[&]()->string {assert(false&&"Unnecessary network access");return {};};
  assert(resolve(home,folder,check,[](){return string();}).error==Error::network);
  assert(resolve(home,folder,check,[&](){return bad;}).error==Error::invalid);
  assert(!fs::exists(cache));
  assert(resolve(home,folder,check,fetch).scripts==scripts && calls==1);
  assert(player::read(cache,releaseSize)==good);
  assert(resolve(home,folder,check,offline).scripts==scripts);
  assert(save(cache,bad));
  assert(resolve(home,folder,check,fetch).scripts==scripts && calls==2);
  assert(player::read(cache,releaseSize)==good);
  assert(save(folder/archiveName,good));
  assert(resolve("manual",folder,check,offline).scripts==scripts);
  assert(resolve("manual","moved",check,offline).scripts==scripts);
  assert(save("noaccess/file","blocked"));
  assert(resolve("noaccess/file",folder,check,offline).error==Error::cache);
  auto old=fs::path("legacy")/"Player"/legacyVersion;
  auto app=fs::path("unpacked")/"Cat Cursor.app"/"Contents"/"Resources";
  const string start="<script>\n",end="\n</script>\n";
  size_t off=0;
  for(auto &part:engine) {
    assert(scripts.substr(off,start.size())==start);
    off+=start.size();
    auto pos=scripts.find(end,off);
    assert(pos!=string::npos);
    auto js=scripts.substr(off,pos-off);
    assert(check(js,part.hash));
    assert(save(old/part.name,js)&&save(app/part.name,js));
    off=pos+end.size();
  }
  assert(off==scripts.size());
  assert(resolve("legacy","empty",check,offline).scripts==scripts);
  assert(resolve("unused","unpacked",check,offline).scripts==scripts);
  assert(save(old/engine[0].name,"damaged"));
  assert(resolve("legacy","empty",check,fetch).scripts==scripts&&calls==3);
  std::cout<<"PASS release pins, redirect policy, failed/retried download, offline restart, "
           <<"cache repair, manual ZIP, write error, previous preview, unpacked app\n";
}
