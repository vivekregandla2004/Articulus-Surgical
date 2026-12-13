#include "model.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <GL/glut.h>

static_assert(sizeof(void*) == 4, "Build for Win32/x86");
namespace {
using namespace art;
constexpr int width = 1000, height = 740;
constexpr double pitch = 32, left = 44, top = 72;
constexpr double boardSize = side*pitch;
struct Color { float r,g,b; };
const Color ink = {.08f,.14f,.24f}, muted = {.32f,.39f,.48f};
const Color blue = {.02f,.32f,.91f}, red = {.89f,.16f,.19f};
const Color gray = {.61f,.65f,.71f}, white = {1,1,1};
const Color light = {.90f,.93f,.97f};

void color(Color c) { glColor3f(c.r,c.g,c.b); }
void box(double x, double y, double w, double h, Color c) {
    color(c);
    glRectd(x,y,x+w,y+h);
}
void label(int x, int y, const std::string& s, Color c, bool large = false) {
    color(c);
    glRasterPos2i(x,y);
    for (unsigned char ch : s)
        glutBitmapCharacter(large ? GLUT_BITMAP_HELVETICA_18 : GLUT_BITMAP_HELVETICA_12,ch);
}
std::string number(double v) {
    char buf[64];
    std::snprintf(buf,sizeof buf,"%.2f",v);
    return buf;
}
Point canvas(Point p) { return {left+(p.x+.5)*pitch,top+(p.y+.5)*pitch}; }
void dot(Point p, double r, Color c) {
    color(c);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2d(p.x,p.y);
    for (int i=0; i<=24; ++i) {
        const double t = 2*pi*i/24;
        glVertex2d(p.x+r*std::cos(t),p.y+r*std::sin(t));
    }
    glEnd();
}

struct View {
    double scale = 1, dx = 0, dy = 0;
    int pixelsHigh = height;
    void resize(int w, int h) {
        pixelsHigh = h;
        scale = std::max(.01,std::min(double(w)/width,double(h)/height));
        dx = (w-width*scale)/2;
        dy = (h-height*scale)/2;
        glViewport(0,0,w,h);
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glOrtho(0,w,h,0,-1,1);
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        glTranslated(dx,dy,0);
        glScaled(scale,scale,1);
    }
    Point grid(int x, int y) const {
        return {((x-dx)/scale-left)/pitch-.5, ((y-dy)/scale-top)/pitch-.5};
    }
    void clipBoard() const {
        glEnable(GL_SCISSOR_TEST);
        glScissor(int(dx+left*scale),int(pixelsHigh-dy-(top+boardSize)*scale),
                  int(boardSize*scale),int(boardSize*scale));
    }
};

// GLUT accepts plain function pointers. Only the callback bridge needs shared state.
Model& model() {
#ifdef FIT_PROGRAM
    static Model app(true);
#else
    static Model app(false);
#endif
    return app;
}
View& view() { static View v; return v; }

void ring(Point center, double radius, Color c, double thickness,
          double minor = 0, double angle = 0) {
    if (radius <= 0) return;
    const Point p = canvas(center);
    const double r = radius*pitch;
    const double b = minor>0 ? minor*pitch : r;
    const int count = std::max(64,int(6*std::sqrt(r*view().scale)));
    // A strip gives a predictable stroke even on drivers with 1px line limits.
    color(c);
    glPushMatrix();
    glTranslated(p.x,p.y,0);
    glRotated(angle*180/pi,0,0,1);
    glBegin(GL_TRIANGLE_STRIP);
    for (int i=0; i<=count; ++i) {
        const double t = 2*pi*i/count, x = std::cos(t), y = std::sin(t);
        const double offset = std::min(thickness,b)*.5/std::hypot(b*x,r*y);
        for (double sign : {-1.,1.})
            glVertex2d(r*x+sign*offset*b*x,b*y+sign*offset*r*y);
    }
    glEnd();
    glPopMatrix();
}

void panel(const Model& m) {
    const int x = 734;
    label(x,104,"CONTROLS",muted);
    label(x,140,m.fitting ? "Click to toggle points" : "Drag to draw a circle",ink,true);
    label(x,167,m.fitting ? "G    Fit circle" : "Release to rasterize",muted);
    if (m.fitting) label(x,191,"E    Fit ellipse",muted);
    label(x,215,"C    Clear grid",muted);
    label(x,239,"Esc    Exit",muted);
    box(x,264,228,1,light);
    label(x,298,"GRID POINTS",muted);
    label(x,331,std::to_string(std::count(m.marks.begin(),m.marks.end(),true))+" / 400",ink,true);
    if (!m.message.empty()) label(x,366,m.message,red,true);
    if (m.visible || m.dragging) {
        const Point p = m.elliptical ? m.ellipse.center : m.circle.center;
        label(x,405,"Center     ("+number(p.x)+", "+number(p.y)+")",ink);
        if (m.elliptical) {
            label(x,432,"Semi-axes   "+number(m.ellipse.major)+" / "+number(m.ellipse.minor),blue);
            label(x,459,"Angle       "+number(m.ellipse.angle*180/pi)+" deg",ink);
        } else label(x,432,"Radius     "+number(m.circle.radius),blue,true);
        if (!m.fitting && m.band.count) {
            label(x,462,"Inner        "+number(m.band.inner),red);
            label(x,486,"Outer       "+number(m.band.outer),red);
        }
    }
    box(x,548,228,1,light);
    label(x,580,"LEGEND",muted);
    dot({744,609},5,blue);
    label(x+28,614,m.fitting ? "Selected points" : "Nearest points",ink);
    box(x,638,20,4,blue);
    label(x+28,644,m.fitting ? "Fitted curve" : "Original circle",ink);
    if (!m.fitting) {
        box(x,670,20,2,red);
        label(x+28,675,"Inner and outer bounds",ink);
    }
}

void display() {
    const Model& m = model();
    glClearColor(.94f,.95f,.97f,1);
    glClear(GL_COLOR_BUFFER_BIT);
    box(0,0,width,52,ink);
    label(44,33,"ARTICULUS",white,true);
    label(195,33,m.fitting ? "02   /   Circle and ellipse fitting" : "01   /   Circle rasterization",white,true);
    label(857,31,"20 x 20 GRID",light);
    box(left,top,boardSize,boardSize,white);
    box(704,top,284,boardSize,white);
    panel(m);
    view().clipBoard();
    if (m.visible && m.elliptical)
        ring(m.ellipse.center,m.ellipse.major,blue,4,m.ellipse.minor,m.ellipse.angle);
    else if (m.dragging || m.visible) ring(m.circle.center,m.circle.radius,blue,4);
    if (!m.fitting && m.visible && m.band.count) {
        ring(m.circle.center,m.band.inner,red,1.5);
        ring(m.circle.center,m.band.outer,red,1.5);
    }
    for (int i=0; i<side*side; ++i) {
        const Point p = canvas(node(i));
        if (m.marks[i]) dot(p,7,white);
        dot(p,m.marks[i] ? 5.5 : 3.5,m.marks[i] ? blue : gray);
    }
    glDisable(GL_SCISSOR_TEST);
    glutSwapBuffers();
}
void mouse(int button,int state,int x,int y) {
    if (button != GLUT_LEFT_BUTTON) return;
    if (state == GLUT_DOWN) model().press(view().grid(x,y));
    else model().release(view().grid(x,y));
    glutPostRedisplay();
}
void motion(int x,int y) {
    model().move(view().grid(x,y));
    glutPostRedisplay();
}
void keyboard(unsigned char key,int,int) {
    if (key == 27) std::exit(EXIT_SUCCESS);
    model().key(key);
    glutPostRedisplay();
}
}

int main(int argc,char** argv) {
    const bool check = argc>1 && std::strcmp(argv[1],"--check")==0;
    glutInit(&argc,argv);
    glutInitDisplayMode(GLUT_RGB | GLUT_DOUBLE);
    glutInitWindowSize(width,height);
    const int window = glutCreateWindow(model().fitting ? "Articulus - Best fit" : "Articulus - Rasterization");
    glutDisplayFunc(display);
    glutReshapeFunc([](int w,int h){ view().resize(w,h); });
    glutMouseFunc(mouse);
    glutMotionFunc(motion);
    glutKeyboardFunc(keyboard);
    if (check) {
        glutHideWindow();
        view().resize(width,height);
        display();
        if (model().fitting) {
            for (int x : {188,508}) for (int y : {216,536})
                mouse(GLUT_LEFT_BUTTON,GLUT_DOWN,x,y);
            keyboard('G',0,0);
            display();
            if (!model().visible) return EXIT_FAILURE;
            mouse(GLUT_LEFT_BUTTON,GLUT_DOWN,348,152);
            keyboard('E',0,0);
        } else {
            mouse(GLUT_LEFT_BUTTON,GLUT_DOWN,350,370);
            motion(510,370);
            display();
            mouse(GLUT_LEFT_BUTTON,GLUT_UP,510,370);
        }
        display();
        const bool ok = model().visible && glGetString(GL_VERSION) && glGetError()==GL_NO_ERROR;
        glutDestroyWindow(window);
        return ok ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    glutMainLoop();
}

