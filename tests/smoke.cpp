#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <GL/glut.h>

static_assert(sizeof(void*) == 4, "Requires Win32");

void draw() {
    glClearColor(0.04f, 0.09f, 0.16f, 1.f);
    glClear(GL_COLOR_BUFFER_BIT);
    glBegin(GL_TRIANGLES);
    glColor3f(0.2f, 0.9f, 0.8f);
    glVertex2f(0.f, 0.72f);
    glColor3f(0.3f, 0.5f, 1.f);
    glVertex2f(-0.7f, -0.6f);
    glColor3f(1.f, 0.6f, 0.3f);
    glVertex2f(0.7f, -0.6f);
    glEnd();
    glFlush();
}

int main(int argc, char** argv) {
    const bool check = argc > 1 && std::strcmp(argv[1], "--check") == 0;
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_RGB | GLUT_SINGLE);
    glutInitWindowSize(480, 480);
    const int window = glutCreateWindow("Win32 OpenGL test");
    if (check) {
        glutHideWindow();
        draw();
        const auto version = glGetString(GL_VERSION);
        if (!version || glGetError() != GL_NO_ERROR) return 1;
        std::printf("Win32 GLUT OK, OpenGL %s\n", version);
        glutDestroyWindow(window);
        return 0;
    }
    glutDisplayFunc(draw);
    glutMainLoop();
}
