void display() {
    glClear(GL_COLOR_BUFFER_BIT);
    glBegin(GL_TRIANGLES);
    glColor3f(1, 0, 0); glVertex2f(-0.5f, -0.5f);
    glColor3f(0, 1, 0); glVertex2f(0.5f, -0.5f);
    glColor3f(0, 0, 1); glVertex2f(0.0f, 0.5f);
    glEnd();
    glFlush();
    }
int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutCreateWindow("OpenGL + FreeGLUT in VS2022");
    glutInitWindowSize(800, 600);
    glutDisplayFunc(display);
    glutMainLoop();
    return 0;
}