#define UNICODE
#define _UNICODE
#define NOMINMAX
#include <windows.h>
#include <gdiplus.h>
#include <shlobj.h>
#include <shellapi.h>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
#include <cmath>
#include <algorithm>
#include <memory>
using namespace Gdiplus;
namespace fs=std::filesystem;
static HWND win;
static ULONG_PTR token;
static std::unique_ptr<Image> hero;
static std::unique_ptr<Bitmap> frame;
static std::wstring launcherAvailable, operation, beforeState, beforeHeadline, beforeDetail;
static int beforePercent=0;
static ULONGLONG nextPoll=0;
static float mouseX=600,mouseY=350,panX=0,panY=0;
static bool reducedMotion=false;
static fs::path home,root,local,status;
static HANDLE child=nullptr;
static std::wstring state=L"checking",headline=L"CONNECTING",detail=L"Initializing release channel";
static int percent=0, hover=-1;
static bool settings=false;
static float elapsed=0;
static constexpr int W=1200,H=700;
static constexpr wchar_t VERSION[]=L"0.2.1";
static std::wstring quote(const std::wstring& s){return L"\""+s+L"\"";}
static std::wstring widen(const std::string& s){
 if(s.empty()) return {};
 int n=MultiByteToWideChar(CP_UTF8,0,s.data(),(int)s.size(),nullptr,0);
 std::wstring w(n,L' ');if(n)MultiByteToWideChar(CP_UTF8,0,s.data(),(int)s.size(),w.data(),n);
 return w;
}
static std::wstring utfline(std::ifstream& f){std::string x;std::getline(f,x);if(!x.empty()&&x.back()=='\r')x.pop_back();return widen(x);}
static void config(){
 wchar_t b[32768];GetModuleFileNameW(nullptr,b,32768);home=fs::path(b).parent_path();
 PWSTR p=nullptr;if(SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData,0,nullptr,&p))){local=fs::path(p)/L"ASTRALIS";CoTaskMemFree(p);}else local=home/L"UserData";
 fs::create_directories(local);root=local/L"Game";status=local/L"status.txt";
 reducedMotion=fs::exists(local/L"reduce-motion");
}
static void setError(const std::wstring& text){state=L"error";headline=L"OPERATION FAILED";detail=text;percent=0;}
static void start(const wchar_t* mode){
 if(child)return;
 std::error_code ec;fs::remove(status,ec);
 operation=mode;beforeState=state;beforeHeadline=headline;beforeDetail=detail;beforePercent=percent;
 if(operation!=L"Poll"){state=L"busy";headline=L"CONNECTING";detail=L"Contacting GitHub release channel...";percent=0;}
 wchar_t sys[MAX_PATH];GetSystemDirectoryW(sys,MAX_PATH);
 auto ps=fs::path(sys)/L"WindowsPowerShell"/L"v1.0"/L"powershell.exe";
 std::wstring cmd=quote(ps.wstring())+L" -NoLogo -NoProfile -NonInteractive -ExecutionPolicy Bypass -File "+quote((home/L"updater.ps1").wstring())+L" -Mode "+mode+L" -Root "+quote(root.wstring())+L" -Status "+quote(status.wstring())+L" -LauncherVersion "+VERSION;
 STARTUPINFOW si{};si.cb=sizeof(si);PROCESS_INFORMATION pi{};
 if(!CreateProcessW(ps.c_str(),cmd.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,home.c_str(),&si,&pi)){setError(L"Cannot start update service.");return;}
 CloseHandle(pi.hThread);child=pi.hProcess;
}
static void refresh(){
 if(!child)return;
 std::ifstream in(status,std::ios::binary);
 if(in){
  auto s=utfline(in),pc=utfline(in),h=utfline(in),d=utfline(in),lv=utfline(in);
  if(!s.empty()&&!h.empty()){
   if(lv!=L"?")launcherAvailable=lv;
   if(!(operation==L"Poll"&&s==L"busy")){state=s;headline=h;detail=d;try{percent=std::clamp(std::stoi(pc),0,100);}catch(...){}}
  }
  in.close();
 }
 if(WaitForSingleObject(child,0)==WAIT_OBJECT_0){
  DWORD code=0;GetExitCodeProcess(child,&code);CloseHandle(child);child=nullptr;
  nextPoll=GetTickCount64()+60000;
  if(operation==L"Poll"&&code!=0){state=beforeState;headline=beforeHeadline;detail=beforeDetail;percent=beforePercent;}
  else if(state==L"busy"||state==L"checking"||(code!=0&&state!=L"error"))setError(L"Update service stopped. Check again.");
  if((state==L"update"||state==L"install")&&(beforeState!=state||beforeDetail!=detail)){FLASHWINFO fi{sizeof(fi),win,FLASHW_TRAY,3,0};FlashWindowEx(&fi);}
  if(state==L"launcher_restart"&&code==0){
   auto path=fs::path(detail);
   auto rc=(INT_PTR)ShellExecuteW(win,L"open",path.c_str(),nullptr,path.parent_path().c_str(),SW_SHOWNORMAL);
   if(rc>32){DestroyWindow(win);return;}setError(L"Could not open the verified launcher installer.");
  }
 }
}
static void chooseFolder(){
 if(child)return;
 IFileDialog* dlg=nullptr;
 if(FAILED(CoCreateInstance(CLSID_FileOpenDialog,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&dlg))))return;
 DWORD options=0;dlg->GetOptions(&options);dlg->SetOptions(options|FOS_PICKFOLDERS|FOS_FORCEFILESYSTEM);
 dlg->SetTitle(L"Select parent folder for ASTRALIS game");
 if(SUCCEEDED(dlg->Show(win))){
  IShellItem* item=nullptr;
  if(SUCCEEDED(dlg->GetResult(&item))){
   PWSTR p=nullptr;
   if(SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH,&p))){
    root=fs::path(p)/L"ASTRALIS_Game";CoTaskMemFree(p);
    // Store UTF-8 so non-ASCII Windows profiles work.
    std::wstring s=root.wstring();int n=WideCharToMultiByte(CP_UTF8,0,s.data(),(int)s.size(),nullptr,0,nullptr,nullptr);
    std::string u(n,' ');WideCharToMultiByte(CP_UTF8,0,s.data(),(int)s.size(),u.data(),n,nullptr,nullptr);
    std::ofstream out(local/L"folder.txt",std::ios::binary|std::ios::trunc);out<<u;out.close();
    settings=false;start(L"Check");
   }item->Release();
  }
 }dlg->Release();
}
static void rect(Graphics& g,Color c,float x,float y,float w,float h){SolidBrush b(c);g.FillRectangle(&b,x,y,w,h);}
static void line(Graphics& g,Color c,float width,float x,float y,float x2,float y2){Pen p(c,width);g.DrawLine(&p,x,y,x2,y2);}
static void text(Graphics& g,const std::wstring& s,float x,float y,float size,Color c,int style=FontStyleRegular,float width=1000){
 FontFamily family(L"Segoe UI");Font f(&family,size,style,UnitPixel);SolidBrush b(c);StringFormat fmt;fmt.SetTrimming(StringTrimmingEllipsisCharacter);fmt.SetFormatFlags(StringFormatFlagsNoWrap);
 g.DrawString(s.c_str(),(INT)s.size(),&f,RectF(x,y,width,size*1.65f),&fmt,&b);
}
static const Color ivory(255,244,246,236),muted(255,174,193,192),accent(255,220,237,157),dark(255,16,30,34);
static void centered(Graphics& g,const std::wstring& s,float x,float y,float w,float h,float size,Color c,int style=FontStyleRegular){
 FontFamily family(L"Segoe UI");Font f(&family,size,style,UnitPixel);SolidBrush b(c);StringFormat fmt;fmt.SetAlignment(StringAlignmentCenter);fmt.SetLineAlignment(StringAlignmentCenter);fmt.SetTrimming(StringTrimmingEllipsisCharacter);fmt.SetFormatFlags(StringFormatFlagsNoWrap);
 g.DrawString(s.c_str(),(INT)s.size(),&f,RectF(x,y,w,h),&fmt,&b);
}
static void button(Graphics& g,int id,float x,float y,float w,float h,const std::wstring& label,bool main=false,bool enabled=true){
 bool on=hover==id&&enabled;
 Color c=main?(enabled?(on?Color(255,239,250,192):accent):Color(255,53,70,72)):(on?Color(145,91,117,118):Color(55,158,183,181));
 rect(g,c,x,y,w,h);if(!main){Pen p(Color(110,197,221,216),1);g.DrawRectangle(&p,x+.5f,y+.5f,w-1,h-1);}
 centered(g,label,x+3,y,w-6,h,main?20.f:13.f,main&&enabled?dark:enabled?ivory:muted,FontStyleBold);
}
static void scene(Graphics& g){
 g.SetSmoothingMode(SmoothingModeAntiAlias);g.SetInterpolationMode(InterpolationModeHighQualityBicubic);g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
 g.Clear(Color(255,20,37,44));float t=reducedMotion?0:elapsed;
 if(hero&&hero->GetLastStatus()==Ok){float z=1.055f+.009f*std::sin(t*.19f),ox=-W*(z-1)*.5f+panX,oy=-H*(z-1)*.5f+panY;g.DrawImage(hero.get(),RectF(ox,oy,W*z,H*z));}
 if(!reducedMotion){
  for(int j=0;j<35;j++){float x=std::fmod(j*137.9f+t*(4+j%5),1210.f),y=std::fmod(j*83.4f+t*(1+j%3),560.f)+64;BYTE a=(BYTE)(20+23*(1+std::sin(t*.85f+j)));SolidBrush b(Color(a,255,247,205));g.FillEllipse(&b,x,y,1.2f+(j%3)*.65f,1.2f+(j%3)*.65f);}
 }
 LinearGradientBrush left(PointF(0,0),PointF(690,0),Color(205,11,26,34),Color(0,11,26,34));g.FillRectangle(&left,0,0,690,590);
 LinearGradientBrush top(PointF(0,0),PointF(0,100),Color(205,12,25,32),Color(0,12,25,32));g.FillRectangle(&top,0,0,1200,100);
 LinearGradientBrush low(PointF(0,435),PointF(0,586),Color(0,12,24,29),Color(220,12,24,29));g.FillRectangle(&low,0,435,1200,151);
 PointF diamond[]={{34,34},{46,22},{58,34},{46,46}};Pen pen(accent,1.8f);g.DrawPolygon(&pen,diamond,4);line(g,accent,1.6f,46,26,46,42);
 text(g,L"A S T R A L I S",72,19,24,ivory,FontStyleBold,300);
 text(g,L"LAUNCHER",310,28,11,muted,FontStyleRegular,100);
 button(g,1,996,18,102,34,L"SETTINGS");button(g,2,1107,18,36,34,L"–");button(g,3,1152,18,36,34,L"×");
 if(!launcherAvailable.empty())button(g,10,793,18,191,34,L"UPDATE "+launcherAvailable,true,!child);
 text(g,L"THE FRONTIER",49,198,16,accent,FontStyleBold,400);line(g,accent,2,53,235,105,235);
 text(g,L"Beyond the",42,244,60,ivory,FontStyleBold,630);text(g,L"horizon.",42,308,70,ivory,FontStyleBold,580);
 text(g,L"An undiscovered world lies ahead.",49,410,19,ivory,FontStyleRegular,530);
 text(g,L"01    /    The Azure Valley",52,520,14,ivory,FontStyleRegular,420);
 text(g,L"ORIGINAL ENVIRONMENT  •  ALPHA",858,534,11,ivory,FontStyleRegular,330);
 rect(g,Color(255,15,28,33),0,575,1200,125);line(g,Color(180,126,160,154),1,0,575,1200,575);
 std::wstring title=state==L"unreleased"?L"The adventure is coming":state==L"ready"?L"Ready to explore":state==L"install"?L"Game available":state==L"update"?L"New update available":state==L"error"?L"Connection or installation issue":headline;
 text(g,title,35,591,23,ivory,FontStyleBold,745);text(g,detail,35,626,13,muted,FontStyleRegular,745);
 rect(g,Color(255,44,63,65),38,656,724,3);float bar=percent/100.f*724;
 bool busy=child&&operation!=L"Poll";
 if(busy&&percent==0){float x=std::fmod(elapsed*140,724.f);rect(g,accent,38+x,656,std::min(85.f,724-x),3);}else rect(g,accent,38,656,bar,3);
 text(g,L"AUTO CHECK  •  EVERY 60 SEC",38,670,10,muted,FontStyleRegular,400);
 button(g,4,782,600,108,52,L"CHECK",false,!child);
 std::wstring label=busy?L"WORKING...":state==L"ready"?L"PLAY  →":state==L"install"?L"INSTALL  →":state==L"update"?L"UPDATE  →":state==L"unreleased"?L"COMING SOON":L"CHECK AGAIN";
 button(g,5,906,600,260,52,label,true,!child&&state!=L"unreleased");
 centered(g,L"Launcher 0.2.1  /  Windows x64",906,661,260,25,11,muted);
 if(settings){
  rect(g,Color(160,6,14,19),0,0,1200,700);rect(g,Color(255,19,35,41),260,147,680,403);line(g,accent,2,260,147,940,147);
  text(g,L"Settings",289,173,32,ivory,FontStyleBold);
  text(g,L"GAME INSTALL LOCATION",292,235,12,muted,FontStyleBold);
  rect(g,Color(255,33,51,57),292,260,615,46);text(g,root.wstring(),304,271,15,ivory,FontStyleRegular,590);
  button(g,6,292,320,195,44,L"CHOOSE FOLDER",false,!child);button(g,7,500,320,194,44,L"REPAIR GAME",false,!child);button(g,8,707,320,200,44,L"OPEN FOLDER");
  text(g,L"Background motion",292,391,18,ivory);button(g,11,742,379,165,40,reducedMotion?L"OFF":L"ON");
  text(g,L"Automatic update checks are enabled while open.",292,444,14,muted);
  button(g,9,764,484,143,41,L"DONE",true);
 }
}
static int hit(float x,float y){
 auto in=[&](float a,float b,float w,float h){return x>=a&&x<a+w&&y>=b&&y<b+h;};
 if(settings){if(in(292,320,195,44))return 6;if(in(500,320,194,44))return 7;if(in(707,320,200,44))return 8;if(in(764,484,143,41))return 9;if(in(742,379,165,40))return 11;return -1;}
 if(in(996,18,102,34))return 1;if(in(1107,18,36,34))return 2;if(in(1152,18,36,34))return 3;if(in(782,600,108,52))return 4;if(in(906,600,260,52))return 5;if(!launcherAvailable.empty()&&in(793,18,191,34))return 10;return -1;
}
static void action(int n){
 switch(n){case 1:settings=true;break;case 2:ShowWindow(win,SW_MINIMIZE);break;case 3:SendMessageW(win,WM_CLOSE,0,0);break;case 4:start(L"Check");break;
 case 5:if(!child){if(state==L"ready")start(L"Play");else if(state==L"install"||state==L"update")start(L"Install");else if(state!=L"unreleased")start(L"Check");}break;
 case 6:chooseFolder();break;case 7:if(!child){settings=false;start(L"Install");}break;
 case 8:{std::error_code ec;fs::create_directories(root,ec);ShellExecuteW(win,L"open",root.c_str(),nullptr,nullptr,SW_SHOWNORMAL);break;}
 case 9:settings=false;break;
 case 10:if(!child&&!launcherAvailable.empty())start(L"LauncherInstall");break;
 case 11:{reducedMotion=!reducedMotion;std::error_code ec;if(reducedMotion){std::ofstream f(local/L"reduce-motion");}else fs::remove(local/L"reduce-motion",ec);break;}
 }
}
static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM wp,LPARAM lp){
 switch(m){
 case WM_ERASEBKGND:return 1;
 case WM_PAINT:{
  PAINTSTRUCT ps;HDC dc=BeginPaint(h,&ps);RECT r;GetClientRect(h,&r);
  if(r.right>0&&r.bottom>0){if(!frame||frame->GetWidth()!=(UINT)r.right||frame->GetHeight()!=(UINT)r.bottom)frame=std::make_unique<Bitmap>(r.right,r.bottom,PixelFormat32bppPARGB);{Graphics g(frame.get());g.ScaleTransform(r.right/(float)W,r.bottom/(float)H);scene(g);}Graphics out(dc);out.DrawImage(frame.get(),0,0);}
  EndPaint(h,&ps);return 0;
 }
 case WM_TIMER:{
  elapsed+=.033f;refresh();if(!IsWindow(h))return 0;
  if(!child&&GetTickCount64()>=nextPoll){nextPoll=GetTickCount64()+60000;start(L"Poll");}
  if(!IsIconic(h)){panX+=( (reducedMotion?0:(mouseX-600)*.014f)-panX)*.06f;panY+=((reducedMotion?0:(mouseY-350)*.012f)-panY)*.06f;InvalidateRect(h,nullptr,FALSE);}return 0;}
 case WM_MOUSEMOVE:case WM_LBUTTONUP:{
  RECT r;GetClientRect(h,&r);if(!r.right||!r.bottom)return 0;
  float x=(short)LOWORD(lp)*W/(float)r.right,y=(short)HIWORD(lp)*H/(float)r.bottom;
  mouseX=x;mouseY=y;hover=hit(x,y);SetCursor(LoadCursorW(nullptr,hover>=0?IDC_HAND:IDC_ARROW));
  if(m==WM_LBUTTONUP)action(hover);return 0;
 }
 case WM_NCHITTEST:{LRESULT v=DefWindowProcW(h,m,wp,lp);if(v==HTCLIENT&&!settings){POINT p{(short)LOWORD(lp),(short)HIWORD(lp)};ScreenToClient(h,&p);RECT r;GetClientRect(h,&r);if(r.right&&r.bottom&&p.y*H/r.bottom<58&&p.x*W/r.right<780)return HTCAPTION;}return v;}
 case WM_CLOSE:if(child&&operation!=L"Poll"&&MessageBoxW(h,L"An operation is running. Close the launcher? The update service will continue.",L"ASTRALIS",MB_YESNO|MB_ICONQUESTION)!=IDYES)return 0;DestroyWindow(h);return 0;
 case WM_DESTROY:KillTimer(h,1);PostQuitMessage(0);return 0;
 }
 return DefWindowProcW(h,m,wp,lp);
}
int WINAPI wWinMain(HINSTANCE inst,HINSTANCE,PWSTR cmd,int){
 CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
 SetProcessDPIAware();
 GdiplusStartupInput input;
 if(GdiplusStartup(&token,&input,nullptr)!=Ok)return 2;
 int result=0;
 try{
  config();
  // Read configuration as UTF-8 (including Cyrillic installation paths).
  {std::ifstream f(local/L"folder.txt",std::ios::binary);if(f){auto s=utfline(f);if(!s.empty()&&fs::path(s).is_absolute())root=s;}}
  hero=std::make_unique<Image>((home/L"landscape.png").c_str());
  if(std::wstring(cmd).find(L"--smoke-test")!=std::wstring::npos){
   if(hero->GetLastStatus()!=Ok||!fs::exists(home/L"updater.ps1"))result=3;
   else{Bitmap b(W,H,PixelFormat32bppPARGB);Graphics g(&b);scene(g);result=g.GetLastStatus()==Ok?0:4;}
  }else{
   HANDLE one=CreateMutexW(nullptr,TRUE,L"Local\\ASTRALIS_Launcher_v1");
   if(GetLastError()==ERROR_ALREADY_EXISTS){if(one)CloseHandle(one);hero.reset();GdiplusShutdown(token);CoUninitialize();return 0;}
   WNDCLASSW wc{};wc.hInstance=inst;wc.lpfnWndProc=proc;wc.lpszClassName=L"AstralisLauncher";wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);RegisterClassW(&wc);
   RECT work;SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0);int width=std::min(1200,(int)(work.right-work.left-32)),height=width*H/W;
   if(height>work.bottom-work.top-32){height=work.bottom-work.top-32;width=height*W/H;}
   win=CreateWindowExW(0,wc.lpszClassName,L"ASTRALIS Launcher",WS_POPUP|WS_MINIMIZEBOX|WS_SYSMENU,work.left+(work.right-work.left-width)/2,work.top+(work.bottom-work.top-height)/2,width,height,nullptr,nullptr,inst,nullptr);
   if(!win)result=5;else{nextPoll=GetTickCount64()+60000;ShowWindow(win,SW_SHOW);SetTimer(win,1,33,nullptr);start(L"Check");MSG msg;while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}}
   if(child)CloseHandle(child);if(one)CloseHandle(one);
  }
 }catch(const std::exception&){result=6;if(std::wstring(cmd).find(L"--smoke-test")==std::wstring::npos)MessageBoxW(nullptr,L"Cannot initialize ASTRALIS. Check the installation folder.",L"ASTRALIS",MB_ICONERROR);}
 frame.reset();hero.reset();GdiplusShutdown(token);CoUninitialize();return result;
}
