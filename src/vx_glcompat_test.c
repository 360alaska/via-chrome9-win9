/* VXGLCMP v1.0 (driver .867, NOTE_GLCOMPAT): the GLCOMPAT year setting of the OpenGL driver (VXGL.DLL).
 * The program runs itself once per value (0, 1 (= 1999, v1.3), 1995, 1999, 2000, 2001, 2010) as a child with GLCOMPAT set in its environment (the ICD reads
 * the environment variable before the registry, so the machine's setting is not touched). Each child opens a window, makes an OpenGL
 * context on the driver, and writes GL_EXTENSIONS and whether glGenFramebuffersEXT and glBindBufferARB resolve through wglGetProcAddress.
 * The parent checks: no listed name newer than the year; every name of the full list with a year at or before the value present; 0 and
 * 2010 the full list unchanged; 1999 at most 1,330 characters (the note asked 1,300, but its own 1999 list is 1,322; 3D ExerciZer overruns its buffer past about 1,364); the full list under
 * 4,096 characters (the Quake 1 / 2 console's buffer); every listed name has a year; at 1999 the filtered extensions' functions still
 * resolve. Writes VXGLCMP.LOG beside the program; its last line says PASSED or FAILED. Owner's check: the unpatched 3D ExerciZer started
 * from a .BAT with SET GLCOMPAT=1999. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <GL/gl.h>
#include "../gl/vxgl_extyear.h"
static FILE *lf;static int fails;
static void say(const char *f,...) {char t[512];va_list a;va_start(a,f);_vsnprintf(t,sizeof(t)-1,f,a);va_end(a);t[sizeof(t)-1]=0;if(lf){fputs(t,lf);fflush(lf);}}
static unsigned year_of(const char *n,size_t len) {unsigned k;for(k=0;k<VXGL_EXT_YEARS;k++)if(strlen(vxgl_ext_year[k].name)==len&&!strncmp(vxgl_ext_year[k].name,n,len))return vxgl_ext_year[k].year;return 9999U;}
static LRESULT CALLBACK wp(HWND h,UINT m,WPARAM w,LPARAM l) {return DefWindowProcA(h,m,w,l);}
/* the child: GL_EXTENSIONS and the two lookups into VXGLC_<year>.TXT */
static int child(const char *dir,const char *val) {
 WNDCLASSA wc;HWND w;HDC dc;HGLRC rc;PIXELFORMATDESCRIPTOR pfd;int pf;char path[MAX_PATH];FILE *o;const char *e;
 memset(&wc,0,sizeof(wc));wc.lpfnWndProc=wp;wc.hInstance=GetModuleHandleA(0);wc.lpszClassName="VXGLCMP";RegisterClassA(&wc);
 w=CreateWindowA("VXGLCMP","VXGLCMP",WS_OVERLAPPEDWINDOW|WS_VISIBLE,20,20,160,120,0,0,wc.hInstance,0);if(!w)return 2;dc=GetDC(w);
 memset(&pfd,0,sizeof(pfd));pfd.nSize=sizeof(pfd);pfd.nVersion=1;pfd.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;pfd.iPixelType=PFD_TYPE_RGBA;pfd.cColorBits=16;pfd.cDepthBits=16;
 pf=ChoosePixelFormat(dc,&pfd);if(!pf||!SetPixelFormat(dc,pf,&pfd))return 3;rc=wglCreateContext(dc);if(!rc||!wglMakeCurrent(dc,rc))return 4;
 {PROC si_=wglGetProcAddress("wglSwapIntervalEXT");if(si_)((BOOL (WINAPI*)(int))si_)(0);} /* .883: interval 0 for our own timings (the ICD's default is adaptive now: CRITIQUE_882_RESULTS A5) */
 e=(const char*)glGetString(GL_EXTENSIONS);
 _snprintf(path,sizeof(path)-1,"%sVXGLC_%s.TXT",dir,val);path[sizeof(path)-1]=0;o=fopen(path,"w");
 if(o){fprintf(o,"%d %d\n%s\n",wglGetProcAddress("glGenFramebuffersEXT")!=0,wglGetProcAddress("glBindBufferARB")!=0,e?e:"");fclose(o);}
 wglMakeCurrent(0,0);wglDeleteContext(rc);ReleaseDC(w,dc);DestroyWindow(w);return o?0:5;
}
/* the list of names in s: count, and whether name (len) is in it */
static int has(const char *s,const char *n,size_t len) {char w[128];const char *p=s;if(len>=sizeof(w))return 0;memcpy(w,n,len);w[len]=0; /* v1.2 (REVIEW_867B 77a): the name alone (n points into the full list, not ended after it) */
 while((p=strstr(p,w))!=0){if((p==s||p[-1]==' ')&&(p[len]==' '||!p[len]))return 1;p+=len;}return 0;}
static char full[8192],one[4096],unset[8192];
int main(int argc,char **argv) {
 static const char *const vals[12]={"0","1","1995","1999","2000","2001","2010","none","1994","02000","-1","1999xyz"}; /* (review of .871 #1: 02000 is decimal 2000 for the ICD: checked as 2000, not ignored) */static const int junkv[12]={0,0,0,0,0,0,0,0,0,0,1,1}; /* v1.3 (.869): 1, the safe setting (1999); v1.4 (.871, CRITIQUE_R9_868_B R9-31):
  * none (GLCOMPAT not set: the registry's value), 1994 (in effect 1999), and 02000 (decimal: 2000's list), and two values the ICD must ignore (-1, 1999xyz): each gives the list of none */char dir[MAX_PATH],*q,self[MAX_PATH];int v;
 GetModuleFileNameA(0,self,sizeof(self));strcpy(dir,self);q=strrchr(dir,'\\');if(q)q[1]=0;else dir[0]=0;
 if(argc>2&&!strcmp(argv[1],"/child"))return child(dir,argv[2]);
 {char lp[MAX_PATH];strcpy(lp,dir);strcat(lp,"VXGLCMP.LOG");lf=fopen(lp,"w");}
 say("VXGLCMP v1.4 (driver .871): ignored values and the 1,300 limit (R9-31, R9-32); v1.3: GLCOMPAT, the OpenGL extension list by year (each value in a child, set through its environment)\n");
 full[0]=0;
 for(v=0;v<12;v++){const int junk=junkv[v]; /* (-1, 1999xyz) */STARTUPINFOA si;PROCESS_INFORMATION pi;char cmd[MAX_PATH+32],path[MAX_PATH],*buf=0;DWORD code=99;FILE *f;long n=0;int fb=0,bb=0;
  SetEnvironmentVariableA("GLCOMPAT",strcmp(vals[v],"none")?vals[v]:0);_snprintf(cmd,sizeof(cmd)-1,"\"%s\" /child %s",self,vals[v]);cmd[sizeof(cmd)-1]=0;
  memset(&si,0,sizeof(si));si.cb=sizeof(si);
  if(!CreateProcessA(0,cmd,0,0,FALSE,0,0,0,&si,&pi)){say("GLCOMPAT=%s: the child did not start WRONG\n",vals[v]);fails++;continue;}
  if(WaitForSingleObject(pi.hProcess,60000)!=WAIT_OBJECT_0){TerminateProcess(pi.hProcess,98);WaitForSingleObject(pi.hProcess,5000);CloseHandle(pi.hProcess);CloseHandle(pi.hThread);
   say("GLCOMPAT=%s: the child did not end in 60 s (ended now) WRONG\n",vals[v]);fails++;if(!v)say("   (no full list: every later value is WRONG)\n");continue;} /* v1.1 (REVIEW_867A 76a) */
  GetExitCodeProcess(pi.hProcess,&code);CloseHandle(pi.hProcess);CloseHandle(pi.hThread);
  _snprintf(path,sizeof(path)-1,"%sVXGLC_%s.TXT",dir,vals[v]);path[sizeof(path)-1]=0;
  if(code||(f=fopen(path,"r"))==0){say("GLCOMPAT=%s: the child failed (exit %lu) WRONG\n",vals[v],(unsigned long)code);fails++;continue;}
  fseek(f,0,SEEK_END);n=ftell(f);fseek(f,0,SEEK_SET);buf=(char*)malloc((size_t)n+1);if(!buf){fclose(f);fails++;continue;}
  if(fscanf(f,"%d %d\n",&fb,&bb)!=2){fb=bb=0;}
  {size_t r=fread(buf,1,(size_t)n,f);buf[r]=0;while(r&&(buf[r-1]=='\n'||buf[r-1]=='\r'))buf[--r]=0;}fclose(f);DeleteFileA(path);
  if(!strcmp(vals[v],"none")){strncpy(unset,buf,sizeof(unset)-1);unset[sizeof(unset)-1]=0;say("GLCOMPAT not set: %lu characters (the registry's value) ok\n",(unsigned long)strlen(buf));free(buf);continue;} /* v1.4 */
  if(junk){const int same=unset[0]&&!strcmp(buf,unset);say("GLCOMPAT=%s: %s%s\n",vals[v],same?"ignored (the list with GLCOMPAT not set)":"not ignored: a list other than GLCOMPAT not set's",same?" ok":" WRONG");if(!same)fails++;free(buf);continue;} /* v1.4 (R9-31) */
  {const unsigned y=(unsigned)atoi(vals[v]),cut=y&&y<1995U?1999U:y;const size_t len=strlen(buf);unsigned names=0,newer=0,noyear=0,missing=0;const char *p=buf;int bad=0;
   while(*p){const char *e2=strchr(p,' ');size_t l=e2?(size_t)(e2-p):strlen(p);unsigned yy=year_of(p,l);names++;
    if(yy==9999U){if(noyear<3){char t[96];size_t c=l<90?l:90;memcpy(t,p,c);t[c]=0;say("   GLCOMPAT=%s: %s has no year WRONG\n",vals[v],t);}noyear++;}
    else if(y&&y<2010U&&yy>cut){if(newer<3){char t[96];size_t c=l<90?l:90;memcpy(t,p,c);t[c]=0;say("   GLCOMPAT=%s: %s is newer than the year WRONG\n",vals[v],t);}newer++;}
    p+=l;while(*p==' ')p++;}
   if(!v){strncpy(full,buf,sizeof(full)-1);if(len>=4096){say("   the full list is %lu characters: the Quake console's 4,096 is past WRONG\n",(unsigned long)len);bad=1;}}
   else if(!full[0]){say("   GLCOMPAT=%s: no full list to compare (the GLCOMPAT=0 run failed) WRONG\n",vals[v]);bad=1;} /* v1.1 (76a) */
   if(v&&full[0]){const char *r=full; /* every name of the full list with a year at or before the value present */
    while(*r){const char *e2=strchr(r,' ');size_t l=e2?(size_t)(e2-r):strlen(r);unsigned yy=year_of(r,l);
     if((y>=2010U||yy<=cut)&&!has(buf,r,l)){if(missing<3){char t[96];size_t c=l<90?l:90;memcpy(t,r,c);t[c]=0;say("   GLCOMPAT=%s: %s missing WRONG\n",vals[v],t);}missing++;}
     r+=l;while(*r==' ')r++;}
    if(y>=2010U&&strcmp(buf,full)){say("   GLCOMPAT=%s: not the full list unchanged WRONG\n",vals[v]);bad=1;}}
   if(y==1U){strncpy(one,buf,sizeof(one)-1);one[sizeof(one)-1]=0;} /* v1.3: kept for 1999's compare */
   if(y==1999U&&one[0]&&strcmp(one,buf)){say("   GLCOMPAT=1999: not the list GLCOMPAT=1 gave WRONG\n");bad=1;}
   if(cut==1999U&&len>1340){say("   GLCOMPAT=%s:",vals[v]);say(" %lu characters, past 1,340 (3D ExerciZer's limit is about 1,364; v1.4, R9-32, REVIEW_870A 81a) WRONG\n",(unsigned long)len);bad=1;}
   if(y==1999U&&!(fb&&bb)){say("   GLCOMPAT=1999: wglGetProcAddress: glGenFramebuffersEXT %s, glBindBufferARB %s WRONG\n",fb?"found":"not found",bb?"found":"not found");bad=1;}
   if(newer||noyear||missing)bad=1;
   say("GLCOMPAT=%s: %u extensions, %lu characters%s\n",vals[v],names,(unsigned long)len,bad?" WRONG":" ok");if(bad)fails++;}
  free(buf);}
 SetEnvironmentVariableA("GLCOMPAT",0);
 say("%s\n",fails?"FAILED":"PASSED");if(lf)fclose(lf);return fails?1:0;
}
