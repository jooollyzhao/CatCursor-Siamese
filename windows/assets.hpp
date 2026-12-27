#pragma once
#include <winhttp.h>
#include <bcrypt.h>
#include <shlobj.h>
#include "player.hpp"
#include <vector>
#include <filesystem>
#include "embedded.h"
namespace fs=std::filesystem;
using std::wstring;
using std::string;

namespace assets {
fs::path home, folder;
wstring wide(const string &s) {
  int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.data(),int(s.size()),nullptr,0);
  wstring out(n,0);
  if(n) MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.data(),int(s.size()),out.data(),n);
  return out;
}

bool matches(const string &bytes, const char *digest) {
  if(bytes.empty() || bytes.size()>releaseSize)return false;
  BCRYPT_ALG_HANDLE alg=nullptr;
  if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,nullptr,0)!=0)return false;
  UCHAR hash[32]={};
  NTSTATUS status=BCryptHash(alg,nullptr,0,(PUCHAR)bytes.data(),ULONG(bytes.size()),hash,sizeof(hash));
  BCryptCloseAlgorithmProvider(alg,0);
  if(status!=0)return false;
  const char *hex="0123456789abcdef";
  for(int n=0;n<32;n++)
    if(digest[2*n]!=hex[hash[n]>>4] || digest[2*n+1]!=hex[hash[n]&15])return false;
  return true;
}

struct Internet {
  HINTERNET h;
  ~Internet(){if(h)WinHttpCloseHandle(h);}
};

string download(HWND hwnd,UINT progress) {
  PostMessageW(hwnd,progress,0,0);
  Internet session{WinHttpOpen(L"CatCursor-Siamese/1.2.2",WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
      WINHTTP_NO_PROXY_NAME,WINHTTP_NO_PROXY_BYPASS,0)};
  if(!session.h)return {};
  WinHttpSetTimeouts(session.h,8000,12000,15000,30000);
  const auto start=GetTickCount64();
  wstring url=releaseURL,host,path;
  for(int hop=0;hop<5;++hop) {
    if(!player::splitURL(url,host,path))return {};
    Internet server{WinHttpConnect(session.h,host.c_str(),INTERNET_DEFAULT_HTTPS_PORT,0)};
    if(!server.h)return {};
    Internet request{WinHttpOpenRequest(server.h,L"GET",path.c_str(),nullptr,WINHTTP_NO_REFERER,
        WINHTTP_DEFAULT_ACCEPT_TYPES,WINHTTP_FLAG_SECURE|WINHTTP_FLAG_ESCAPE_DISABLE)};
    if(!request.h)return {};
    DWORD disabled=WINHTTP_DISABLE_REDIRECTS|WINHTTP_DISABLE_COOKIES|WINHTTP_DISABLE_AUTHENTICATION;
    if(!WinHttpSetOption(request.h,WINHTTP_OPTION_DISABLE_FEATURE,&disabled,sizeof disabled))return {};
    if(!WinHttpSendRequest(request.h,WINHTTP_NO_ADDITIONAL_HEADERS,0,nullptr,0,0,0) ||
       !WinHttpReceiveResponse(request.h,nullptr))return {};
    DWORD status=0,len=sizeof(status);
    if(!WinHttpQueryHeaders(request.h,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,
           nullptr,&status,&len,nullptr))return {};
    if(status==301||status==302||status==303||status==307||status==308){
      wchar_t location[8192]={};
      len=sizeof(location);
      if(!WinHttpQueryHeaders(request.h,WINHTTP_QUERY_LOCATION,nullptr,location,&len,nullptr))return {};
      url.assign(location,len/sizeof(wchar_t));
      continue;
    }
    if(status!=200)return {};
    string bytes;
    bytes.reserve(releaseSize);
    char block[32768];
    DWORD n;
    size_t previous=0;
    while(GetTickCount64()-start<120000) {
      if(!WinHttpReadData(request.h,block,sizeof(block),&n))return {};
      if(!n)return bytes;
      if(bytes.size()+n>releaseSize)return {};
      bytes.append(block,n);
      size_t pct=bytes.size()*100/releaseSize;
      if(pct>previous){previous=pct;PostMessageW(hwnd,progress,pct,0);}
    }
    return {};
  }
  return {};
}

struct Page { wstring html,error; };
Page collect(HWND hwnd, UINT progress) {
  auto result=player::resolve(home,folder,matches,[&](){return download(hwnd,progress);});
  switch(result.error){
    case player::Error::network:return {L"",L"未能从 GitHub 下载 Cat Cursor v1.0.2，请检查网络。"};
    case player::Error::invalid:return {L"",L"原包或动画文件校验失败，已停止加载。"};
    case player::Error::cache:return {L"",L"无法保存原包，请检查本地磁盘空间和文件夹写入权限。"};
    case player::Error::none:break;
  }
  string page=layout;
  page.replace(page.find("<!-- PLAYER -->"),15,result.scripts+player::scriptTag(skin));
  return {wide(page),L""};
}
}
