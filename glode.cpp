// GLODE shell: GlosBar (taskbar dock) + GlosGlas (liquid glass). Original code and artwork.
// g++ -O2 -std=c++17 glode.cpp -o glode $(sdl2-config --cflags --libs) -lSDL2_ttf -lGL
#define GL_GLEXT_PROTOTYPES
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <GL/gl.h>
#include <GL/glext.h>
#include <algorithm>
#include <cmath>
#include <ctime>
#include <fstream>
#include <functional>
#include <map>
#include <string>
#include <vector>
using std::string; using std::max; using std::min;

static const char* VS = R"(#version 330 core
uniform vec4 R,Win,G; uniform vec2 Res; out vec2 uv,P;
void main(){
 int k=gl_VertexID%6, row=gl_VertexID/6;
 vec2 c=vec2((k==1||k==2||k==4)?1.:0.,(k==2||k==4||k==5)?1.:0.);
 uv=vec2(c.x,(float(row)+c.y)/32.); vec2 p=R.xy+uv*R.zw;
 if(G.x>0.){ // genie: rows slide to the dock while the sides pinch into the icon
  float u=(p.x-Win.x)/Win.z, y=min(p.y+smoothstep(.3,1.,G.x)*(G.z-Win.y),G.z);
  float f=smoothstep(Win.y,G.z,y)*smoothstep(0.,.45,G.x);
  p=vec2(mix(mix(Win.x,G.y-G.w*.5,f),mix(Win.x+Win.z,G.y+G.w*.5,f),u),y);
 }
 P=p; gl_Position=vec4(p.x/Res.x*2.-1.,1.-p.y/Res.y*2.,0,1);
})";

static const char* FS = R"(#version 330 core
in vec2 uv,P; out vec4 O;
uniform vec4 R,C,C2; uniform vec2 Res,M; uniform float Rad,A; uniform int Mode; uniform sampler2D T;
float box(vec2 p,vec2 b,float r){vec2 q=abs(p)-b+r;return length(max(q,0.))+min(max(q.x,q.y),0.)-r;}
float seg(vec2 p,vec2 a,vec2 b){vec2 d=b-a;return length(p-a-d*clamp(dot(p-a,d)/dot(d,d),0.,1.));}
void main(){
 if(Mode==5){vec2 q=P/Res; vec3 c=mix(vec3(.03,.01,.10),vec3(.01,.08,.18),q.y);
  for(int i=0;i<5;i++){float f=float(i), w=.12+.17*f+.12*sin(q.x*(3.+f*.7)+f*2.1), d=q.y-w;
   c+=(.5+.5*cos(vec3(0,2.1,4.2)+f*1.4+q.x*2.5))*(exp(-abs(d)*26.)*.4+exp(-max(d,0.)*7.)*step(0.,d)*.22);}
  O=vec4(c,1);return;}
 if(Mode==2){O=vec4(C.rgb,texture(T,uv).a*C.a*A);return;}
 if(Mode==3){ vec2 q=(uv-.5)*2.; float d=9.; int id=int(Rad);
  if(id==0){vec2 o=q-vec2(0,.55);float l=length(o);d=min(abs(l-.6),abs(l-1.15));if(o.y>-abs(o.x))d=9.;d=min(d,l-.08);}
  if(id==1)d=min(min(seg(q,vec2(0,-.8),vec2(0,.7)),min(seg(q,vec2(-.85,.2),vec2(0,-.2)),seg(q,vec2(.85,.2),vec2(0,-.2)))),min(seg(q,vec2(-.35,.8),vec2(0,.55)),seg(q,vec2(.35,.8),vec2(0,.55))));
  if(id==2)d=min(seg(q,vec2(.2,-.85),vec2(-.4,.1)),min(seg(q,vec2(-.4,.1),vec2(.4,-.1)),seg(q,vec2(.4,-.1),vec2(-.2,.85))));
  if(id==3){float a=mod(atan(q.y,q.x)+.3927,.7854)-.3927;d=min(abs(length(q)-.34),seg(length(q)*vec2(cos(a),sin(a)),vec2(.64,0),vec2(.86,0)));}
  if(id==4){d=min(seg(q,vec2(-.8,-.25),vec2(-.45,-.25)),seg(q,vec2(-.45,-.25),vec2(0,-.65)));
   d=min(d,min(seg(q,vec2(0,-.65),vec2(0,.65)),seg(q,vec2(0,.65),vec2(-.45,.25))));
   d=min(d,min(seg(q,vec2(-.45,.25),vec2(-.8,.25)),seg(q,vec2(-.8,.25),vec2(-.8,-.25))));
   if(q.x>.2&&abs(q.y)<q.x)d=min(d,min(abs(length(q)-.5),abs(length(q)-.85)));}
  O=vec4(C.rgb,(1.-smoothstep(.07,.17,d))*C.a*A);return;}
 if(Mode==4){ vec2 q=uv*R.zw-10.; vec2 v[4]=vec2[](vec2(0),vec2(0,22),vec2(6,16),vec2(16,16));
  float d=1e3,s=1.; for(int i=0,j=3;i<4;j=i,i++){vec2 e=v[j]-v[i],w=q-v[i];d=min(d,seg(q,v[i],v[j]));
   bvec3 b=bvec3(q.y>=v[i].y,q.y<v[j].y,e.x*w.y>e.y*w.x); if(all(b)||all(not(b)))s=-s;}
  d*=s; float inside=1.-smoothstep(-.6,.6,d);
  vec3 col=mix(vec3(.3,1,.95),vec3(.85,.35,1),clamp((q.x+q.y)/28.,0.,1.));
  col=mix(col,vec3(1),1.-smoothstep(.4,1.6,abs(d+.4)));
  float glow=exp(-max(d,0.)*.4)*.6*(1.-smoothstep(5.,9.,d));
  O=vec4(mix(vec3(.4,.7,1),col,inside),max(inside,glow));return;}
 vec2 h=R.zw*.5, p=uv*R.zw-h;
 if(Mode==6){O=vec4(0,0,0,C.a*A*(1.-smoothstep(-10.,16.,box(p,h-16.,Rad))));return;}
 float r=min(Rad,min(h.x,h.y)), d=box(p,h,r), aa=1.-smoothstep(-.7,.7,d), lit=exp(-length(M-P)/70.);
 if(Mode==1){ // GlosGlas: refraction at the edge, 12-tap mip blur, lit rim
  vec2 n=normalize(vec2(box(p+vec2(1,0),h,r)-d,box(p+vec2(0,1),h,r)-d)+1e-4);
  float edge=pow(clamp(1.+d/14.,0.,1.),3.);
  vec2 s=(P-n*edge*20.)/Res; s.y=1.-s.y; vec3 c=vec3(0);
  for(int i=0;i<12;i++){float a=float(i)*2.4,q=sqrt((float(i)+.5)/12.);c+=textureLod(T,s+vec2(cos(a),sin(a))*q*16./Res,2.7).rgb;}
  c=mix(c/12.*1.12,C.rgb,C.a);
  float rim=smoothstep(-2.2,-.4,d)*(.2+.75*pow(abs(dot(n,normalize(M-P+.001))),3.));
  c+=rim*.6+edge*.09+lit*.10+.07*(1.-uv.y)*(1.-uv.y);
  O=vec4(c,aa*A);return;}
 vec4 c=mix(C,C2,uv.y); c.rgb+=lit*.22+max(0.,.4-uv.y)*.3;
 O=vec4(c.rgb,c.a*aa*A);
})";

struct Col{float r,g,b,a;};
static const Col WHITE{1,1,1,1}, CYAN{.15f,.85f,.95f,1}, DIM{1,1,1,.18f};
struct Spring{ float x=0,v=0,t=0;
 bool step(float dt){ v+=((t-x)*320-v*22)*dt; x+=v*dt; if(fabsf(t-x)<.002f&&fabsf(v)<.02f){x=t;v=0;return false;} return true; } };
struct App{ string name,cmd; Col c; float x,y,w=380,h=240,g=1; bool open=false,mini=true; Spring size,hop; };
struct Menu{ std::vector<std::pair<string,std::function<void()>>> items; float x=0,y=0; bool on=false; Spring s; };

static GLuint prog; static int W=1280,H=720; static float mx=640,my=360,alphaAll=1;
static TTF_Font* font; static bool shot=false,running=true;
static std::vector<App> apps; static std::vector<int> order; static Menu menu;
static int U(const char* n){ return glGetUniformLocation(prog,n); }
static void run(const string& c){ if(!shot && system((c+" >/dev/null 2>&1 &").c_str())){} }
static string readAll(const char* cmd){ string s; if(FILE* f=popen(cmd,"r")){char b[256];while(fgets(b,256,f))s+=b;pclose(f);} return s; }

static void quad(int mode,float x,float y,float w,float h,float rad=0,Col c=WHITE,Col c2=WHITE){
 glUniform1i(U("Mode"),mode); glUniform4f(U("R"),x,y,w,h); glUniform1f(U("Rad"),rad);
 glUniform1f(U("A"),alphaAll); glUniform4f(U("C"),c.r,c.g,c.b,c.a); glUniform4f(U("C2"),c2.r,c2.g,c2.b,c2.a);
 glDrawArrays(GL_TRIANGLES,0,192); }
static void glass(GLuint bg,float x,float y,float w,float h,float rad,float tint=.22f){
 glBindTexture(GL_TEXTURE_2D,bg);
 quad(6,x-16,y-10,w+32,h+32,rad,{0,0,0,.45f});
 quad(1,x,y,w,h,rad,{.10f,.08f,.24f,tint}); }
static void text(const string& s,float x,float y,float sc=1,int align=0,Col c=WHITE){
 struct Tex{GLuint id;int w,h;}; static std::map<string,Tex> cache;
 if(s.empty())return; auto it=cache.find(s);
 if(it==cache.end()){
  SDL_Surface* a=TTF_RenderUTF8_Blended(font,s.c_str(),{255,255,255,255});
  SDL_Surface* b=SDL_ConvertSurfaceFormat(a,SDL_PIXELFORMAT_RGBA32,0); Tex t{0,b->w,b->h};
  glGenTextures(1,&t.id); glBindTexture(GL_TEXTURE_2D,t.id);
  glPixelStorei(GL_UNPACK_ROW_LENGTH,b->pitch/4);
  glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,b->w,b->h,0,GL_RGBA,GL_UNSIGNED_BYTE,b->pixels);
  glPixelStorei(GL_UNPACK_ROW_LENGTH,0);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
  SDL_FreeSurface(a); SDL_FreeSurface(b); it=cache.emplace(s,t).first; }
 glBindTexture(GL_TEXTURE_2D,it->second.id);
 float w=it->second.w*sc,h=it->second.h*sc;
 quad(2,roundf(x-w*align*.5f),roundf(y-h*.5f),w,h,0,c); }

static void loadApps(){
 apps.clear(); order.clear(); std::ifstream f("glosbar.conf"); string l;
 while(getline(f,l)){ auto a=l.find('|'), b=l.rfind('|'); if(l.empty()||l[0]=='#'||a==string::npos||a==b)continue;
  unsigned v=strtoul(l.c_str()+b+1,0,16); App p; p.name=l.substr(0,a); p.cmd=l.substr(a+1,b-a-1);
  p.c={(v>>16&255)/255.f,(v>>8&255)/255.f,(v&255)/255.f,1}; int n=apps.size();
  p.x=110+n*90; p.y=80+n*42; p.size.x=p.size.t=26; order.push_back(n); apps.push_back(p); }
}
static void openApp(int i){ App& a=apps[i]; if(!a.open){a.open=true; run(a.cmd);} a.mini=false; a.hop.v=-190;
 order.erase(std::find(order.begin(),order.end(),i)); order.push_back(i); }
static void popup(float x,float y,decltype(Menu::items) it){
 menu.items=it; float h=it.size()*28+12; menu.x=min(x,W-200.f); menu.y=y+h>H-8?y-h:y; menu.on=true; menu.s.x=0; menu.s.t=1; menu.s.v=0; }
static void wifiMenu(float x,float y){
 decltype(Menu::items) it; string s=shot?"":readAll("nmcli -t -f SSID dev wifi 2>/dev/null | head -5"); size_t p=0,e;
 while((e=s.find('\n',p))!=string::npos){ string n=s.substr(p,e-p); p=e+1; if(n.empty()||n.find('\'')!=string::npos)continue;
  it.push_back({n,[n]{run("nmcli dev wifi connect '"+n+"'");}}); }
 it.push_back({"Network settings",[]{run("nm-connection-editor");}}); popup(x,y,it); }

int main(int argc,char** argv){
 bool full=false; for(int i=1;i<argc;i++){ if(string(argv[i])=="--shot")shot=true; if(string(argv[i])=="--full")full=true; }
 SDL_Init(SDL_INIT_VIDEO); TTF_Init();
 SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3);
 SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE);
 SDL_Window* win=SDL_CreateWindow("GLODE",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,W,H,SDL_WINDOW_OPENGL|(full?SDL_WINDOW_FULLSCREEN_DESKTOP:0));
 if(!win||!SDL_GL_CreateContext(win)){SDL_Log("%s",SDL_GetError());return 1;}
 SDL_GL_GetDrawableSize(win,&W,&H); SDL_GL_SetSwapInterval(1); SDL_ShowCursor(SDL_DISABLE);
 font=TTF_OpenFont("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",13);
 if(!font){SDL_Log("Install fonts-dejavu-core");return 1;}
 prog=glCreateProgram();
 for(auto sh:{std::make_pair(GL_VERTEX_SHADER,VS),std::make_pair(GL_FRAGMENT_SHADER,FS)}){
  GLuint s=glCreateShader(sh.first); glShaderSource(s,1,&sh.second,0); glCompileShader(s);
  char log[2048]; int ok; glGetShaderiv(s,GL_COMPILE_STATUS,&ok); if(!ok){glGetShaderInfoLog(s,2048,0,log);SDL_Log("%s",log);return 1;}
  glAttachShader(prog,s); }
 glLinkProgram(prog); glUseProgram(prog); glUniform2f(U("Res"),W,H);
 GLuint vao; glGenVertexArrays(1,&vao); glBindVertexArray(vao);
 glEnable(GL_BLEND); glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
 GLuint fb[2],tx[2]; glGenFramebuffers(2,fb); glGenTextures(2,tx);
 for(int i=0;i<2;i++){ glBindTexture(GL_TEXTURE_2D,tx[i]); glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,W,H,0,GL_RGBA,GL_UNSIGNED_BYTE,0);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
  glBindFramebuffer(GL_FRAMEBUFFER,fb[i]); glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tx[i],0); }
 // wallpaper is rendered once, so it costs nothing per frame
 glBindTexture(GL_TEXTURE_2D,0); glBindFramebuffer(GL_FRAMEBUFFER,fb[0]); quad(5,0,0,W,H);
 glBindTexture(GL_TEXTURE_2D,tx[0]); glGenerateMipmap(GL_TEXTURE_2D);
 loadApps();

 Spring hide,qs; bool wifi=true,air=false,qsOn=false,anim=true,dirty=true; float bright=.72f,vol=.45f,trx[7],try_[7];
 for(int i=0;i<7;i++){trx[i]=mx;try_[i]=my;}
 int drag=-1,slider=0,frame=0; float dx=0,dy=0; Uint32 hold=0,last=SDL_GetTicks(),sysAt=0; string power="Balanced",batt="AC power";
 auto in=[&](float x,float y,float w,float h){return mx>=x&&mx<x+w&&my>=y&&my<y+h;};
 auto near=[&](float x,float y,float r){return hypotf(mx-x,my-y)<r;};
 if(shot){ if(apps.size()>2){openApp(0);openApp(2);apps[0].g=apps[2].g=0;apps[0].x=120;apps[0].y=90;apps[2].x=470;apps[2].y=230;} qsOn=true; }

 while(running){
  SDL_Event e; bool got=(anim||shot)?SDL_PollEvent(&e):SDL_WaitEventTimeout(&e,1000);
  float px=W-276, py=30;
  float total=8; for(auto& a:apps)total+=a.size.x+8; float barX=(W-total)/2, barY=H-36+hide.x;
  while(got){
   if(e.type==SDL_QUIT)running=false;
   if(e.type==SDL_KEYDOWN&&e.key.keysym.sym==SDLK_ESCAPE){ if(menu.on||qsOn){menu.on=qsOn=false;} else running=false; }
   if(!shot&&e.type==SDL_MOUSEMOTION){mx=e.motion.x;my=e.motion.y;
    if(drag>=0){apps[drag].x=mx-dx;apps[drag].y=max(26.f,my-dy);dirty=true;}}
   if(e.type==SDL_MOUSEBUTTONUP){
    if(hold){wifi=!wifi;run(string("nmcli radio wifi ")+(wifi?"on":"off"));hold=0;}
    if(slider==1)run("brightnessctl set "+std::to_string(int(5+bright*95))+"%");
    if(slider==2)run("wpctl set-volume @DEFAULT_AUDIO_SINK@ "+std::to_string(int(vol*100))+"%");
    slider=0;drag=-1; }
   if(e.type==SDL_MOUSEBUTTONDOWN){
    bool right=e.button.button==SDL_BUTTON_RIGHT, used=false; int hit=-1; float ix=barX+8;
    for(int i=0;i<(int)apps.size();i++){ if(in(ix-4,barY-22,apps[i].size.x+8,54))hit=i; ix+=apps[i].size.x+8; }
    if(menu.on){ int k=(my-menu.y-6)/28; menu.on=false; used=true;
     if(in(menu.x,menu.y+6,190,menu.items.size()*28)){auto f=menu.items[k].second;f();} }
    else if(qsOn&&in(px,py,268,200)){ used=true;
     if(near(px+34,py+34,19)){ if(right)wifiMenu(mx,my); else hold=SDL_GetTicks(); }
     else if(near(px+84,py+34,19)){air=!air;wifi=!air;run(string("nmcli radio all ")+(air?"off":"on"));}
     else if(in(px+14,py+64,240,32)){ decltype(Menu::items) it; for(auto p:{std::make_pair("Power saver","power-saver"),std::make_pair("Balanced","balanced"),std::make_pair("Performance","performance")}){string n=p.first,id=p.second;
        it.push_back({n,[&power,n,id]{power=n;run("powerprofilesctl set "+id);}});} popup(mx,my,it); }
     else if(in(px+40,py+112,220,28))slider=1; else if(in(px+40,py+152,220,28))slider=2; }
    else if(my<24&&mx>W-190){qsOn=!qsOn;used=true;}
    else if(hit>=0){ used=true; App& a=apps[hit];
     if(right) popup(mx,barY-24,{{a.open&&!a.mini?"Minimize":"Open",[hit]{ if(apps[hit].open&&!apps[hit].mini)apps[hit].mini=true; else openApp(hit);}},
       {"Close window",[hit]{apps[hit].open=false;apps[hit].mini=true;apps[hit].g=1;}},
       {"Remove from GlosBar",[hit]{apps.erase(apps.begin()+hit);order.clear();for(int i=0;i<(int)apps.size();i++)order.push_back(i);}},
       {"Edit apps",[]{run("xdg-open glosbar.conf");}}});
     else if(a.open&&!a.mini&&order.back()==hit)a.mini=true; else openApp(hit); }
    else { qsOn=false;
     for(int n=order.size()-1;n>=0;n--){int i=order[n];App& a=apps[i]; if(!a.open||a.mini||!in(a.x,a.y,a.w,a.h))continue; used=true;
      if(near(a.x+a.w-20,a.y+18,9)){a.open=false;a.mini=true;a.g=1;}
      else if(near(a.x+a.w-42,a.y+18,9))a.mini=true;
      else if(my<a.y+36){drag=i;dx=mx-a.x;dy=my-a.y;}
      order.erase(order.begin()+n);order.push_back(i);break; } }
    if(!used&&right) popup(mx,my,{{"Edit apps",[]{run("xdg-open glosbar.conf");}},{"Reload apps",[]{loadApps();}},{"Quit GLODE",[]{running=false;}}});
    dirty=true; }
   got=SDL_PollEvent(&e); }

  Uint32 now=SDL_GetTicks(); float dt=shot?1/60.f:min((now-last)/1000.f,1/30.f); last=now; anim=false;
  if(slider){ (slider==1?bright:vol)=min(1.f,max(0.f,(mx-px-56)/184)); anim=true; }
  if(hold){anim=true; if(now-hold>450){hold=0;wifiMenu(mx,my);}}
  if(!sysAt||now-sysAt>10000){ sysAt=now; std::ifstream c("/sys/class/power_supply/BAT0/capacity"),p("/sys/class/power_supply/BAT0/power_now"); int v; double u;
   if(c>>v){batt=std::to_string(v)+"%"; if(p>>u){char b[24];snprintf(b,24,"  %.1f W",u/1e6);batt+=b;}} }
  bool covered=false, dockZone=my>H-64&&mx>barX-30&&mx<barX+total+30;
  float ix=barX+8;
  for(auto& a:apps){ float cx=ix+a.size.x/2; ix+=a.size.x+8;
   a.size.t=26+(dockZone?26*expf(-powf((mx-cx)/46,2)):0);
   anim|=a.size.step(dt); anim|=a.hop.step(dt);
   float goal=a.mini?1:0; if(a.g!=goal){a.g+=(goal>a.g?1:-1)*dt/.55f; a.g=min(1.f,max(0.f,a.g)); anim=true; dirty=true;}
   if(a.open&&!a.mini&&a.y+a.h>H-64)covered=true; }
  bool reveal=my>H-5||(hide.x<30&&dockZone)||menu.on;
  hide.t=covered&&!reveal?44:0; qs.t=qsOn; anim|=hide.step(dt); anim|=qs.step(dt); anim|=menu.on&&menu.s.step(dt);

  glUniform2f(U("M"),mx,my);
  auto nof=[&]{glUniform4f(U("G"),0,0,0,0);}; nof();
  if(dirty){ // redraw the window layer only when something in it changed
   glBindFramebuffer(GL_READ_FRAMEBUFFER,fb[0]); glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fb[1]);
   glBlitFramebuffer(0,0,W,H,0,0,W,H,GL_COLOR_BUFFER_BIT,GL_NEAREST); glBindFramebuffer(GL_FRAMEBUFFER,fb[1]);
   float x=barX+8;
   std::vector<float> ic; for(auto& a:apps){ic.push_back(x+a.size.x/2);x+=a.size.x+8;}
   for(int i:order){ App& a=apps[i]; if(!a.open||a.g>=.999f)continue;
    glUniform4f(U("Win"),a.x,a.y,a.w,a.h); glUniform4f(U("G"),a.g,ic[i],H-10,a.size.x);
    glass(tx[0],a.x,a.y,a.w,a.h,18,.45f);
    quad(0,a.x+a.w-26,a.y+12,12,12,6,{1,.3f,.6f,1},{.8f,.1f,.45f,1});
    quad(0,a.x+a.w-48,a.y+12,12,12,6,CYAN,{.1f,.5f,.8f,1});
    text(a.name,a.x+16,a.y+18);
    quad(0,a.x+14,a.y+40,a.w-28,66,12,a.c,{a.c.r*.4f,a.c.g*.3f,a.c.b*.8f,1});
    text(a.name,a.x+28,a.y+64,1.6f); text("Runs: "+a.cmd,a.x+28,a.y+90);
    for(int k=0;k<4;k++)quad(0,a.x+16,a.y+124+k*26,(a.w-32)*(1-.16f*(k%3)),12,6,DIM,DIM); }
   nof(); glBindTexture(GL_TEXTURE_2D,tx[1]); glGenerateMipmap(GL_TEXTURE_2D); dirty=anim; }
  glBindFramebuffer(GL_READ_FRAMEBUFFER,fb[1]); glBindFramebuffer(GL_DRAW_FRAMEBUFFER,0);
  glBlitFramebuffer(0,0,W,H,0,0,W,H,GL_COLOR_BUFFER_BIT,GL_NEAREST); glBindFramebuffer(GL_FRAMEBUFFER,0);

  // top bar
  glass(tx[1],-2,-2,W+4,26,0);
  quad(0,10,6,12,12,4,CYAN,{.7f,.25f,1,1}); text("GLODE",28,12);
  time_t t=time(0); char clk[32]; strftime(clk,32,"%a %d %b  %H:%M",localtime(&t)); text(clk,W/2,12,1,1);
  quad(3,W-112,5,14,14,0,wifi?CYAN:DIM); quad(3,W-84,5,14,14,4); quad(3,W-56,5,14,14,3); quad(3,W-28,5,14,14,2);
  // quick settings
  if(qs.x>.02f){ alphaAll=min(1.f,qs.x); float y=py-(1-qs.x)*18;
   glass(tx[1],px,y,268,200,20,.4f);
   auto circle=[&](float cx,int icon,bool on){ float s=near(cx,py+34,19)?39:36;
    quad(0,cx-s/2,y+34-s/2,s,s,s/2,on?CYAN:DIM,on?Col{.35f,.3f,1,1}:DIM); quad(3,cx-10,y+24,20,20,icon); };
   circle(px+34,0,wifi); circle(px+84,1,air);
   quad(0,px+14,y+64,240,32,16,DIM,DIM); quad(3,px+24,y+72,16,16,2); text(power+"  |  "+batt,px+48,y+80);
   auto slide=[&](float sy,int icon,float v){ quad(3,px+18,sy-10,20,20,icon); quad(0,px+44,sy-4,208,8,4,DIM,DIM);
    float kx=px+56+v*184; quad(0,px+44,sy-4,kx-px-44,8,4,CYAN,{.55f,.3f,1,1});
    quad(0,kx-12,sy-12,24,24,12,WHITE,{.75f,.8f,.95f,1}); };
   slide(y+126,3,bright); slide(y+166,4,vol); alphaAll=1; }

  // GlosBar: 32 px glass inside a 64 px animation zone
  if(hide.x<43){ glass(tx[1],barX,barY,total,32,14);
   float x=barX+8;
   for(auto& a:apps){ float s=a.size.x, y=barY+29-s+a.hop.x;
    quad(6,x-12,y-10,s+24,s+28,s*.28f,{0,0,0,.4f});
    quad(0,x,y,s,s,s*.3f,a.c,{a.c.r*.45f,a.c.g*.3f,a.c.b*.75f,1});
    text(a.name.substr(0,1),x+s/2,y+s/2,s/24,1);
    if(a.open)quad(0,x+s/2-2,barY+29,4,3,1.5f,CYAN,CYAN);
    if(dockZone&&!menu.on&&mx>=x-4&&mx<x+s+4){ float tw=a.name.size()*8+20;
     quad(0,x+s/2-tw/2,y-28,tw,22,11,{.08f,.06f,.2f,.9f},{.08f,.06f,.2f,.9f}); text(a.name,x+s/2,y-17,1,1); }
    x+=s+8; } }
  if(menu.on){ float s=menu.s.x, w=190*(.85f+.15f*s), h=(menu.items.size()*28+12)*(.85f+.15f*s); alphaAll=min(1.f,s*1.5f);
   glass(tx[1],menu.x,menu.y,w,h,14,.55f);
   for(size_t i=0;i<menu.items.size();i++){ float y=menu.y+6+i*28;
    if(in(menu.x,y,w,28))quad(0,menu.x+6,y+2,w-12,24,8,CYAN,{.45f,.3f,1,1});
    text(menu.items[i].first,menu.x+16,y+14); }
   alphaAll=1; }

  // cursor with a spring-like light trail
  float px0=mx,py0=my;
  for(int i=0;i<7;i++){ float k=min(1.f,dt*(34-i*3)); trx[i]+=(px0-trx[i])*k; try_[i]+=(py0-try_[i])*k; px0=trx[i];py0=try_[i];
   if(hypotf(mx-trx[i],my-try_[i])>1.5f){anim=true; float r=9-i; quad(0,trx[i]+3-r/2,try_[i]+5-r/2,r,r,r/2,{.3f,.9f,1,.5f-i*.06f},{.8f,.3f,1,.5f-i*.06f});} }
  quad(4,mx-10,my-10,42,42);

  if(shot){ ++frame;
   if(frame==1){mx=W/2.f-30;my=H-24;}
   if(frame==90||frame==180){
    std::vector<unsigned char> buf(W*H*4),out(W*H*4); glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,buf.data());
    for(int y=0;y<H;y++)std::copy_n(&buf[(H-1-y)*W*4],W*4,&out[y*W*4]);
    SDL_Surface* s=SDL_CreateRGBSurfaceWithFormatFrom(out.data(),W,H,32,W*4,SDL_PIXELFORMAT_RGBA32);
    SDL_SaveBMP(s,frame==90?"desktop.bmp":"genie.bmp"); SDL_FreeSurface(s);
    if(frame==180)running=false;
    else{ qsOn=false; mx=900; my=420; apps[2].mini=true; } }
   // freeze the second capture halfway through the genie
   if(frame>90&&apps[2].g>.56f){apps[2].g=.56f;dirty=true;}
  }
  SDL_GL_SwapWindow(win);
 }
 SDL_Quit(); return 0;
}
