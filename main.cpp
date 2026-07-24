#include <GL/glut.h>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <sstream>
#include <string>
#include <cmath>
#include <windows.h>
using namespace std;

enum State { MENU, PLAYING, PAUSED, HELP, ABOUT, SETTINGS };
State state = MENU;

const int N=9, O=4;
struct Plat { float x,y,w; } p[N];
struct Obs  { float x,y,w,h; } o[O];

float bx=0, by=0.3f, br=0.05f, vy=0, grav=0.0015f;
int score=0, hs=0, lives=3, hover=-1;
bool over=false;

void hitSnd()  { Beep(300,80); }
void overSnd() { Beep(150,400); }

void loadHS(){ ifstream f("hs.txt"); if(f.is_open()) f>>hs; }
void saveHS(){ ofstream f("hs.txt"); f<<hs; }

string str(int n){ stringstream s; s<<n; return s.str(); }

/* FIX 1: removed range-based for, use index loop */
void txt(float x, float y, string s, void* font=GLUT_BITMAP_HELVETICA_18)
{
    glRasterPos2f(x,y);
    for(int i=0;i<(int)s.size();i++)
        glutBitmapCharacter(font, s[i]);
}

void bg(float r1,float g1,float b1,float r2,float g2,float b2)
{
    glBegin(GL_QUADS);
    glColor3f(r1,g1,b1); glVertex2f(-1,1); glVertex2f(1,1);
    glColor3f(r2,g2,b2); glVertex2f(1,-1); glVertex2f(-1,-1);
    glEnd();
}

void stars()
{
    srand(42); glColor3f(1,1,1); glPointSize(2);
    glBegin(GL_POINTS);
    for(int i=0;i<60;i++)
        glVertex2f(-1+(rand()%200)/100.0f, -1+(rand()%200)/100.0f);
    glEnd(); glPointSize(1); srand(time(NULL));
}

void panel(float cx,float cy,float hw,float hh,float r,float g,float b)
{
    glColor3f(0,0,0);
    glBegin(GL_QUADS);
    glVertex2f(cx-hw+.02f,cy-hh-.02f); glVertex2f(cx+hw+.02f,cy-hh-.02f);
    glVertex2f(cx+hw+.02f,cy+hh-.02f); glVertex2f(cx-hw+.02f,cy+hh-.02f);
    glEnd();
    glColor3f(r*.2f,g*.2f,b*.2f);
    glBegin(GL_QUADS);
    glVertex2f(cx-hw,cy-hh); glVertex2f(cx+hw,cy-hh);
    glVertex2f(cx+hw,cy+hh); glVertex2f(cx-hw,cy+hh);
    glEnd();
    glColor3f(r,g,b); glLineWidth(2.5f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(cx-hw,cy-hh); glVertex2f(cx+hw,cy-hh);
    glVertex2f(cx+hw,cy+hh); glVertex2f(cx-hw,cy+hh);
    glEnd(); glLineWidth(1);
}

void overlay(float a)
{
    glColor4f(0,0,0,a);
    glBegin(GL_QUADS);
    glVertex2f(-1,-1); glVertex2f(1,-1);
    glVertex2f(1,1);   glVertex2f(-1,1);
    glEnd();
}

/* FIX 2: removed auto lambda, use plain inline math */
void heart(float cx,float cy,float sz)
{
    const float PI=3.14159f;
    int SEG=80;

    // Shadow
    glColor3f(.4f,0,.1f);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx+.005f, cy-.005f);
    for(int i=0;i<=SEG;i++){
        float t=-PI+2*PI*i/SEG;
        float hx=16*sin(t)*sin(t)*sin(t)/17.0f;
        float hy=(13*cos(t)-5*cos(2*t)-2*cos(3*t)-cos(4*t))/17.0f;
        glVertex2f(cx+.005f+hx*sz, cy-.005f+hy*sz);
    }
    glEnd();

    // Main heart
    glColor3f(1,.15f,.3f);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx, cy);
    for(int i=0;i<=SEG;i++){
        float t=-PI+2*PI*i/SEG;
        float hx=16*sin(t)*sin(t)*sin(t)/17.0f;
        float hy=(13*cos(t)-5*cos(2*t)-2*cos(3*t)-cos(4*t))/17.0f;
        glVertex2f(cx+hx*sz, cy+hy*sz);
    }
    glEnd();
}

void initGame()
{
    for(int i=0;i<N;i++){
        p[i].w=.25f;
        p[i].x=-0.8f+(rand()%160)/100.0f;
        p[i].y=-1.0f+i*.22f;
    }
    for(int i=0;i<O;i++){
        o[i].w=.18f; o[i].h=.05f;
        o[i].y=-0.8f+i*(1.6f/O);
        o[i].x=-0.85f+(rand()%140)/100.0f;
    }
    bx=0; by=0.3f; vy=0; score=0; lives=3; over=false;
}

void loseLife()
{
    lives--; hitSnd(); bx=0; by=0.3f; vy=0;
    if(lives<=0){
        lives=0; over=true;
        if(score>hs) hs=score;
        saveHS(); overSnd();
    }
}

void drawBall()
{
    glColor3f(.1f,.4f,.9f);
    glPushMatrix(); glTranslatef(bx,by,0); glutSolidSphere(br+.008f,20,20); glPopMatrix();
    glColor3f(.4f,.8f,1);
    glPushMatrix(); glTranslatef(bx,by,0); glutSolidSphere(br,20,20); glPopMatrix();
    glColor3f(.9f,1,1);
    glPushMatrix(); glTranslatef(bx+.015f,by+.015f,0); glutSolidSphere(br*.3f,10,10); glPopMatrix();
}

void drawPlats()
{
    for(int i=0;i<N;i++){
        glBegin(GL_QUADS);
        glColor3f(.1f,.8f,.3f);
        glVertex2f(p[i].x,p[i].y); glVertex2f(p[i].x+p[i].w,p[i].y);
        glColor3f(.2f,1,.4f);
        glVertex2f(p[i].x+p[i].w,p[i].y+.03f); glVertex2f(p[i].x,p[i].y+.03f);
        glEnd();
    }
}

void drawObs()
{
    for(int i=0;i<O;i++){
        glBegin(GL_QUADS);
        glColor3f(.9f,.1f,.1f);
        glVertex2f(o[i].x,o[i].y); glVertex2f(o[i].x+o[i].w,o[i].y);
        glColor3f(1,.4f,.1f);
        glVertex2f(o[i].x+o[i].w,o[i].y+o[i].h); glVertex2f(o[i].x,o[i].y+o[i].h);
        glEnd();
        glColor3f(1,.8f,0); glLineWidth(1.5f);
        glBegin(GL_LINE_LOOP);
        glVertex2f(o[i].x,o[i].y); glVertex2f(o[i].x+o[i].w,o[i].y);
        glVertex2f(o[i].x+o[i].w,o[i].y+o[i].h); glVertex2f(o[i].x,o[i].y+o[i].h);
        glEnd(); glLineWidth(1);
        glColor3f(1,1,0);
        txt(o[i].x+o[i].w/2-.01f, o[i].y+.01f, "!", GLUT_BITMAP_HELVETICA_12);
    }
}

void drawHearts()
{
    glColor3f(.5f,.8f,1);
    txt(.60f,.96f,"LIVES",GLUT_BITMAP_HELVETICA_12);
    for(int i=0;i<lives;i++) heart(.92f-i*.13f,.91f,.055f);
}

void doPhysics()
{
    bool on=false;
    for(int i=0;i<N;i++)
        if(bx>=p[i].x-br && bx<=p[i].x+p[i].w+br &&
           by-br<=p[i].y+.03f && by-br>=p[i].y-.02f && vy<0)
        { on=true; by=p[i].y+.03f+br; vy=0; }
    if(!on){ vy-=grav; by+=vy; }
}

void doObsColl()
{
    for(int i=0;i<O;i++)
        if(bx+br>=o[i].x && bx-br<=o[i].x+o[i].w &&
           by+br>=o[i].y && by-br<=o[i].y+o[i].h)
        { o[i].y=2; loseLife(); }
}

void btn(float cy, string lbl, int id)
{
    bool hot=(hover==id);
    float hw=.32f, hh=.05f;
    glBegin(GL_QUADS);
    if(hot) glColor3f(.1f,.5f,1); else glColor3f(.08f,.08f,.25f);
    glVertex2f(-hw,cy-hh); glVertex2f(hw,cy-hh);
    if(hot) glColor3f(.2f,.7f,1); else glColor3f(.12f,.12f,.35f);
    glVertex2f(hw,cy+hh); glVertex2f(-hw,cy+hh);
    glEnd();
    if(hot) glColor3f(.5f,.9f,1); else glColor3f(.3f,.4f,.8f);
    glLineWidth(2);
    glBegin(GL_LINE_LOOP);
    glVertex2f(-hw,cy-hh); glVertex2f(hw,cy-hh);
    glVertex2f(hw,cy+hh);  glVertex2f(-hw,cy+hh);
    glEnd(); glLineWidth(1);
    if(hot) glColor3f(1,1,1); else glColor3f(.8f,.85f,1);
    float tx = -((float)lbl.size()*.028f)/2.0f;
    txt(tx, cy-.018f, lbl, GLUT_BITMAP_TIMES_ROMAN_24);
}

void drawMenu()
{
    bg(.03f,.03f,.18f,0,0,.08f); stars();
    panel(0,.82f,.55f,.1f,.3f,.6f,1);
    glColor3f(.4f,.9f,1);
    txt(-.38f,.79f,"ROLLING BALL GAME",GLUT_BITMAP_TIMES_ROMAN_24);
    glColor3f(.5f,.7f,1);
    txt(-.18f,.67f,"Survive. Jump. Dodge.",GLUT_BITMAP_HELVETICA_12);
    btn(.50f,"START",0); btn(.33f,"HELP",1); btn(.16f,"ABOUT",2);
    btn(-.01f,"SETTINGS",3); btn(-.18f,"EXIT",4);
    glColor3f(.3f,.4f,.6f);
    txt(-.30f,-.92f,"Arrow keys / A D  |  P=pause  M=menu",GLUT_BITMAP_HELVETICA_12);
}

void drawInfo(string title,string l1,string l2,string l3,string l4)
{
    bg(.03f,0,.15f,0,0,.08f); stars();
    panel(0,.25f,.7f,.5f,.3f,.6f,1);
    glColor3f(.4f,.9f,1);
    txt(-.15f,.17f,title,GLUT_BITMAP_TIMES_ROMAN_24);
    glColor3f(.8f,.9f,1);
    txt(-.55f, .04f,l1); txt(-.55f,-.06f,l2);
    txt(-.55f,-.16f,l3); txt(-.55f,-.26f,l4);
    glColor3f(.4f,.7f,1);
    txt(-.28f,-.42f,"Click anywhere to return",GLUT_BITMAP_HELVETICA_12);
}

void drawPlaying()
{
    bg(.02f,.02f,.12f,0,0,.06f); stars();

    // Danger ceiling line
    glColor3f(1,.3f,.3f); glLineWidth(2);
    glBegin(GL_LINES); glVertex2f(-1,.97f); glVertex2f(1,.97f); glEnd();
    glLineWidth(1);
    glColor3f(1,.5f,.5f);
    txt(-.10f,.975f,"DANGER",GLUT_BITMAP_HELVETICA_12);

    drawPlats(); drawObs(); drawBall();

    // Score HUD
    glColor4f(0,0,.15f,.7f);
    glBegin(GL_QUADS);
    glVertex2f(-.97f,.99f); glVertex2f(-.45f,.99f);
    glVertex2f(-.45f,.77f); glVertex2f(-.97f,.77f);
    glEnd();
    glColor3f(.5f,.8f,1);  txt(-.94f,.93f,"SCORE",GLUT_BITMAP_HELVETICA_12);
    glColor3f(1,1,1);      txt(-.94f,.82f,str(score));
    glColor3f(.4f,.6f,.9f); txt(-.65f,.93f,"BEST",GLUT_BITMAP_HELVETICA_12);
    glColor3f(.9f,.8f,.3f); txt(-.65f,.82f,str(hs));

    drawHearts();

    if(over){
        overlay(.65f);
        panel(0,.15f,.52f,.3f,1,.2f,.2f);
        glColor3f(1,.3f,.3f);
        txt(-.22f,.08f,"GAME OVER",GLUT_BITMAP_TIMES_ROMAN_24);
        glColor3f(1,1,.4f);
        txt(-.28f,-.04f,"Score: "+str(score));
        txt(-.28f,-.14f,"Best:  "+str(hs));
        glColor3f(.8f,.85f,1);
        txt(-.28f,-.26f,"R=Restart  M=Menu",GLUT_BITMAP_HELVETICA_12);
    }
}

void drawPaused()
{
    bg(.02f,.02f,.12f,0,0,.06f); stars();
    drawPlats(); drawObs(); drawBall();
    overlay(.6f);
    panel(0,.15f,.42f,.26f,.3f,.6f,1);
    glColor3f(.4f,.9f,1);
    txt(-.13f,.08f,"PAUSED",GLUT_BITMAP_TIMES_ROMAN_24);
    glColor3f(.8f,.85f,1);
    txt(-.32f,-.04f,"P = Resume");
    txt(-.32f,-.14f,"M = Menu    R = Restart");
}

void display()
{
    glClear(GL_COLOR_BUFFER_BIT);
    if     (state==MENU)     drawMenu();
    else if(state==HELP)     drawInfo("HOW TO PLAY",
                                      "A/D or LEFT/RIGHT = move ball",
                                      "Stay on GREEN platforms",
                                      "Avoid RED obstacles (-1 life)",
                                      "P=Pause  M=Menu  R=Restart");
    else if(state==ABOUT)    drawInfo("ABOUT",
                                      "Rolling Ball Game v2.1",
                                      "Built with OpenGL / GLUT","","");
    else if(state==SETTINGS) drawInfo("SETTINGS","Sound: ON","Difficulty: Normal","","");
    else if(state==PLAYING)  drawPlaying();
    else if(state==PAUSED)   drawPaused();
    glutSwapBuffers();
}

void update(int)
{
    if(state==PLAYING && !over){
        for(int i=0;i<N;i++){
            p[i].y+=.003f;
            if(p[i].y>1.05f){
                p[i].y=-1.1f;
                p[i].x=-0.8f+(rand()%140)/100.0f;
                score++;
            }
        }
        for(int i=0;i<O;i++){
            o[i].y+=.003f;
            if(o[i].y>1.05f){
                o[i].y=-1.1f;
                o[i].x=-0.85f+(rand()%140)/100.0f;
            }
        }
        doPhysics();
        doObsColl();
        if(by>0.97f || by<-1.05f) loseLife();
        if(score>hs) hs=score;
    }
    glutPostRedisplay();
    glutTimerFunc(16,update,0);
}

void checkHover(float my)
{
    hover=-1;
    if     (my> .44f&&my< .56f) hover=0;
    else if(my> .27f&&my< .39f) hover=1;
    else if(my> .10f&&my< .22f) hover=2;
    else if(my>-.07f&&my< .05f) hover=3;
    else if(my>-.24f&&my<-.12f) hover=4;
}

void mouse(int b,int st,int x,int y)
{
    float my=1-(y/600.0f)*2;
    checkHover(my);
    if(state==MENU){
        if(b==GLUT_LEFT_BUTTON&&st==GLUT_DOWN){
            if(hover==0){ initGame(); state=PLAYING; }
            else if(hover==1) state=HELP;
            else if(hover==2) state=ABOUT;
            else if(hover==3) state=SETTINGS;
            else if(hover==4) exit(0);
        }
    } else if(b==GLUT_LEFT_BUTTON&&st==GLUT_DOWN) state=MENU;
}

void motion(int x,int y)
{
    checkHover(1-(y/600.0f)*2);
    glutPostRedisplay();
}

void specialKeys(int key,int,int)
{
    if(state!=PLAYING||over) return;
    if(key==GLUT_KEY_LEFT)  { bx-=.06f; if(bx<-1) bx=-1; }
    if(key==GLUT_KEY_RIGHT) { bx+=.06f; if(bx> 1) bx= 1; }
}

void keyboard(unsigned char key,int,int)
{
    if(state==PLAYING&&!over){
        if(key=='a'||key=='A'){ bx-=.06f; if(bx<-1) bx=-1; }
        if(key=='d'||key=='D'){ bx+=.06f; if(bx> 1) bx= 1; }
    }
    if(key=='p'||key=='P') state=(state==PLAYING)?PAUSED:PLAYING;
    if(key=='m'||key=='M') state=MENU;
    if(key=='r'||key=='R'){ initGame(); state=PLAYING; }
}

void init()
{
    glClearColor(0,0,0,1);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    gluOrtho2D(-1,1,-1,1);
    srand(time(NULL));
    loadHS();
    initGame();
}

int main(int argc,char** argv)
{
    glutInit(&argc,argv);
    glutInitDisplayMode(GLUT_DOUBLE|GLUT_RGB);
    glutInitWindowSize(800,600);
    glutCreateWindow("FALLING BALL GAME");
    init();
    glutDisplayFunc(display);
    glutMouseFunc(mouse);
    glutPassiveMotionFunc(motion);
    glutSpecialFunc(specialKeys);
    glutKeyboardFunc(keyboard);
    glutTimerFunc(16,update,0);
    glutMainLoop();
}
