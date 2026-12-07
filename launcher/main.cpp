#define UNICODE
#define _UNICODE
#define NOMINMAX
#include <windows.h>
#include <shlobj.h>
#include <shellapi.h>
#include <dwmapi.h>
#include <wrl.h>
#include <WebView2.h>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
#include <algorithm>
#include <memory>
#include <cwctype>
#include <iterator>
#include <cwchar>
namespace fs=std::filesystem;
using Microsoft::WRL::ComPtr;
using Microsoft::WRL::Callback;
static constexpr wchar_t VERSION[]=L"0.5.5";
static constexpr wchar_t ORIGIN[]=L"https://astralis.local/";
static constexpr UINT TRAYMSG=WM_APP+10,SHOWMSG=WM_APP+11,DRAGMSG=WM_APP+12;
static UINT taskbarCreated=0;
static POINT dragOffset{};
static HWND win=nullptr;
static HANDLE child=nullptr,instanceMutex=nullptr;
static HMODULE loader=nullptr;
static ComPtr<ICoreWebView2Controller> controller;
static ComPtr<ICoreWebView2> web;
static fs::path home,root,local,status;
static bool smoke=false,uiReady=false,tray=true,autoUpdate=false,startup=false,trayAdded=false,quitting=false;
static bool startHidden=false,notifications=true,autoLauncher=false,suspendPending=false,suspended=false,uiVisible=false,gameRunning=false;
static bool backgroundSmoke=false,hideOnPlay=true,hiddenForGame=false;
static std::wstring lastLauncherNotice,lastGameNotice,lastAutoLauncher,language=L"ru";
static unsigned failures=0;
static int exitCode=0,limit=0;
static ULONGLONG nextPoll=0,deadline=0;
static std::wstring state=L"checking",headline=L"CONNECTING",detail=L"Initializing release channel",operation,available,notes,newsTitle,newsNotes,phase,previousState,previousHeadline,previousDetail,lastJson,lastAutoKey;
static std::wstring gameVersion,installedGame;
static long long received=0,total=0,rate=0,eta=-1,updateSize=0;
static int percent=0,previousPercent=0;
static std::wstring quote(const std::wstring& s){return L"\""+s+L"\"";}
static std::wstring widen(const std::string& s){
 if(s.empty())return {};int n=MultiByteToWideChar(CP_UTF8,0,s.data(),(int)s.size(),nullptr,0);
 std::wstring out(n,L' ');if(n)MultiByteToWideChar(CP_UTF8,0,s.data(),(int)s.size(),out.data(),n);return out;
}
static std::string narrow(const std::wstring& s){
 if(s.empty())return {};int n=WideCharToMultiByte(CP_UTF8,0,s.data(),(int)s.size(),nullptr,0,nullptr,nullptr);
 std::string out(n,' ');if(n)WideCharToMultiByte(CP_UTF8,0,s.data(),(int)s.size(),out.data(),n,nullptr,nullptr);return out;
}
static std::wstring readText(const fs::path& p){std::ifstream f(p,std::ios::binary);if(!f)return {};return widen(std::string(std::istreambuf_iterator<char>(f),{}));}
static void writeText(const fs::path& p,const std::wstring& s){std::ofstream f(p,std::ios::binary|std::ios::trunc);f<<narrow(s);}
static std::wstring utfline(std::ifstream& f){std::string s;std::getline(f,s);if(!s.empty()&&s.back()=='\r')s.pop_back();return widen(s);}
static long long integer(const std::wstring& s,long long fallback=0){try{return std::stoll(s);}catch(...){return fallback;}}
static std::wstring json(const std::wstring& s){
 std::wstring out=L"\"";for(wchar_t c:s){switch(c){case L'\\':out+=L"\\\\";break;case L'"':out+=L"\\\"";break;case L'\n':out+=L"\\n";break;case L'\r':out+=L"\\r";break;case L'\t':out+=L"\\t";break;default:if(c<32)out+=L' ';else out+=c;}}return out+L"\"";
}
static std::wstring booljson(bool v){return v?L"true":L"false";}
static bool pathExists(const fs::path& p){std::error_code e;return fs::exists(p,e);}
static void config(){
 wchar_t b[32768];GetModuleFileNameW(nullptr,b,32768);home=fs::path(b).parent_path();
 PWSTR p=nullptr;if(SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData,0,nullptr,&p))){local=fs::path(p)/L"ASTRALIS";CoTaskMemFree(p);}else local=home/L"UserData";
 if(smoke)local=fs::temp_directory_path()/(L"AstralisSmoke-"+std::to_wstring(GetCurrentProcessId()));
 fs::create_directories(local);root=local/L"Civilization";status=local/L"status.txt";
 auto saved=readText(local/L"civilization-folder.txt");if(!saved.empty()&&fs::path(saved).is_absolute())root=saved;
 hideOnPlay=!pathExists(local/L"no-hide-on-play");tray=!pathExists(local/L"close-exits");notifications=!pathExists(local/L"no-notifications");autoLauncher=pathExists(local/L"auto-launcher");language=readText(local/L"language.txt")==L"en"?L"en":L"ru";autoUpdate=pathExists(local/L"auto-update");limit=(int)std::clamp(integer(readText(local/L"download-limit.txt")),0LL,1000LL);
 HKEY key=nullptr;if(RegOpenKeyExW(HKEY_CURRENT_USER,L"Software\\Microsoft\\Windows\\CurrentVersion\\Run",0,KEY_QUERY_VALUE,&key)==ERROR_SUCCESS){startup=RegQueryValueExW(key,L"ASTRALIS",nullptr,nullptr,nullptr,nullptr)==ERROR_SUCCESS;RegCloseKey(key);}
}
static void log(const std::wstring& s){std::ofstream f(local/L"launcher.log",std::ios::binary|std::ios::app);f<<narrow(s)<<"\n";}
static void post(const std::wstring& s){if(web&&uiReady&&!suspended&&!suspendPending)web->PostWebMessageAsJson(s.c_str());}
static void toast(const std::wstring& s){post(L"{\"type\":\"toast\",\"text\":"+json(s)+L"}");}
static void sync(){
 if(!uiReady||!web||suspended||suspendPending)return;
 std::wstring j=L"{\"version\":"+json(VERSION)+L",\"state\":"+json(state)+L",\"headline\":"+json(headline)+L",\"detail\":"+json(detail)+L",\"operation\":"+json(operation)+L",\"available\":"+json(available)+L",\"updateNotes\":"+json(notes)+L",\"newsTitle\":"+json(newsTitle)+L",\"newsNotes\":"+json(newsNotes)+L",\"phase\":"+json(phase)+L",\"root\":"+json(root.wstring())+L",\"busy\":"+booljson(child!=nullptr)+L",\"startup\":"+booljson(startup)+L",\"tray\":"+booljson(tray)+L",\"auto\":"+booljson(autoUpdate)+L",\"limit\":"+std::to_wstring(limit)+L",\"percent\":"+std::to_wstring(percent)+L",\"received\":"+std::to_wstring(received)+L",\"total\":"+std::to_wstring(total)+L",\"rate\":"+std::to_wstring(rate)+L",\"eta\":"+std::to_wstring(eta)+L",\"updateSize\":"+std::to_wstring(updateSize)+L",\"notifications\":"+booljson(notifications)+L",\"autoLauncher\":"+booljson(autoLauncher)+L",\"hideOnPlay\":"+booljson(hideOnPlay)+L",\"gameRunning\":"+booljson(gameRunning)+L",\"visible\":"+booljson(uiVisible)+L",\"gameVersion\":"+json(gameVersion)+L",\"installedGame\":"+json(installedGame)+L",\"nextCheck\":"+std::to_wstring(nextPoll>GetTickCount64()?(nextPoll-GetTickCount64())/1000:0)+L"}";
 if(j!=lastJson){lastJson=j;post(j);}
}
static void error(const std::wstring& s){state=L"error";headline=L"OPERATION FAILED";detail=s;percent=0;log(s);sync();}
static std::wstring psPath(){wchar_t b[MAX_PATH];GetSystemDirectoryW(b,MAX_PATH);return (fs::path(b)/L"WindowsPowerShell"/L"v1.0"/L"powershell.exe").wstring();}
static HANDLE spawn(const std::wstring& exe,std::wstring args,DWORD flags=CREATE_NO_WINDOW){
 STARTUPINFOW si{};si.cb=sizeof(si);PROCESS_INFORMATION pi{};std::wstring cmd=quote(exe)+L" "+args;
 if(!CreateProcessW(exe.c_str(),cmd.data(),nullptr,nullptr,FALSE,flags,nullptr,home.c_str(),&si,&pi))return nullptr;
 CloseHandle(pi.hThread);return pi.hProcess;
}
static void start(const wchar_t* mode){
 if(child||quitting)return;
 if((std::wstring(mode)==L"Install"||std::wstring(mode)==L"Play"||std::wstring(mode)==L"LauncherInstall")&&gameRunning){toast(L"Close the game before this operation.");return;}
 std::error_code ec;fs::remove(status,ec);operation=mode;previousState=state;previousHeadline=headline;previousDetail=detail;previousPercent=percent;
 if(operation!=L"Poll"){state=L"busy";headline=L"CONNECTING";detail=L"Contacting GitHub...";percent=0;received=total=rate=0;eta=-1;phase=L"connect";}
 auto args=L"-NoLogo -NoProfile -NonInteractive -ExecutionPolicy Bypass -File "+quote((home/L"updater.ps1").wstring())+L" -Mode "+mode+L" -Root "+quote(root.wstring())+L" -Status "+quote(status.wstring())+L" -LauncherVersion "+VERSION+L" -LimitMB "+std::to_wstring(limit)+L" -Language "+language;
 child=spawn(psPath(),args);
 if(!child){error(L"Cannot start update service.");nextPoll=GetTickCount64()+60000;}
 sync();
}
static void setFlag(const wchar_t* name,bool val){std::error_code e;if(val)writeText(local/name,L"1");else fs::remove(local/name,e);}
static void setStartup(bool on){
 HKEY key=nullptr;LSTATUS r=RegCreateKeyExW(HKEY_CURRENT_USER,L"Software\\Microsoft\\Windows\\CurrentVersion\\Run",0,nullptr,0,KEY_SET_VALUE,nullptr,&key,nullptr);
 if(r==ERROR_SUCCESS){if(on){auto value=quote((home/L"ASTRALIS_Launcher.exe").wstring())+L" --tray";r=RegSetValueExW(key,L"ASTRALIS",0,REG_SZ,(const BYTE*)value.c_str(),(DWORD)((value.size()+1)*sizeof(wchar_t)));}else{r=RegDeleteValueW(key,L"ASTRALIS");if(r==ERROR_FILE_NOT_FOUND)r=ERROR_SUCCESS;}RegCloseKey(key);}
 if(r==ERROR_SUCCESS)startup=on;else toast(L"Could not change Windows startup setting.");sync();
}
static std::wstring tr(const wchar_t* ru,const wchar_t* en){return language==L"ru"?ru:en;}
static void visibility(bool show){
 uiVisible=show;
 if(!controller||!web)return;
 controller->put_IsVisible(show?TRUE:FALSE);
 ComPtr<ICoreWebView2_3> w3;
 if(SUCCEEDED(web.As(&w3))){
  if(show){w3->Resume();suspended=false;lastJson.clear();sync();}
  else if(uiReady&&!suspended&&!suspendPending){
   suspendPending=true;
   auto r=w3->TrySuspend(Callback<ICoreWebView2TrySuspendCompletedHandler>([](HRESULT hr,BOOL ok)->HRESULT{
    suspendPending=false;suspended=SUCCEEDED(hr)&&ok;
    if(uiVisible){ComPtr<ICoreWebView2_3> w;if(web&&SUCCEEDED(web.As(&w)))w->Resume();suspended=false;lastJson.clear();sync();}
    if(backgroundSmoke&&!uiVisible){exitCode=suspended?0:22;DestroyWindow(win);}
    return S_OK;
   }).Get());
   if(FAILED(r)){suspendPending=false;if(backgroundSmoke){exitCode=22;DestroyWindow(win);}}
  }
 }
}
static void showWindow(){hiddenForGame=false;ShowWindow(win,SW_RESTORE);SetForegroundWindow(win);visibility(true);}
static void trayIcon(bool add){
 NOTIFYICONDATAW n{};n.cbSize=sizeof(n);n.hWnd=win;n.uID=1;
 if(add&&!trayAdded){n.uFlags=NIF_MESSAGE|NIF_ICON|NIF_TIP;n.uCallbackMessage=TRAYMSG;n.hIcon=LoadIconW(nullptr,IDI_APPLICATION);wcscpy_s(n.szTip,L"ASTRALIS Launcher");trayAdded=Shell_NotifyIconW(NIM_ADD,&n)!=FALSE;}
 if(!add&&trayAdded){Shell_NotifyIconW(NIM_DELETE,&n);trayAdded=false;}
}
static void hideToTray(){
 KillTimer(win,2);trayIcon(true);
 if(!trayAdded){log(L"Tray registration failed; minimized instead.");ShowWindow(win,SW_MINIMIZE);visibility(false);return;}
 ShowWindow(win,SW_HIDE);visibility(false);
}
static void balloon(const std::wstring& title,const std::wstring& message){
 if(!notifications||smoke)return;
 trayIcon(true);if(!trayAdded)return;
 NOTIFYICONDATAW n{};n.cbSize=sizeof(n);n.hWnd=win;n.uID=1;n.uFlags=NIF_INFO;n.dwInfoFlags=NIIF_INFO;
 wcsncpy_s(n.szInfoTitle,title.c_str(),_TRUNCATE);wcsncpy_s(n.szInfo,message.c_str(),_TRUNCATE);
 Shell_NotifyIconW(NIM_MODIFY,&n);
}
static void notifyUpdate(){
 FLASHWINFO fi{sizeof(fi),win,FLASHW_TRAY,3,0};if(uiVisible)FlashWindowEx(&fi);
 balloon(L"ASTRALIS",tr(L"Доступно обновление лаунчера ",L"Launcher update available ")+available);
}
static bool isGameRunning(){
 auto data=readText(root/L"running.pid");auto pid=integer(data);
 if(pid<=0||pid>0xffffffffLL)return false;
 HANDLE h=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,(DWORD)pid);
 if(!h)return false;wchar_t path[32768];DWORD len=32768;bool running=false;
 if(WaitForSingleObject(h,0)==WAIT_TIMEOUT&&QueryFullProcessImageNameW(h,0,path,&len)){
  auto expected=(root/L"versions").wstring()+L"\\";
  running=_wcsnicmp(path,expected.c_str(),expected.size())==0;
 }CloseHandle(h);return running;
}
static void silentUpgrade(const fs::path& installer){
 // The updater only emits this state after a pinned release digest and size check.
 if(installer.parent_path()!=local||installer.extension()!=L".exe"||installer.filename().wstring().rfind(L"launcher-",0)!=0){error(L"Invalid verified installer path.");return;}
 try{
  auto dir=local/(L"apply-"+std::to_wstring(GetCurrentProcessId()));fs::create_directories(dir);
  auto helper=dir/L"apply-update.ps1";fs::copy_file(home/L"apply-update.ps1",helper,fs::copy_options::overwrite_existing);
  auto args=L"-NoLogo -NoProfile -NonInteractive -ExecutionPolicy Bypass -File "+quote(helper.wstring())+L" -Installer "+quote(installer.wstring())+L" -InstallDirectory "+quote(home.wstring())+L" -WaitPid "+std::to_wstring(GetCurrentProcessId())+L" -LogDirectory "+quote(local.wstring())+L" -ExpectedVersion "+quote(available)+(uiVisible?L"":L" -StartInTray");
  HANDLE h=spawn(psPath(),args,CREATE_NO_WINDOW|CREATE_NEW_PROCESS_GROUP);
  if(!h){error(L"Unable to start silent installer.");return;}CloseHandle(h);
  quitting=true;DestroyWindow(win);
 }catch(...){error(L"Unable to prepare launcher update.");}
}
static void refresh(){
 if(!child)return;
 auto oldAvailable=available;
 std::ifstream f(status,std::ios::binary);
 if(f){
  auto s=utfline(f),pc=utfline(f),h=utfline(f),d=utfline(f),av=utfline(f),nt=utfline(f),ns=utfline(f),un=utfline(f),us=utfline(f),rb=utfline(f),tb=utfline(f),rt=utfline(f),et=utfline(f),ph=utfline(f),gv=utfline(f),iv=utfline(f);
  if(!s.empty()&&!h.empty()){
   if(gv!=L"?")gameVersion=gv;if(iv!=L"?")installedGame=iv;
   if(av!=L"?"){available=av;notes=un;updateSize=integer(us);}
   if(!nt.empty()){newsTitle=nt;newsNotes=ns;}
   if(!(operation==L"Poll"&&s==L"busy")){state=s;headline=h;detail=d;percent=(int)std::clamp(integer(pc),0LL,100LL);received=integer(rb);total=integer(tb);rate=integer(rt);eta=integer(et,-1);phase=ph;}
  }
  f.close();
 }
 if(!available.empty()&&available!=lastLauncherNotice&&operation!=L"LauncherInstall"){lastLauncherNotice=available;notifyUpdate();}
 if(WaitForSingleObject(child,0)==WAIT_OBJECT_0){
  DWORD code=0;GetExitCodeProcess(child,&code);CloseHandle(child);child=nullptr;failures=code==0?0:std::min(5u,failures+1);nextPoll=GetTickCount64()+60000ULL*(1ULL<<std::min(3u,failures));gameRunning=isGameRunning();
  if(hiddenForGame&&!gameRunning)showWindow();
  if(operation==L"Poll"&&code!=0){state=previousState;headline=previousHeadline;detail=previousDetail;percent=previousPercent;}
  else if(state==L"busy"||state==L"checking"||(code!=0&&state!=L"error"))error(L"Update service stopped. Check again.");
  if(state==L"launcher_restart"&&code==0&&operation==L"LauncherInstall"){sync();silentUpgrade(fs::path(detail));return;}
  if(code==0&&operation==L"Play"&&gameRunning&&hideOnPlay&&uiVisible){hiddenForGame=true;hideToTray();}
  if(code==0&&operation==L"Install")balloon(L"ASTRALIS",tr(L"Игра обновлена и готова к запуску.",L"Game update installed."));
  if(code!=0&&(operation==L"Install"||operation==L"LauncherInstall"))balloon(L"ASTRALIS",tr(L"Не удалось обновить. Откройте клиент для подробностей.",L"Update failed. Open the client for details."));
  if((state==L"update"||state==L"install")&&lastGameNotice!=detail){lastGameNotice=detail;balloon(L"ASTRALIS",tr(L"Доступна новая версия игры.",L"A new game version is available."));}
  if(code==0&&!gameRunning&&autoLauncher&&!available.empty()&&available!=lastAutoLauncher&&lastAutoLauncher!=L"blocked"&&operation!=L"LauncherInstall"){lastAutoLauncher=available;start(L"LauncherInstall");return;}
  if(autoUpdate&&!gameRunning&&state==L"update"&&operation!=L"Install"&&lastAutoKey!=detail){lastAutoKey=detail;start(L"Install");return;}
 }
 sync();
}
static void openFolder(const fs::path& p){std::error_code e;fs::create_directories(p,e);ShellExecuteW(win,L"open",p.c_str(),nullptr,nullptr,SW_SHOWNORMAL);}
static void chooseFolder(){
 if(child)return;IFileDialog* dlg=nullptr;if(FAILED(CoCreateInstance(CLSID_FileOpenDialog,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&dlg))))return;
 DWORD opt=0;dlg->GetOptions(&opt);dlg->SetOptions(opt|FOS_PICKFOLDERS|FOS_FORCEFILESYSTEM);dlg->SetTitle(L"Select parent folder for ASTRALIS game");
 if(SUCCEEDED(dlg->Show(win))){IShellItem* item=nullptr;if(SUCCEEDED(dlg->GetResult(&item))){PWSTR p=nullptr;if(SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH,&p))){root=fs::path(p)/L"ASTRALIS_Civilization";CoTaskMemFree(p);writeText(local/L"civilization-folder.txt",root.wstring());start(L"Check");}item->Release();}}dlg->Release();sync();
}
static void clearCache(){
 if(child)return;std::error_code ec;for(const auto& item:fs::directory_iterator(local,ec)){auto n=item.path().filename().wstring();if(item.is_regular_file(ec)&&(n.rfind(L"launcher-",0)==0)&&(item.path().extension()==L".exe"||item.path().extension()==L".part"))fs::remove(item.path(),ec);}toast(L"Download cache cleared.");
}
static void closeRequest(){
 if(backgroundSmoke){ShowWindow(win,SW_HIDE);visibility(false);return;}
 if(tray){hiddenForGame=false;hideToTray();return;}
 if(child&&operation!=L"Poll"){toast(L"An update is in progress. Please finish it before closing.");return;}
 quitting=true;DestroyWindow(win);
}
static void handle(const std::wstring& msg){
 if(msg==L"ui-ready"){uiReady=true;if(smoke){if(backgroundSmoke){PostMessageW(win,WM_CLOSE,0,0);}else{exitCode=0;DestroyWindow(win);}}else{if(startHidden)hideToTray();sync();auto result=readText(local/L"update-result.txt");if(!result.empty()){std::error_code e;fs::remove(local/L"update-result.txt",e);auto message=result==L"success"?tr(L"Лаунчер обновлён.",L"Launcher updated."):tr(L"Ошибка обновления. Подробности в журнале.",L"Update failed. See log.");toast(message);balloon(L"ASTRALIS",message);if(result!=L"success")lastAutoLauncher=L"blocked";}start(L"Check");}return;}
 if(msg==L"ui-error"){if(smoke){exitCode=13;DestroyWindow(win);}else error(L"Background resources are missing.");return;}
 if(smoke)return;
 if(msg==L"drag"){PostMessageW(win,DRAGMSG,0,0);}
 else if(msg==L"minimize")ShowWindow(win,SW_MINIMIZE);
 else if(msg==L"close")PostMessageW(win,WM_CLOSE,0,0);
 else if(msg==L"check")start(L"Check");
 else if(msg==L"game"){if(state==L"ready")start(L"Play");else if(state==L"install"||state==L"update")start(L"Install");else if(state==L"error")start(L"Check");}
 else if(msg==L"launcher"&&!available.empty())start(L"LauncherInstall");
 else if(msg==L"choose"){if(!gameRunning)chooseFolder();}
 else if(msg==L"hideOnPlay:0"||msg==L"hideOnPlay:1"){hideOnPlay=msg.back()==L'1';setFlag(L"no-hide-on-play",!hideOnPlay);sync();}
 else if(msg==L"open")openFolder(root);
 else if(msg==L"repair"&&(state==L"ready"||state==L"update"||state==L"install"))start(L"Install");
 else if(msg==L"logs")openFolder(local);
 else if(msg==L"cache")clearCache();
 else if(msg==L"releases")ShellExecuteW(win,L"open",L"https://github.com/IstikFramer/ASTRALIS/releases",nullptr,nullptr,SW_SHOWNORMAL);
 else if(msg==L"startup:0"||msg==L"startup:1")setStartup(msg.back()==L'1');
 else if(msg==L"tray:0"||msg==L"tray:1"){tray=msg.back()==L'1';setFlag(L"close-exits",!tray);if(!tray)trayIcon(false);sync();}
 else if(msg==L"notifications:0"||msg==L"notifications:1"){notifications=msg.back()==L'1';setFlag(L"no-notifications",!notifications);sync();}
 else if(msg==L"autoLauncher:0"||msg==L"autoLauncher:1"){autoLauncher=msg.back()==L'1';setFlag(L"auto-launcher",autoLauncher);lastAutoLauncher.clear();sync();}
 else if(msg==L"language:ru"||msg==L"language:en"){language=msg.substr(9);writeText(local/L"language.txt",language);}
 else if(msg==L"auto:0"||msg==L"auto:1"){autoUpdate=msg.back()==L'1';setFlag(L"auto-update",autoUpdate);sync();}
 else if(msg.rfind(L"limit:",0)==0){limit=(int)std::clamp(integer(msg.substr(6)),0LL,1000LL);writeText(local/L"download-limit.txt",std::to_wstring(limit));sync();}
}
static bool allowed(const wchar_t* uri){return uri&&std::wstring(uri).rfind(ORIGIN,0)==0;}
static void bounds(){if(controller&&win){RECT r{};GetClientRect(win,&r);controller->put_Bounds(r);visibility(IsWindowVisible(win)&&!IsIconic(win));}}
static void initFail(const wchar_t* s,int code){
 exitCode=code;log(s);if(!smoke)MessageBoxW(win,s,L"ASTRALIS",MB_ICONERROR);DestroyWindow(win);
}
static void webInit(){
 loader=LoadLibraryW((home/L"WebView2Loader.dll").c_str());
 if(!loader){initFail(L"WebView2 loader missing. Repair the installation.",10);return;}
 using CreateFn=HRESULT(STDAPICALLTYPE*)(PCWSTR,PCWSTR,ICoreWebView2EnvironmentOptions*,ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler*);
 auto create=(CreateFn)GetProcAddress(loader,"CreateCoreWebView2EnvironmentWithOptions");if(!create){initFail(L"WebView2 loader invalid.",10);return;}
 auto hr=create(nullptr,(local/L"webview").c_str(),nullptr,Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
 [](HRESULT hr,ICoreWebView2Environment* env)->HRESULT{
  if(FAILED(hr)||!env){initFail(L"Microsoft Edge WebView2 Runtime is required. Install it from Microsoft and restart ASTRALIS.",11);return S_OK;}
  auto r=env->CreateCoreWebView2Controller(win,Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
  [](HRESULT hr,ICoreWebView2Controller* ctl)->HRESULT{
   if(FAILED(hr)||!ctl){initFail(L"Cannot initialize WebView2 controller.",11);return S_OK;}
   controller=ctl;controller->get_CoreWebView2(web.ReleaseAndGetAddressOf());if(!web){initFail(L"Cannot initialize WebView2.",11);return S_OK;}
   ComPtr<ICoreWebView2Settings> settings;web->get_Settings(settings.ReleaseAndGetAddressOf());
   if(settings){settings->put_AreDefaultContextMenusEnabled(FALSE);settings->put_AreDevToolsEnabled(FALSE);settings->put_IsStatusBarEnabled(FALSE);settings->put_AreHostObjectsAllowed(FALSE);settings->put_IsZoomControlEnabled(FALSE);}
   ComPtr<ICoreWebView2_3> web3;if(FAILED(web.As(&web3))||FAILED(web3->SetVirtualHostNameToFolderMapping(L"astralis.local",(home/L"ui").c_str(),COREWEBVIEW2_HOST_RESOURCE_ACCESS_KIND_DENY))){initFail(L"Local UI mapping failed.",12);return S_OK;}
   EventRegistrationToken tok{};
   web->add_NavigationStarting(Callback<ICoreWebView2NavigationStartingEventHandler>([](ICoreWebView2*,ICoreWebView2NavigationStartingEventArgs* a)->HRESULT{LPWSTR u=nullptr;if(SUCCEEDED(a->get_Uri(&u))){if(!allowed(u))a->put_Cancel(TRUE);CoTaskMemFree(u);}return S_OK;}).Get(),&tok);
   web->add_NewWindowRequested(Callback<ICoreWebView2NewWindowRequestedEventHandler>([](ICoreWebView2*,ICoreWebView2NewWindowRequestedEventArgs* a)->HRESULT{a->put_Handled(TRUE);return S_OK;}).Get(),&tok);
   web->add_WebMessageReceived(Callback<ICoreWebView2WebMessageReceivedEventHandler>([](ICoreWebView2*,ICoreWebView2WebMessageReceivedEventArgs* a)->HRESULT{LPWSTR origin=nullptr;LPWSTR value=nullptr;if(SUCCEEDED(a->get_Source(&origin))&&allowed(origin)&&SUCCEEDED(a->TryGetWebMessageAsString(&value))&&value){handle(value);}CoTaskMemFree(origin);CoTaskMemFree(value);return S_OK;}).Get(),&tok);
   bounds();web->Navigate(L"https://astralis.local/index.html");return S_OK;
  }).Get());if(FAILED(r))initFail(L"Cannot create WebView2 controller.",11);return S_OK;
 }).Get());if(FAILED(hr))initFail(L"Cannot start WebView2 Runtime.",11);
}
static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM wp,LPARAM lp){
 if(taskbarCreated&&m==taskbarCreated){trayAdded=false;if(tray||!uiVisible)trayIcon(true);return 0;}
 switch(m){
 case SHOWMSG:showWindow();return 0;
 case DRAGMSG:{POINT pt;RECT r;if((GetAsyncKeyState(VK_LBUTTON)&0x8000)&&GetCursorPos(&pt)&&GetWindowRect(h,&r)){dragOffset={pt.x-r.left,pt.y-r.top};SetTimer(h,2,16,nullptr);}return 0;}
 case WM_ERASEBKGND:return 1;
 case WM_PAINT:{PAINTSTRUCT p;HDC dc=BeginPaint(h,&p);HBRUSH b=CreateSolidBrush(RGB(22,31,37));FillRect(dc,&p.rcPaint,b);DeleteObject(b);EndPaint(h,&p);return 0;}
 case WM_SIZE:bounds();return 0;
 case WM_SHOWWINDOW:bounds();break;
 case WM_TIMER:
  if(wp==2){if(!(GetAsyncKeyState(VK_LBUTTON)&0x8000)||!IsWindowVisible(h)){KillTimer(h,2);return 0;}POINT pt;if(GetCursorPos(&pt)){SetWindowPos(h,nullptr,pt.x-dragOffset.x,pt.y-dragOffset.y,0,0,SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE);}return 0;}
  if(!uiReady&&GetTickCount64()>deadline){initFail(L"Launcher interface did not initialize.",14);return 0;}
  if(!smoke&&uiReady){refresh();if(!IsWindow(h))return 0;static ULONGLONG gameCheck=0;if(GetTickCount64()>=gameCheck){gameCheck=GetTickCount64()+2000;bool old=gameRunning;gameRunning=isGameRunning();if(old&&!gameRunning){nextPoll=GetTickCount64();if(hiddenForGame){hiddenForGame=false;showWindow();}}}if(!child&&GetTickCount64()>=nextPoll){nextPoll=GetTickCount64()+60000;start(L"Poll");}sync();}return 0;
 case TRAYMSG:if(lp==WM_LBUTTONUP||lp==WM_LBUTTONDBLCLK||lp==NIN_BALLOONUSERCLICK){showWindow();return 0;}if(lp==WM_RBUTTONUP){POINT p;GetCursorPos(&p);HMENU menu=CreatePopupMenu();AppendMenuW(menu,MF_STRING,1,tr(L"Открыть ASTRALIS",L"Open ASTRALIS").c_str());AppendMenuW(menu,MF_STRING,3,tr(L"Проверить обновления",L"Check updates").c_str());AppendMenuW(menu,MF_STRING,2,tr(L"Выход",L"Exit").c_str());SetForegroundWindow(h);int cmd=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_RIGHTBUTTON,p.x,p.y,0,h,nullptr);DestroyMenu(menu);if(cmd==1)showWindow();if(cmd==3)start(L"Check");if(cmd==2){if(!child||operation==L"Poll"){quitting=true;DestroyWindow(h);}else showWindow();}return 0;}break;
 case WM_CLOSE:closeRequest();return 0;
 case WM_DESTROY:KillTimer(h,1);KillTimer(h,2);trayIcon(false);PostQuitMessage(exitCode);return 0;
 }
 return DefWindowProcW(h,m,wp,lp);
}
int WINAPI wWinMain(HINSTANCE inst,HINSTANCE,PWSTR cmd,int){
 auto command=std::wstring(cmd);backgroundSmoke=command.find(L"--background-smoke")!=std::wstring::npos;smoke=backgroundSmoke||command.find(L"--smoke-test")!=std::wstring::npos;startHidden=command.find(L"--tray")!=std::wstring::npos;taskbarCreated=RegisterWindowMessageW(L"TaskbarCreated");
 CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);SetProcessDPIAware();
 try{
  config();if(!pathExists(home/L"ui"/L"index.html")||!pathExists(home/L"updater.ps1")||!pathExists(home/L"apply-update.ps1")){CoUninitialize();return 3;}
  if(!smoke){instanceMutex=CreateMutexW(nullptr,TRUE,L"Local\\ASTRALIS_Launcher_v1");if(GetLastError()==ERROR_ALREADY_EXISTS){HWND other=FindWindowW(L"AstralisLauncher3",nullptr);if(other&&!startHidden){PostMessageW(other,SHOWMSG,0,0);}if(instanceMutex)CloseHandle(instanceMutex);CoUninitialize();return 0;}}
  WNDCLASSW wc{};wc.hInstance=inst;wc.lpfnWndProc=proc;wc.lpszClassName=L"AstralisLauncher3";wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);RegisterClassW(&wc);
  RECT work{};SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0);int width=std::min(1240,(int)(work.right-work.left-32)),height=width*700/1240;if(height>work.bottom-work.top-32){height=work.bottom-work.top-32;width=height*1240/700;}
  win=CreateWindowExW(0,wc.lpszClassName,L"ASTRALIS Launcher",WS_POPUP|WS_MINIMIZEBOX|WS_SYSMENU,work.left+(work.right-work.left-width)/2,work.top+(work.bottom-work.top-height)/2,width,height,nullptr,nullptr,inst,nullptr);
  if(!win){exitCode=5;}else{
   int corner=2;DwmSetWindowAttribute(win,33,&corner,sizeof(corner));
   if(!smoke&&!startHidden)ShowWindow(win,SW_SHOW);deadline=GetTickCount64()+45000;nextPoll=GetTickCount64()+60000;SetTimer(win,1,250,nullptr);webInit();
   MSG msg{};while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}
  }
 }catch(const std::exception&){exitCode=6;if(!smoke)MessageBoxW(nullptr,L"Cannot initialize ASTRALIS.",L"ASTRALIS",MB_ICONERROR);}
 if(controller)controller->Close();web.Reset();controller.Reset();if(child)CloseHandle(child);if(instanceMutex)CloseHandle(instanceMutex);CoUninitialize();if(smoke){std::error_code ec;fs::remove_all(local,ec);}return exitCode;
}
