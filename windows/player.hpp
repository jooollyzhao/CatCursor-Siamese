#pragma once
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>
#include "miniz.h"
#include "pins.h"

namespace player {
namespace fs=std::filesystem;
using std::string;
constexpr size_t maxScript=256*1024;
constexpr char archiveName[]="CatCursor-macOS-universal.zip";
constexpr char legacyVersion[]="3fce9a372faf1710adb437d3466d3161b50f4a3b";

// Only HTTPS GitHub release redirects. Parse and validate before opening a connection.
inline bool splitURL(std::wstring_view url, std::wstring &host, std::wstring &path) {
  if(url.substr(0,8)!=L"https://" || url.find_first_of(L"\\\r\n\t #")!=url.npos)return false;
  size_t slash=url.find(L'/',8);
  if(slash==url.npos)return false;
  host=url.substr(8,slash-8);
  path=url.substr(slash);
  return host==L"github.com" || host==L"release-assets.githubusercontent.com" ||
         host==L"objects.githubusercontent.com";
}

inline string read(const fs::path &path, size_t limit) {
  std::ifstream in(path,std::ios::binary|std::ios::ate);
  if(!in)return {};
  auto len=in.tellg();
  if(len<=0 || len>std::streamoff(limit))return {};
  string buf(size_t(len),0);
  if(!in.seekg(0).read(buf.data(),len))return {};
  return buf;
}

using Verify=bool(*)(const string&,const char*);
inline string scriptTag(const string& js){return "<script>\n"+js+"\n</script>\n";}

inline string localScripts(const fs::path& dir,Verify matches) {
  string scripts;
  for(auto &part:engine) {
    auto js=read(dir/part.name,maxScript);
    if(!matches(js,part.hash))return {};
    scripts+=scriptTag(js);
  }
  return scripts;
}

// No archive-controlled names ever become disk paths. Read only the pinned
// scripts into memory, preserving the complete unmodified ZIP in the cache.
inline string archiveScripts(const string& bytes,Verify matches) {
  if(bytes.size()!=releaseSize || !matches(bytes,releaseHash))return {};
  mz_zip_archive zip{};
  if(!mz_zip_reader_init_mem(&zip,bytes.data(),bytes.size(),0))return {};
  struct Cleanup {mz_zip_archive* z; ~Cleanup(){mz_zip_reader_end(z);}} cleanup{&zip};
  string scripts;
  for(auto &part:engine) {
    auto key=string("Cat Cursor.app/Contents/Resources/")+part.name;
    int idx=mz_zip_reader_locate_file(&zip,key.c_str(),nullptr,MZ_ZIP_FLAG_CASE_SENSITIVE);
    mz_zip_archive_file_stat info{};
    if(idx<0 || !mz_zip_reader_file_stat(&zip,idx,&info) ||
       info.m_uncomp_size==0 || info.m_uncomp_size>maxScript)return {};
    string js(size_t(info.m_uncomp_size),0);
    if(!mz_zip_reader_extract_to_mem(&zip,idx,js.data(),js.size(),0) || !matches(js,part.hash))return {};
    scripts+=scriptTag(js);
  }
  return scripts;
}

inline bool save(const fs::path &target,const string &bytes) {
  std::error_code ec;
  fs::create_directories(target.parent_path(),ec);
  if(ec)return false;
  auto temp=target;
  temp+=".part";
  std::ofstream out(temp,std::ios::binary|std::ios::trunc);
  if(!out)return false;
  out.write(bytes.data(),bytes.size());
  out.close();
  if(out) {
#ifdef _WIN32
    if(MoveFileExW(temp.c_str(),target.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))return true;
#else
    fs::rename(temp,target,ec);
    if(!ec)return true;
#endif
  }
  fs::remove(temp,ec);
  return false;
}

enum class Error { none,network,invalid,cache };
struct Result { string scripts; Error error=Error::none; };

template<typename Fetch>
Result resolve(const fs::path& home,const fs::path& folder,Verify matches,Fetch fetch) {
  auto cache=home/"Upstream"/releaseVersion/archiveName;
  auto scripts=archiveScripts(read(cache,releaseSize),matches);
  if(!scripts.empty())return {std::move(scripts)};
  // A complete first-preview cache remains usable offline, with exactly the same pins.
  for(auto &dir:{home/"Player"/legacyVersion,folder/"Cat Cursor.app"/"Contents"/"Resources",folder/"Player"}) {
    scripts=localScripts(dir,matches);
    if(!scripts.empty())return {std::move(scripts)};
  }
  auto bytes=read(folder/archiveName,releaseSize);
  scripts=archiveScripts(bytes,matches);
  if(scripts.empty()){
    bytes=fetch();
    if(bytes.empty())return {{},Error::network};
    scripts=archiveScripts(bytes,matches);
    if(scripts.empty())return {{},Error::invalid};
  }
  if(!save(cache,bytes))return {{},Error::cache};
  return {std::move(scripts)};
}
}
