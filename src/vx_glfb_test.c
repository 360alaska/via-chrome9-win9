/* VXGLFB v1.0 (driver .888, CRITIQUE_R15C_888 R10-300): a lit display list in GL_FEEDBACK mode returns Mesa's lit colours.
 * Before .888 the OpenGL driver's SSE pass decided on the state before it was translated and ran in every render mode: it built the
 * list's vertices itself and skipped Mesa's lighting, so a list drawn in feedback (or one drawn just after a state change that turns the
 * software fallback on) came back with the unlit vertex colours.
 * The test: one white directional light, the material's diffuse blue (0, 0, 1), the vertex colour red (1, 0, 0) with GL_COLOR_MATERIAL
 * off; a triangle with normals facing the light in a display list. Drawn once in GL_RENDER, then in GL_FEEDBACK (GL_3D_COLOR) three times
 * (the third after a blend change). Every fed-back colour must be the lit one (blue > 0.5, red < 0.1), not the unlit red; the drawn
 * picture's centre pixel must be blue too. Writes VXGLFB.LOG beside the program; the last line says PASSED or FAILED. */
#include <windows.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <GL/gl.h>

static FILE *logf;static int fails;
static void say(const char *f,...) {va_list a;va_start(a,f);vprintf(f,a);va_end(a);if(logf){va_start(a,f);vfprintf(logf,f,a);va_end(a);fflush(logf);}}
static LRESULT CALLBACK wp(HWND h,UINT m,WPARAM w,LPARAM l) {if(m==WM_ERASEBKGND)return 1;return DefWindowProcA(h,m,w,l);}

static void scene_state(void) {
 static const GLfloat white[4]={1,1,1,1},black[4]={0,0,0,1},dir[4]={0,0,1,0},blue[4]={0,0,1,1};
 glEnable(GL_LIGHTING);glEnable(GL_LIGHT0);glDisable(GL_COLOR_MATERIAL);
 glLightfv(GL_LIGHT0,GL_DIFFUSE,white);glLightfv(GL_LIGHT0,GL_AMBIENT,black);glLightfv(GL_LIGHT0,GL_SPECULAR,black);glLightfv(GL_LIGHT0,GL_POSITION,dir);
 glLightModelfv(GL_LIGHT_MODEL_AMBIENT,black);
 glMaterialfv(GL_FRONT_AND_BACK,GL_DIFFUSE,blue);glMaterialfv(GL_FRONT_AND_BACK,GL_AMBIENT,black);glMaterialfv(GL_FRONT_AND_BACK,GL_SPECULAR,black);glMaterialfv(GL_FRONT_AND_BACK,GL_EMISSION,black);
}
/* the feedback buffer's colours: GL_3D_COLOR gives x y z r g b a a vertex; a polygon token, the count, then the vertices */
static int check_feedback(const GLfloat *fb,GLint n,const char *what) {
 GLint i=0,verts=0,bad=0;
 while(i<n){const GLint tok=(GLint)fb[i++];
  if(tok==GL_POLYGON_TOKEN){GLint c=(GLint)fb[i++],k;for(k=0;k<c&&i+7<=n;k++,i+=7){const GLfloat r=fb[i+3],g=fb[i+4],b=fb[i+5];verts++;
    if(!(b>0.5F&&r<0.1F)){bad++;if(bad<=3)say("  %s: vertex %d colour %.3f %.3f %.3f (want lit blue, not the vertex's red)\n",what,(int)verts,r,g,b);}}}
  else if(tok==GL_PASS_THROUGH_TOKEN)i++;
  else break;}
 say("%s: %d vertices fed back, %d not lit: %s\n",what,(int)verts,(int)bad,(verts>=3&&!bad)?"ok":"WRONG");
 return verts>=3&&!bad;
}

int main(void) {
 char path[MAX_PATH],*p;WNDCLASSA wc;HWND w;HDC dc;HGLRC rc;PIXELFORMATDESCRIPTOR pf;int f,k;GLuint list;static GLfloat fb[4096];GLint n;GLubyte px[4];
 GetModuleFileNameA(0,path,MAX_PATH);p=strrchr(path,'\\');strcpy(p?p+1:path,"VXGLFB.LOG");logf=fopen(path,"w");
 say("VXGLFB v1.0 (driver .888, R10-300): a lit display list in GL_FEEDBACK returns the lit colours\n");
 memset(&wc,0,sizeof(wc));wc.lpfnWndProc=wp;wc.hInstance=GetModuleHandle(0);wc.lpszClassName="VXGLFB";RegisterClassA(&wc);
 w=CreateWindowA("VXGLFB","VXGLFB",WS_OVERLAPPED|WS_CAPTION|WS_VISIBLE,40,40,264,284,0,0,wc.hInstance,0);dc=GetDC(w);
 memset(&pf,0,sizeof(pf));pf.nSize=sizeof(pf);pf.nVersion=1;pf.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;pf.iPixelType=PFD_TYPE_RGBA;pf.cColorBits=16;pf.cDepthBits=16;
 f=ChoosePixelFormat(dc,&pf);
 if(!f||!SetPixelFormat(dc,f,&pf)||!(rc=wglCreateContext(dc))||!wglMakeCurrent(dc,rc)){say("no OpenGL context\nFAILED\n");if(logf)fclose(logf);return 1;}
 say("GL_RENDERER %s, GL_VERSION %s\n",(const char*)glGetString(GL_RENDERER),(const char*)glGetString(GL_VERSION));
 glViewport(0,0,256,256);glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(-1,1,-1,1,-1,1);glMatrixMode(GL_MODELVIEW);glLoadIdentity();
 glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);scene_state();
 list=glGenLists(1);glNewList(list,GL_COMPILE);
 glBegin(GL_TRIANGLES);glColor3f(1,0,0);
 for(k=0;k<3;k++){static const GLfloat v[3][2]={{-0.8F,-0.8F},{0.8F,-0.8F},{0.0F,0.8F}};glNormal3f(0,0,1);glVertex3f(v[k][0],v[k][1],0);}
 glEnd();glEndList();
 glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);glCallList(list);glFinish();
 glReadBuffer(GL_BACK);glReadPixels(128,100,1,1,GL_RGBA,GL_UNSIGNED_BYTE,px);
 {const int ok=px[2]>128&&px[0]<26;say("GL_RENDER: the centre pixel %02X %02X %02X (want blue): %s\n",px[0],px[1],px[2],ok?"ok":"WRONG");if(!ok)fails++;}
 SwapBuffers(dc);
 for(k=0;k<3;k++){char what[64];
  if(k==2){glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);} /* a state change just before the feedback draw (translated late before .888) */
  glFeedbackBuffer(4096,GL_3D_COLOR,fb);glRenderMode(GL_FEEDBACK);glCallList(list);n=glRenderMode(GL_RENDER);
  sprintf(what,"GL_FEEDBACK %d%s",k+1,k==2?" (after a blend change)":"");
  if(n<=0){say("%s: no feedback (%d) WRONG\n",what,(int)n);fails++;continue;}
  if(!check_feedback(fb,n,what))fails++;}
 glDeleteLists(list,1);wglMakeCurrent(0,0);wglDeleteContext(rc);ReleaseDC(w,dc);DestroyWindow(w);
 say("%s\n",fails?"FAILED":"PASSED");if(logf)fclose(logf);return fails?1:0;
}
