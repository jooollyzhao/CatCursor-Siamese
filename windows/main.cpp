#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <shellapi.h>
#include <mmdeviceapi.h>
#include <endpointvolume.h>
#include <shellscalingapi.h>
#include <wrl/client.h>
#include <memory>
#include <array>
#include <atomic>
#include <functional>
#include <cstdio>
#include "WebView2.h"
#include "wv_iids.h"
#include <chrono>
#include "motion.hpp"
#include "pixels.hpp"
#include "scheduler.hpp"
#include "assets.hpp"
using Microsoft::WRL::ComPtr;
constexpr wchar_t title[]=L"Cat Cursor · 暹罗";
constexpr wchar_t windowName[]=L"jooollyzhao.CatCursorSiamese.Settings";
constexpr UINT TRAY=WM_APP+1,LOADED=WM_APP+2,PROGRESS=WM_APP+3,FAIL=WM_APP+4;
constexpr int MAX_N=960;
HWND panel=nullptr,overlay=nullptr;
UINT taskbarCreated;
NOTIFYICONDATAW tray{};
ComPtr<ICoreWebView2Controller> controller;
ComPtr<ICoreWebView2> web;
ComPtr<ICoreWebView2Environment> environment;
ComPtr<ICoreWebView2SharedBuffer> shared;
BYTE *buffer=nullptr;
using Loader=decltype(&CreateCoreWebView2EnvironmentWithOptions);
Loader loadWebView=nullptr;
wstring page,notice=L"正在准备小猫…";
fs::path ini;
std::array<int,5> prefs{1,0,100,0,2000};
bool busy=false,active=false,paused=false,inMenu=false,visible=false,quitting=false,alive=false;
unsigned long long issued=0;
FrameSchedule clockwork;
HANDLE frameTimer=nullptr;
bool useFallback=false;
HMONITOR currentDisplay=nullptr;
double lastMove=0;
POINT previousPointer{};
double seconds(){
  using namespace std::chrono;
  return duration<double>(steady_clock::now().time_since_epoch()).count();
}
void refreshDisplay(HMONITOR monitor){
  if(monitor==currentDisplay)return;
  currentDisplay=monitor;
  MONITORINFOEXW info{};info.cbSize=sizeof(info);DEVMODEW mode{};mode.dmSize=sizeof mode;
  clockwork.refresh(GetMonitorInfoW(monitor,&info)&&EnumDisplaySettingsW(info.szDevice,ENUM_CURRENT_SETTINGS,&mode)?
                    int(mode.dmDisplayFrequency):60);
}
unsigned seq=0;
int n=0,clicks=0,action=0;
double wheelX=0,wheelY=0;
POINT presentedOffset{};
Motion motion;
EventRegistrationToken msgToken{},failToken{};
HWND front=nullptr;
// Only read the output volume scalar. No audio recording or playback.
struct OutputVolume {
  ComPtr<IMMDeviceEnumerator> devices;
  ComPtr<IAudioEndpointVolume> endpoint;
  ULONGLONG next=0;
  float previous=-1;
  void reset(){endpoint.Reset();devices.Reset();previous=-1;}
  bool changed(ULONGLONG now){
    if(now<next)return false;
    next=now+250;
    if(!endpoint){
      if(!devices&&FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_INPROC_SERVER,
        __uuidof(IMMDeviceEnumerator),reinterpret_cast<void**>(devices.GetAddressOf())))){next+=5000;return false;}
      ComPtr<IMMDevice> device;
      if(FAILED(devices->GetDefaultAudioEndpoint(eRender,eMultimedia,&device))||
         FAILED(device->Activate(__uuidof(IAudioEndpointVolume),CLSCTX_INPROC_SERVER,nullptr,
             reinterpret_cast<void**>(endpoint.GetAddressOf())))){next+=2000;return false;}
    }
    float current=0;
    if(FAILED(endpoint->GetMasterVolumeLevelScalar(&current))){reset();return false;}
    bool diff=previous>=0&&std::abs(current-previous)>.0001f;previous=current;return diff;
  }
} volume;

template<class I,class... Args>
struct Handler final : I {
  std::atomic<ULONG> refs{1};
  std::function<void(Args...)> call;
  explicit Handler(std::function<void(Args...)> f):call(std::move(f)){}
  HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void** result) override{
    if(!result)return E_POINTER;
    *result=nullptr;
    if(!IsEqualGUID(id,IID_IUnknown)&&!IsEqualGUID(id,webIID<I>()))return E_NOINTERFACE;
    *result=static_cast<I*>(this);AddRef();return S_OK;
  }
  ULONG STDMETHODCALLTYPE AddRef() override{return ++refs;}
  ULONG STDMETHODCALLTYPE Release() override {auto r=--refs;if(!r)delete this;return r;}
  HRESULT STDMETHODCALLTYPE Invoke(Args... args) override {if(!quitting)call(args...);return S_OK;}
};
template<class I,class... Args,class F> ComPtr<I> callback(F fn){
  ComPtr<I> p;p.Attach(new Handler<I,Args...>(fn));return p;
}

void bound(){
  auto &p=prefs;
  p[0]=!!p[0];p[1]=std::clamp(p[1],0,3);p[2]=std::clamp(p[2],50,150);
  p[3]=std::clamp(p[3],0,60); p[4]=std::clamp(p[4],300,2500);
}
constexpr const wchar_t *keys[]={L"Siamese",L"Depth",L"Size",L"Gap",L"Speed"};
void save(){
  for(size_t j=0;j<prefs.size();j++)
    WritePrivateProfileStringW(L"Cat",keys[j],std::to_wstring(prefs[j]).c_str(),ini.c_str());
}
void send(const wstring &s){if(web)web->PostWebMessageAsString(s.c_str());}
void configure(){
  wstring s=L"config";for(int i:prefs)s+=L" "+std::to_wstring(i);send(s);
  send(paused?L"pause 1":L"pause 0");
}
void stop(){
  if(visible)ShowWindow(overlay,SW_HIDE);
  visible=false;motion=Motion{};clicks=action=0;wheelX=wheelY=0;
}
void toggle(){paused=!paused;stop();configure();}
void showPanel(){
  ShowWindow(panel,SW_RESTORE);SetForegroundWindow(panel);
  if(controller)controller->put_IsVisible(TRUE);
}
void abortRuntime(int kind=1){PostMessageW(panel,FAIL,kind,0);}
void addTray(){
  tray.cbSize=sizeof(tray);tray.hWnd=panel;tray.uID=1;tray.uFlags=NIF_MESSAGE|NIF_ICON|NIF_TIP;
  tray.uCallbackMessage=TRAY;
  tray.hIcon=(HICON)LoadImageW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(101),IMAGE_ICON,32,32,LR_DEFAULTCOLOR);
  wcscpy_s(tray.szTip,L"Cat Cursor · 暹罗");
  Shell_NotifyIconW(NIM_ADD,&tray);
}
void menu(){
  inMenu=true;stop();
  HMENU pop=CreatePopupMenu();
  AppendMenuW(pop,MF_STRING,10,L"设置…");
  AppendMenuW(pop,MF_STRING,11,paused?L"继续跟随":L"暂停跟随");
  AppendMenuW(pop,MF_SEPARATOR,0,nullptr);
  for(int j=0;j<4;j++){
    static const wchar_t* names[]={L"奶油",L"浅烘",L"深烘",L"焦糊"};
    AppendMenuW(pop,MF_STRING|(prefs[0]&&prefs[1]==j?MF_CHECKED:0),20+j,names[j]);
  }
  AppendMenuW(pop,MF_STRING|(!prefs[0]?MF_CHECKED:0),24,L"黑猫");
  AppendMenuW(pop,MF_SEPARATOR,0,nullptr);AppendMenuW(pop,MF_STRING,12,L"退出");
  POINT p;GetCursorPos(&p);SetForegroundWindow(panel);
  int id=TrackPopupMenu(pop,TPM_RIGHTBUTTON|TPM_RETURNCMD|TPM_NONOTIFY,p.x,p.y,0,panel,nullptr);
  DestroyMenu(pop);PostMessageW(panel,WM_NULL,0,0);inMenu=false;
  if(id==10)showPanel();
  if(id==11)toggle();
  if(id==12)DestroyWindow(panel);
  if(id>=20&&id<=24){
    prefs[0]=id<24;if(id<24)prefs[1]=id-20;save();configure();
  }
}

struct Layer {
 HDC dc=nullptr; HBITMAP bmp=nullptr;HGDIOBJ previous=nullptr;
 void *bits=nullptr;int side=0;
 void clear(){
   if(dc&&previous)SelectObject(dc,previous);
   if(bmp)DeleteObject(bmp);
   if(dc)DeleteDC(dc);
   dc=nullptr;bmp=nullptr;bits=nullptr;previous=nullptr;side=0;
 }
 // When WebView2 is late, keep the last complete sprite in step with the pointer.
 void reposition(){
   POINT dest{LONG(std::round(motion.x))+presentedOffset.x,LONG(std::round(motion.y))+presentedOffset.y};
   SetWindowPos(overlay,nullptr,dest.x,dest.y,0,0,SWP_NOACTIVATE|SWP_NOSIZE|SWP_NOZORDER);
 }
 bool display(int left,int top,int width){
   if(width!=side){
     clear();dc=CreateCompatibleDC(nullptr);if(!dc)return false;
     BITMAPINFO bi{};auto &b=bi.bmiHeader;b.biSize=sizeof b;b.biWidth=width;b.biHeight=-width;
     b.biPlanes=1;b.biBitCount=32;b.biCompression=BI_RGB;
     bmp=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,&bits,nullptr,0);if(!bmp)return false;
     previous=SelectObject(dc,bmp);side=width;
   }
   copyLayer(bits,buffer,width*width);
   presentedOffset={left-n/2,top-n/2};
   POINT location{LONG(std::round(motion.x))+presentedOffset.x,LONG(std::round(motion.y))+presentedOffset.y};
   POINT source{};SIZE dims{width,width};BLENDFUNCTION blend{AC_SRC_OVER,0,255,AC_SRC_ALPHA};
   if(!UpdateLayeredWindow(overlay,nullptr,&location,&dims,dc,&source,0,&blend,ULW_ALPHA))return false;
   if(!visible){SetWindowPos(overlay,HWND_TOPMOST,0,0,0,0,SWP_SHOWWINDOW|SWP_NOACTIVATE|SWP_NOSIZE|SWP_NOMOVE);visible=true;}
   return true;
 }
} layer;

bool tracking(POINT &p){
 if(!active||paused||inMenu||!GetCursorPos(&p))return false;
 RECT r{};
 if(IsWindowVisible(panel)&&!IsIconic(panel)&&GetWindowRect(panel,&r)&&PtInRect(&r,p))return false;
 return true;
}
void tick(){
 POINT p{};const double now=seconds();const auto time=static_cast<ULONGLONG>(now*1000);
 if(!tracking(p)){stop();return;}
 HMONITOR monitor=MonitorFromPoint(p,MONITOR_DEFAULTTONEAREST);
 refreshDisplay(monitor);
 UINT xdpi=96,ydpi=96;
 if(FAILED(GetDpiForMonitor(monitor,MDT_EFFECTIVE_DPI,&xdpi,&ydpi)))xdpi=96;
 const double scale=std::clamp(xdpi/96.,1.,2.);
 const int buttons=((GetAsyncKeyState(VK_LBUTTON)&0x8000)?1:0)|
   ((GetAsyncKeyState(VK_RBUTTON)&0x8000)?2:0)|((GetAsyncKeyState(VK_MBUTTON)&0x8000)?4:0);
 if(p.x!=previousPointer.x||p.y!=previousPointer.y||buttons||clicks||wheelX||wheelY)lastMove=now;
 previousPointer=p;
 const double prevX=motion.x,prevY=motion.y;
 motion.update(p.x,p.y,buttons,clicks,now,scale,prefs[4]);clicks=0;
 if(volume.changed(time)&&!motion.dragging)action=2;
 auto nowFront=GetForegroundWindow();
 if(nowFront&&nowFront!=front){if(front&&nowFront!=panel&&front!=panel)action=1;front=nowFront;}
 if(busy){
   clockwork.waiting=true;
   if(visible&&time-issued<=500&&(motion.x!=prevX||motion.y!=prevY))layer.reposition();
   if(time-issued>500&&visible)stop();
   if(time-issued>6000){active=false;abortRuntime(2);}
   return;
 }
 MONITORINFO mi{};mi.cbSize=sizeof mi;GetMonitorInfoW(monitor,&mi);
 int edge=p.x-mi.rcMonitor.left<100*scale?-1:mi.rcMonitor.right-p.x<100*scale?1:0;
 n=int(std::round(480*scale));
 clockwork.waiting=false;
 wchar_t s[256];
 swprintf(s,256,L"frame %u %d %.3f %.3f %d %d %d %.2f %.2f %d %d",++seq,n,
    100000+motion.x/scale,100000+motion.y/scale,motion.hit,!visible,motion.dragging,
    wheelX,wheelY,action,edge);
 motion.hit=0;wheelX=wheelY=0;action=0;issued=time;busy=true;send(s);
}

// The timer is driven by the UI message pump. Never render from a worker thread:
// WebView2 and the layered window belong to this apartment.
void armFrame(){
 if(useFallback)return;
 auto now=seconds();
 if(!frameTimer){
   constexpr DWORD highResolution=0x00000002;
   frameTimer=CreateWaitableTimerExW(nullptr,nullptr,highResolution,TIMER_MODIFY_STATE|SYNCHRONIZE);
 }
 LARGE_INTEGER delay{};
 delay.QuadPart=-std::max<LONGLONG>(1,LONGLONG((clockwork.next-now)*10000000.0));
 if(!frameTimer||!SetWaitableTimer(frameTimer,&delay,0,nullptr,nullptr,FALSE)){
   if(frameTimer){CloseHandle(frameTimer);frameTimer=nullptr;}
   useFallback=true;
   SetTimer(panel,1,15,nullptr);
 }
}
void pumpFrame(){
 const double start=seconds();
 tick();
 const double rate=paused||!active?15.0:(start-lastMove>3.0?std::min(60.0,clockwork.hz):clockwork.hz);
 clockwork.advance(start,rate);
 armFrame();
}
void onMessage(const wchar_t* message){
 if(!wcscmp(message,L"ready")){
   ComPtr<ICoreWebView2Environment12> ext;
   ComPtr<ICoreWebView2_17> view;
   if(FAILED(environment->QueryInterface(webIID<ICoreWebView2Environment12>(),(void**)ext.GetAddressOf())) ||
      FAILED(web->QueryInterface(webIID<ICoreWebView2_17>(),(void**)view.GetAddressOf())) ||
      FAILED(ext->CreateSharedBuffer(UINT64(MAX_N)*MAX_N*4,&shared))||
      FAILED(shared->get_Buffer(&buffer))){abortRuntime();return;}
   configure();
   if(FAILED(view->PostSharedBufferToScript(shared.Get(),COREWEBVIEW2_SHARED_BUFFER_ACCESS_READ_WRITE,L"{}")))abortRuntime();
 }else if(!wcscmp(message,L"surface")){
   KillTimer(panel,2);
   active=alive=true;clockwork.next=seconds();armFrame();
 }else if(!wcscmp(message,L"exit"))PostMessageW(panel,WM_APP+8,0,0);
 else if(!wcscmp(message,L"pause"))toggle();
 else if(!wcscmp(message,L"failed"))abortRuntime(2);
 else if(!wcsncmp(message,L"set ",4)){
   std::array<int,5> a{};
   if(swscanf(message+4,L"%d%d%d%d%d",&a[0],&a[1],&a[2],&a[3],&a[4])==5){
     prefs=a;bound();SetTimer(panel,3,250,nullptr);
   }
 }else if(!wcsncmp(message,L"done ",5)&&busy&&wcstoul(message+5,nullptr,10)==seq){
   busy=false;POINT p{};
   int left=0,top=0,side=0;
   if(swscanf(message+5,L"%*u %*ls %d %d %d",&left,&top,&side)!=3 ||
      side<=0||side>n||left<0||top<0||left>n-side||top>n-side){abortRuntime(2);return;}
   if(buffer&&tracking(p)&&!motion.first&&!layer.display(left,top,side)){abortRuntime(2);return;}
   if(clockwork.waiting&&!useFallback&&active&&!paused){
     clockwork.waiting=false;
     if(clockwork.next-seconds()>0.3/clockwork.hz){
       clockwork.next=seconds();armFrame();
     }
   }
 }
}
void controllerReady(HRESULT hr,ICoreWebView2Controller *c){
 if(FAILED(hr)||!c){abortRuntime();return;}
 controller=c;
 if(FAILED(c->get_CoreWebView2(&web))||!web){abortRuntime();return;}
 RECT r{};GetClientRect(panel,&r);controller->put_Bounds(r);controller->put_IsVisible(TRUE);
 ComPtr<ICoreWebView2Settings> options;
 if(SUCCEEDED(web->get_Settings(&options))){
   options->put_AreDefaultContextMenusEnabled(FALSE);
   options->put_AreDevToolsEnabled(FALSE);
   options->put_IsStatusBarEnabled(FALSE);
   options->put_IsZoomControlEnabled(FALSE);
   options->put_IsWebMessageEnabled(TRUE);
 }
 auto messages=callback<ICoreWebView2WebMessageReceivedEventHandler,ICoreWebView2*,ICoreWebView2WebMessageReceivedEventArgs*>(
   [](ICoreWebView2*,ICoreWebView2WebMessageReceivedEventArgs *arg){
     LPWSTR text=nullptr;
     if(SUCCEEDED(arg->TryGetWebMessageAsString(&text))&&text){onMessage(text);CoTaskMemFree(text);}
   });
 auto failure=callback<ICoreWebView2ProcessFailedEventHandler,ICoreWebView2*,ICoreWebView2ProcessFailedEventArgs*>(
   [](ICoreWebView2*,ICoreWebView2ProcessFailedEventArgs*){abortRuntime(2);});
 if(FAILED(web->add_WebMessageReceived(messages.Get(),&msgToken))||
    FAILED(web->add_ProcessFailed(failure.Get(),&failToken))||
    FAILED(web->NavigateToString(page.c_str())))abortRuntime(2);
 page.clear();
}
void launchBrowser(){
 auto ready=callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler,HRESULT,ICoreWebView2Environment*>(
   [](HRESULT hr,ICoreWebView2Environment *e){
     if(FAILED(hr)||!e){abortRuntime();return;}
     environment=e;
     auto created=callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler,HRESULT,ICoreWebView2Controller*>(controllerReady);
     if(FAILED(e->CreateCoreWebView2Controller(panel,created.Get())))abortRuntime();
   });
 SetTimer(panel,2,45000,nullptr);
 if(FAILED(loadWebView(nullptr,(assets::home/L"WebView").c_str(),nullptr,ready.Get())))abortRuntime();
}
void fetch(){
 HANDLE thread=CreateThread(nullptr,0,[](LPVOID)->DWORD{
   auto *p=new assets::Page;
   try{*p=assets::collect(panel,PROGRESS);}catch(...){p->error=L"准备动画文件失败，请检查本机存储空间。";}
   if(!PostMessageW(panel,LOADED,0,(LPARAM)p))delete p;
   return 0;
 },nullptr,0,nullptr);
 if(thread)CloseHandle(thread);else abortRuntime(2);
}

LRESULT CALLBACK windowProc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){
 if(taskbarCreated&&msg==taskbarCreated){addTray();return 0;}
 switch(msg){
 case WM_APP+8:DestroyWindow(hwnd);return 0;
 case WM_APP+9:showPanel();return 0;
 case WM_CLOSE:
   if(alive)ShowWindow(hwnd,SW_HIDE);else DestroyWindow(hwnd);
   return 0;
 case WM_SIZE:
   if(controller&&wp!=SIZE_MINIMIZED){
     RECT r{};GetClientRect(hwnd,&r);controller->put_Bounds(r);
   }
   return 0;
 case WM_DISPLAYCHANGE:currentDisplay=nullptr;break;
 case WM_MOVE:
   if(controller)controller->NotifyParentWindowPositionChanged();
   return 0;
 case WM_DPICHANGED:{
   auto r=*(RECT*)lp;
   SetWindowPos(hwnd,nullptr,r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_NOZORDER|SWP_NOACTIVATE);
   return 0;
 }
 case WM_PAINT:{
   PAINTSTRUCT ps{};HDC dc=BeginPaint(hwnd,&ps);RECT r{};GetClientRect(hwnd,&r);
   if(!alive){
     auto font=CreateFontW(-MulDiv(16,int(GetDpiForWindow(hwnd)),96),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,
           DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Microsoft YaHei UI");
     auto old=SelectObject(dc,font);SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(97,67,45));
     DrawTextW(dc,notice.c_str(),-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
     SelectObject(dc,old);DeleteObject(font);
   }
   EndPaint(hwnd,&ps);return 0;
 }
 case WM_INPUT:{
   RAWINPUT input{};UINT size=sizeof input;
   if(active&&!paused&&GetRawInputData((HRAWINPUT)lp,RID_INPUT,&input,&size,sizeof(RAWINPUTHEADER))!=UINT(-1) &&
      input.header.dwType==RIM_TYPEMOUSE){
     auto m=input.data.mouse;
     if(m.usButtonFlags&RI_MOUSE_LEFT_BUTTON_DOWN)clicks|=1;
     if(m.usButtonFlags&RI_MOUSE_RIGHT_BUTTON_DOWN)clicks|=2;
     if(m.usButtonFlags&RI_MOUSE_MIDDLE_BUTTON_DOWN)clicks|=4;
     if(m.usButtonFlags&RI_MOUSE_WHEEL)wheelY+=SHORT(m.usButtonData)/12.;
     if(m.usButtonFlags&RI_MOUSE_HWHEEL)wheelX+=SHORT(m.usButtonData)/12.;
   }
   break;
 }
 case TRAY:
   if(lp==WM_LBUTTONUP)showPanel();
   else if(lp==WM_RBUTTONUP)menu();
   return 0;
 case PROGRESS:
   notice=wp==100 ? L"正在校验动画文件…" :
     L"从 GitHub 下载原包（约 3 MB）  "+std::to_wstring(wp)+L"%";
   InvalidateRect(hwnd,nullptr,TRUE);return 0;
 case LOADED:{
   std::unique_ptr<assets::Page> p((assets::Page*)lp);
   if(p->html.empty()){
     wstring message=p->error+L"\n\n可重试，或把 0xlau 的 CatCursor-macOS-universal.zip 放在 EXE 旁再重试，无需解压原包。";
     if(MessageBoxW(hwnd,message.c_str(),title,MB_ICONWARNING|MB_RETRYCANCEL)==IDRETRY)fetch();
     else DestroyWindow(hwnd);
   }else{
     page=std::move(p->html);notice=L"正在打开小猫…";InvalidateRect(hwnd,nullptr,TRUE);launchBrowser();
   }
   return 0;
 }
 case WM_TIMER:
   if(wp==1)tick();
   if(wp==2&&!alive){KillTimer(panel,2);abortRuntime();}
   if(wp==3){KillTimer(panel,3);save();}
   return 0;
 case FAIL:{
   if(quitting)return 0;
   quitting=true;active=false;stop();KillTimer(hwnd,1);KillTimer(hwnd,2);
   if(wp==1){
     if(MessageBoxW(hwnd,L"需要 Microsoft Edge WebView2 运行时。是否打开微软官方下载页，安装或更新后再启动小猫？",title,MB_YESNO|MB_ICONINFORMATION)==IDYES)
      ShellExecuteW(nullptr,L"open",L"https://developer.microsoft.com/microsoft-edge/webview2/#download",nullptr,nullptr,SW_SHOWNORMAL);
   }else MessageBoxW(hwnd,L"小猫的显示组件没有正常运行。请重新打开应用，或安装最新版 WebView2 运行时。",title,MB_OK|MB_ICONERROR);
   DestroyWindow(hwnd);return 0;
 }
 case WM_DESTROY:
   quitting=true;active=false;stop();
   if(alive)save();
   Shell_NotifyIconW(NIM_DELETE,&tray);
   if(web){web->remove_WebMessageReceived(msgToken);web->remove_ProcessFailed(failToken);}
   if(controller)controller->Close();
   shared.Reset();web.Reset();controller.Reset();environment.Reset();layer.clear();
   if(overlay)DestroyWindow(overlay);
   PostQuitMessage(0);return 0;
 }
 return DefWindowProcW(hwnd,msg,wp,lp);
}

int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int){
 HANDLE single=CreateMutexW(nullptr,FALSE,L"Local\\jooollyzhao.CatCursorSiamese");
 if(single&&GetLastError()==ERROR_ALREADY_EXISTS){
   if(auto other=FindWindowW(windowName,nullptr))PostMessageW(other,WM_APP+9,0,0);
   CloseHandle(single);return 0;
 }
 if(FAILED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED)))return 2;
 wchar_t filename[32768]{};
 GetModuleFileNameW(nullptr,filename,32768);
 assets::folder=fs::path(filename).parent_path();
 auto dll=LoadLibraryExW((assets::folder/L"WebView2Loader.dll").c_str(),nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32|LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR);
 if(dll)loadWebView=(Loader)GetProcAddress(dll,"CreateCoreWebView2EnvironmentWithOptions");
 if(!loadWebView){
   MessageBoxW(nullptr,L"请先将整个 ZIP 全部解压，确保 WebView2Loader.dll 和 EXE 保存在一起。",title,MB_OK|MB_ICONERROR);
   return 2;
 }
 PWSTR root=nullptr;
 if(FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData,0,nullptr,&root)))return 2;
 assets::home=fs::path(root)/L"CatCursorSiamese";CoTaskMemFree(root);
 std::error_code ec;fs::create_directories(assets::home,ec);
 if(ec){MessageBoxW(nullptr,L"无法创建用户设置目录，请检查本地文件夹权限。",title,MB_OK|MB_ICONERROR);return 2;}
 ini=assets::home/L"settings.ini";
 for(size_t i=0;i<prefs.size();i++)prefs[i]=GetPrivateProfileIntW(L"Cat",keys[i],prefs[i],ini.c_str());
 bound();
 WNDCLASSW cls{};cls.lpfnWndProc=windowProc;cls.hInstance=instance;cls.lpszClassName=windowName;
 cls.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(101));cls.hCursor=LoadCursorW(nullptr,IDC_ARROW);cls.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);
 if(!RegisterClassW(&cls))return 2;
 DWORD style=WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX|WS_CLIPCHILDREN;
 UINT dpi=GetDpiForSystem();RECT r{0,0,MulDiv(446,dpi,96),MulDiv(510,dpi,96)};
 AdjustWindowRectExForDpi(&r,style,FALSE,0,dpi);
 int w=r.right-r.left,h=r.bottom-r.top;
 panel=CreateWindowExW(0,windowName,title,style,(GetSystemMetrics(SM_CXSCREEN)-w)/2,
       std::max(0,(GetSystemMetrics(SM_CYSCREEN)-h)/2),w,h,nullptr,nullptr,instance,nullptr);
 if(!panel)return 2;
 WNDCLASSW sprite{};sprite.hInstance=instance;sprite.lpszClassName=L"CatCursorSiamese.Sprite";
 sprite.lpfnWndProc=DefWindowProcW;RegisterClassW(&sprite);
 overlay=CreateWindowExW(WS_EX_LAYERED|WS_EX_TRANSPARENT|WS_EX_TOPMOST|WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW,
       sprite.lpszClassName,L"",WS_POPUP,0,0,1,1,nullptr,nullptr,instance,nullptr);
 if(!overlay){MessageBoxW(panel,L"无法创建桌面透明图层。",title,MB_ICONERROR);return 2;}
 taskbarCreated=RegisterWindowMessageW(L"TaskbarCreated");addTray();
 RAWINPUTDEVICE mouse{1,2,RIDEV_INPUTSINK,panel};RegisterRawInputDevices(&mouse,1,sizeof(mouse));
 ShowWindow(panel,SW_SHOW);UpdateWindow(panel);fetch();
 MSG msg{};
 for(;;){
   DWORD count=frameTimer?1u:0u;
   DWORD ready=MsgWaitForMultipleObjectsEx(count,count?&frameTimer:nullptr,INFINITE,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
   if(ready==WAIT_FAILED)break;
   if(count&&ready==WAIT_OBJECT_0)pumpFrame();
   // Bounded draining prevents a high-polling-rate mouse from starving the clock.
   for(int j=0;j<64&&PeekMessageW(&msg,nullptr,0,0,PM_REMOVE);j++){
     if(msg.message==WM_QUIT)goto finished;
     TranslateMessage(&msg);DispatchMessageW(&msg);
   }
 }
finished:
 if(frameTimer)CloseHandle(frameTimer);
 volume.reset();CoUninitialize();if(single)CloseHandle(single);return 0;
}
