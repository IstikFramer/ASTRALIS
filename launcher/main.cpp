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
static fs::path home,root,local,status;
static HANDLE child=nullptr;
static std::wstring state=L"checking",headline=L"CONNECTING",detail=L"Initializing release channel";
static int percent=0, hover=-1;
static bool settings=false;
static float elapsed=0;
static constexpr int W=1200,H=700;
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
 std::wifstream in(local/L"folder.txt",std::ios::binary);
 if(in){std::wstring s;std::getline(in,s);if(!s.empty()&&fs::path(s).is_absolute())root=s;}
}
static void setError(const std::wstring& text){state=L"error";headline=L"OPERATION FAILED";detail=text;percent=0;}
static void start(const wchar_t* mode){
 if(child)return;
 std::error_code ec;fs::remove(status,ec);
 state=L"busy";headline=L"CONNECTING";detail=L"Contacting GitHub release channel...";percent=0;
 wchar_t sys[MAX_PATH];GetSystemDirectoryW(sys,MAX_PATH);
 auto ps=fs::path(sys)/L"WindowsPowerShell"/L"v1.0"/L"powershell.exe";
 std::wstring cmd=quote(ps.wstring())+L" -NoLogo -NoProfile -NonInteractive -ExecutionPolicy Bypass -File "+quote((home/L"updater.ps1").wstring())+L" -Mode "+mode+L" -Root "+quote(root.wstring())+L" -Status "+quote(status.wstring());
 STARTUPINFOW si{};si.cb=sizeof(si);PROCESS_INFORMATION pi{};
 if(!CreateProcessW(ps.c_str(),cmd.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,home.c_str(),&si,&pi)){setError(L"Cannot start update service.");return;}
 CloseHandle(pi.hThread);child=pi.hProcess;
}
static void refresh(){
 if(!child)return;
 std::ifstream in(status,std::ios::binary);
 if(in){
  auto s=utfline(in),pc=utfline(in),h=utfline(in),d=utfline(in);
  if(!s.empty()&&!h.empty()){state=s;headline=h;detail=d;try{percent=std::clamp(std::stoi(pc),0,100);}catch(...){}}
 }
 if(WaitForSingleObject(child,0)==WAIT_OBJECT_0){
  DWORD code=0;GetExitCodeProcess(child,&code);CloseHandle(child);child=nullptr;
  if(state==L"busy"||state==L"checking"||(code!=0&&state!=L"error"))setError(L"Update service stopped. Use CHECK to retry.");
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
static void button(Graphics& g,int id,float x,float y,float w,float h,const std::wstring& label,bool main=false){
 bool on=hover==id;Color c=main?(on?Color(255,230,242,135):Color(255,214,230,92)):(on?Color(180,93,105,116):Color(115,34,46,57));
 rect(g,c,x,y,w,h);line(g,main?Color(255,245,251,184):Color(120,157,184,199),1,x,y,x+w,y);
 text(g,label,x+14,y+(h-23)/2,main?23.f:15.f,main?Color(255,15,23,25):Color(255,231,236,237),FontStyleBold,w-20);
}
static void scene(Graphics& g){
 g.SetSmoothingMode(SmoothingModeAntiAlias);g.SetInterpolationMode(InterpolationModeHighQualityBicubic);g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
 LinearGradientBrush sky(PointF(0,0),PointF(1100,700),Color(255,9,21,30),Color(255,91,124,126));g.FillRectangle(&sky,0,0,W,H);
 // Distant orbital structures, mountains and an animated light field.
 Pen orbit(Color(75,197,225,222),2);g.DrawEllipse(&orbit,570.f,-160.f,810.f,655.f);
 Pen orbit2(Color(45,180,210,210),1);g.DrawEllipse(&orbit2,620.f,-112.f,710.f,553.f);
 SolidBrush halo(Color(28,220,246,214));g.FillEllipse(&halo,730.f,68.f,310.f,310.f);
 for(int layer=0;layer<3;layer++){
  std::vector<PointF> pts;pts.emplace_back(0,700);
  for(int j=0;j<=24;j++){float x=j*50.f;float y=370+layer*72+55*std::sin(j*1.34f+layer*2)+28*std::cos(j*2.7f+layer);pts.emplace_back(x,y);}
  pts.emplace_back(1200,700);
  SolidBrush br(Color(255,27+layer*5,48+layer*5,57+layer*5));g.FillPolygon(&br,pts.data(),(int)pts.size());
 }
 for(int j=0;j<20;j++){float x=450+j*43.f,y=355+35*std::sin(j*1.2f);rect(g,Color(150,31,57,62),x,y,15+(j%4)*8,250);line(g,Color(90,169,210,182),1,x+4,y+12,x+4,y+95);}
 if(hero&&hero->GetLastStatus()==Ok){
  float bob=4*std::sin(elapsed*1.4f);
  g.DrawImage(hero.get(),RectF(555,38+bob,590,662));
 }
 for(int j=0;j<60;j++){
  float x=std::fmod(j*137.9f+elapsed*(7+j%7),1210.f),y=std::fmod(j*83.4f+elapsed*(2+j%3),700.f);
  float a=50+35*std::sin(elapsed*1.2f+j);SolidBrush b(Color((BYTE)a,220,245,189));g.FillEllipse(&b,x,y,1.5f+(j%3),1.5f+(j%3));
 }
 LinearGradientBrush shade(PointF(0,0),PointF(850,0),Color(255,10,19,25),Color(0,10,19,25));g.FillRectangle(&shade,0,0,850,700);
 LinearGradientBrush bottom(PointF(0,440),PointF(0,700),Color(0,10,17,22),Color(250,10,17,22));g.FillRectangle(&bottom,0,440,1200,260);
 rect(g,Color(205,12,21,27),0,0,1200,58);
 line(g,Color(110,184,204,205),1,0,58,1200,58);
 rect(g,Color(255,214,230,92),28,18,8,24);
 text(g,L"A S T R A L I S",48,15,24,Color(255,240,246,244),FontStyleBold);
 text(g,L"//  BEYOND THE HORIZON",283,24,12,Color(255,156,180,183));
 button(g,1,1000,12,108,33,L"SETTINGS");
 button(g,2,1118,12,32,33,L"−");button(g,3,1157,12,32,33,L"×");
 text(g,L"FIELD OPERATIONS  /  001",42,105,14,Color(255,216,231,110),FontStyleBold);
 line(g,Color(255,216,231,110),2,46,137,108,137);
 text(g,L"BEYOND",34,154,70,Color(255,239,244,238),FontStyleBold);
 text(g,L"THE HORIZON",34,225,54,Color(255,239,244,238),FontStyleBold);
 text(g,L"A new world awaits.",42,310,25,Color(255,200,215,217));
 text(g,L"Explore. Discover. Become.",42,346,18,Color(255,153,182,187));
 rect(g,Color(140,12,23,30),43,403,360,104);
 line(g,Color(160,183,212,190),1,43,403,403,403);
 text(g,L"DEVELOPMENT CHANNEL  /  ALPHA",55,414,13,Color(255,216,231,110),FontStyleBold);
 text(g,L"Launcher 0.1.0",55,442,22,Color(255,235,240,239),FontStyleBold);
 text(g,L"First game release is in development.",55,475,14,Color(255,163,187,190));
 text(g,L"01  /  ASTRALIS PROJECT",920,485,13,Color(255,219,235,217),FontStyleBold,270);
 rect(g,Color(220,14,23,28),0,535,1200,165);
 line(g,Color(120,158,181,182),1,0,535,1200,535);
 text(g,headline,34,550,19,Color(255,230,238,238),FontStyleBold,765);
 text(g,detail,34,580,15,Color(255,155,183,188),FontStyleRegular,765);
 rect(g,Color(255,45,61,65),36,618,758,4);
 float bar=percent/100.f*758;
 if(child&&percent==0){float x=std::fmod(elapsed*170,758.f);rect(g,Color(255,214,230,92),36+x,618,std::min(95.f,758-x),4);}
 else rect(g,Color(255,214,230,92),36,618,bar,4);
 text(g,L"WINDOWS x64  /  GITHUB RELEASE CHANNEL",34,645,12,Color(255,119,150,155));
 button(g,4,816,558,105,42,L"CHECK");
 std::wstring label=child?L"WORKING...":state==L"ready"?L"PLAY  →":state==L"install"?L"INSTALL  →":state==L"update"?L"UPDATE  →":L"CHECK AGAIN";
 button(g,5,937,558,230,64,label,true);
 text(g,L"LAUNCHER 0.1.0",981,646,12,Color(255,160,182,183));
 if(settings){
  rect(g,Color(245,13,24,30),280,163,640,350);
  line(g,Color(255,214,230,92),3,280,163,920,163);
  text(g,L"SETTINGS",310,190,32,Color(255,239,244,238),FontStyleBold);
  text(g,L"GAME INSTALL LOCATION",311,255,15,Color(255,173,196,198),FontStyleBold);
  rect(g,Color(255,32,46,53),310,287,578,45);
  text(g,root.wstring(),320,298,16,Color(255,230,238,238),FontStyleRegular,550);
  button(g,6,310,350,195,46,L"CHOOSE FOLDER");
  button(g,7,520,350,170,46,L"REPAIR GAME");
  button(g,8,705,350,183,46,L"OPEN FOLDER");
  button(g,9,745,446,143,41,L"DONE");
  text(g,L"Updates are checked using the public release channel.",310,414,15,Color(255,160,182,183));
 }
}
static int hit(float x,float y){
 auto in=[&](float a,float b,float w,float h){return x>=a&&x<a+w&&y>=b&&y<b+h;};
 if(settings){if(in(310,350,195,46))return 6;if(in(520,350,170,46))return 7;if(in(705,350,183,46))return 8;if(in(745,446,143,41))return 9;return -1;}
 if(in(1000,12,108,33))return 1;if(in(1118,12,32,33))return 2;if(in(1157,12,32,33))return 3;if(in(816,558,105,42))return 4;if(in(937,558,230,64))return 5;return -1;
}
static void action(int n){
 switch(n){case 1:settings=true;break;case 2:ShowWindow(win,SW_MINIMIZE);break;case 3:SendMessageW(win,WM_CLOSE,0,0);break;case 4:start(L"Check");break;
 case 5:if(!child){if(state==L"ready")start(L"Play");else if(state==L"install"||state==L"update")start(L"Install");else start(L"Check");}break;
 case 6:chooseFolder();break;case 7:if(!child){settings=false;start(L"Install");}break;
 case 8:{std::error_code ec;fs::create_directories(root,ec);ShellExecuteW(win,L"open",root.c_str(),nullptr,nullptr,SW_SHOWNORMAL);break;}
 case 9:settings=false;break;}
}
static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM wp,LPARAM lp){
 switch(m){
 case WM_ERASEBKGND:return 1;
 case WM_PAINT:{
  PAINTSTRUCT ps;HDC dc=BeginPaint(h,&ps);RECT r;GetClientRect(h,&r);
  if(r.right>0&&r.bottom>0){Bitmap frame(r.right,r.bottom,PixelFormat32bppPARGB);{Graphics g(&frame);g.ScaleTransform(r.right/(float)W,r.bottom/(float)H);scene(g);}Graphics out(dc);out.DrawImage(&frame,0,0);}
  EndPaint(h,&ps);return 0;
 }
 case WM_TIMER:elapsed+=.033f;refresh();InvalidateRect(h,nullptr,FALSE);return 0;
 case WM_MOUSEMOVE:case WM_LBUTTONUP:{
  RECT r;GetClientRect(h,&r);if(!r.right||!r.bottom)return 0;
  float x=(short)LOWORD(lp)*W/(float)r.right,y=(short)HIWORD(lp)*H/(float)r.bottom;
  hover=hit(x,y);SetCursor(LoadCursorW(nullptr,hover>=0?IDC_HAND:IDC_ARROW));
  if(m==WM_LBUTTONUP)action(hover);return 0;
 }
 case WM_NCHITTEST:{LRESULT v=DefWindowProcW(h,m,wp,lp);if(v==HTCLIENT&&!settings){POINT p{(short)LOWORD(lp),(short)HIWORD(lp)};ScreenToClient(h,&p);RECT r;GetClientRect(h,&r);if(r.right&&r.bottom&&p.y*H/r.bottom<58&&p.x*W/r.right<980)return HTCAPTION;}return v;}
 case WM_CLOSE:if(child&&MessageBoxW(h,L"An operation is running. Close the launcher? The update service will continue.",L"ASTRALIS",MB_YESNO|MB_ICONQUESTION)!=IDYES)return 0;DestroyWindow(h);return 0;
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
  hero=std::make_unique<Image>((home/L"hero.png").c_str());
  if(std::wstring(cmd).find(L"--smoke-test")!=std::wstring::npos){
   if(hero->GetLastStatus()!=Ok||!fs::exists(home/L"updater.ps1"))result=3;
   else{Bitmap b(W,H,PixelFormat32bppPARGB);Graphics g(&b);scene(g);result=g.GetLastStatus()==Ok?0:4;}
  }else{
   HANDLE one=CreateMutexW(nullptr,TRUE,L"Local\\ASTRALIS_Launcher_v1");
   if(GetLastError()==ERROR_ALREADY_EXISTS){if(one)CloseHandle(one);hero.reset();GdiplusShutdown(token);CoUninitialize();return 0;}
   WNDCLASSW wc{};wc.hInstance=inst;wc.lpfnWndProc=proc;wc.lpszClassName=L"AstralisLauncher";wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);RegisterClassW(&wc);
   RECT work;SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0);int width=std::min(1200,work.right-work.left-32),height=width*H/W;
   if(height>work.bottom-work.top-32){height=work.bottom-work.top-32;width=height*W/H;}
   win=CreateWindowExW(0,wc.lpszClassName,L"ASTRALIS Launcher",WS_POPUP|WS_MINIMIZEBOX|WS_SYSMENU,work.left+(work.right-work.left-width)/2,work.top+(work.bottom-work.top-height)/2,width,height,nullptr,nullptr,inst,nullptr);
   if(!win)result=5;else{ShowWindow(win,SW_SHOW);SetTimer(win,1,33,nullptr);start(L"Check");MSG msg;while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}}
   if(child)CloseHandle(child);if(one)CloseHandle(one);
  }
 }catch(const std::exception&){result=6;if(std::wstring(cmd).find(L"--smoke-test")==std::wstring::npos)MessageBoxW(nullptr,L"Cannot initialize ASTRALIS. Check the installation folder.",L"ASTRALIS",MB_ICONERROR);}
 hero.reset();GdiplusShutdown(token);CoUninitialize();return result;
}
