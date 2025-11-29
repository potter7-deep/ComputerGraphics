// shader_lighting.cpp
#include <GL/glew.h>
#include <GL/freeglut.h>
#include <cstdio>
#include <cmath>

static int winW=800, winH=600;
static GLuint prog=0, vao=0, vbo=0, nbo=0, ebo=0;
static float angle=0.0f;

const char* VS = R"GLSL(
#version 330 core
layout(location=0) in vec3 aPos;
layout(location=1) in vec3 aNormal;
uniform mat4 model, view, projection;
out vec3 vNormal;
out vec3 vFragPos;
void main(){
    vec4 worldPos = model * vec4(aPos,1.0);
    vFragPos = worldPos.xyz;
    vNormal  = mat3(transpose(inverse(model))) * aNormal;
    gl_Position = projection * view * worldPos;
}
)GLSL";

const char* FS = R"GLSL(
#version 330 core
in vec3 vNormal;
in vec3 vFragPos;
out vec4 FragColor;

uniform vec3 lightDir;   // Direction pointing FROM light TO scene
uniform vec3 lightColor;
uniform vec3 objectColor;

void main(){
    vec3 N = normalize(vNormal);
    vec3 L = normalize(-lightDir);
    float diff = max(dot(N, L), 0.0);
    vec3 color = objectColor * (0.1 + diff * lightColor); // ambient + diffuse
    FragColor = vec4(color,1.0);
}
)GLSL";

// Multiple lights version (fragment shader snippet):
// uniform int numLights;
// uniform vec3 lightDirs[8];
// uniform vec3 lightColors[8];
// vec3 color = objectColor * 0.1;
// for(int i=0;i<numLights;++i){
//     vec3 L = normalize(-lightDirs[i]);
//     float diff = max(dot(N, L), 0.0);
//     color += diff * lightColors[i] * objectColor;
// }

GLuint compileShader(GLenum t, const char* s){
    GLuint sh = glCreateShader(t);
    glShaderSource(sh,1,&s,nullptr); glCompileShader(sh);
    GLint ok; glGetShaderiv(sh,GL_COMPILE_STATUS,&ok);
    if(!ok){ char log[1024]; glGetShaderInfoLog(sh,1024,nullptr,log); fprintf(stderr,"Shader error: %s\n",log); }
    return sh;
}
GLuint linkProgram(const char* vs,const char* fs){
    GLuint p=glCreateProgram();
    GLuint v=compileShader(GL_VERTEX_SHADER,vs), f=compileShader(GL_FRAGMENT_SHADER,fs);
    glAttachShader(p,v); glAttachShader(p,f); glLinkProgram(p);
    GLint ok; glGetProgramiv(p,GL_LINK_STATUS,&ok);
    if(!ok){ char log[1024]; glGetProgramInfoLog(p,1024,nullptr,log); fprintf(stderr,"Link error: %s\n",log); }
    glDeleteShader(v); glDeleteShader(f);
    return p;
}

void makeCube(){
    // positions
    float pos[] = {
        // front
        -1,-1, 1,  1,-1, 1,  1, 1, 1,  -1, 1, 1,
        // back
        -1,-1,-1, -1, 1,-1,  1, 1,-1,   1,-1,-1,
        // left
        -1,-1,-1, -1,-1, 1, -1, 1, 1,  -1, 1,-1,
        // right
         1,-1,-1,  1, 1,-1,  1, 1, 1,   1,-1, 1,
        // top
        -1, 1,-1, -1, 1, 1,  1, 1, 1,   1, 1,-1,
        // bottom
        -1,-1,-1,  1,-1,-1,  1,-1, 1,  -1,-1, 1
    };
    // face normals
    float nrm[] = {
        // front (0,0,1)
         0,0,1, 0,0,1, 0,0,1, 0,0,1,
        // back (0,0,-1)
         0,0,-1, 0,0,-1, 0,0,-1, 0,0,-1,
        // left (-1,0,0)
        -1,0,0, -1,0,0, -1,0,0, -1,0,0,
        // right (1,0,0)
         1,0,0,  1,0,0,  1,0,0,  1,0,0,
        // top (0,1,0)
         0,1,0,  0,1,0,  0,1,0,  0,1,0,
        // bottom (0,-1,0)
         0,-1,0, 0,-1,0, 0,-1,0, 0,-1,0
    };
    unsigned int idx[] = {
        0,1,2, 0,2,3, 4,5,6, 4,6,7,
        8,9,10, 8,10,11, 12,13,14, 12,14,15,
        16,17,18, 16,18,19, 20,21,22, 20,22,23
    };

    glGenVertexArrays(1,&vao);
    glBindVertexArray(vao);

    glGenBuffers(1,&vbo);
    glBindBuffer(GL_ARRAY_BUFFER,vbo);
    glBufferData(GL_ARRAY_BUFFER,sizeof(pos),pos,GL_STATIC_DRAW);
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,3*sizeof(float),(void*)0);
    glEnableVertexAttribArray(0);

    glGenBuffers(1,&nbo);
    glBindBuffer(GL_ARRAY_BUFFER,nbo);
    glBufferData(GL_ARRAY_BUFFER,sizeof(nrm),nrm,GL_STATIC_DRAW);
    glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,3*sizeof(float),(void*)0);
    glEnableVertexAttribArray(1);

    glGenBuffers(1,&ebo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(idx), idx, GL_STATIC_DRAW);

    glBindVertexArray(0);
}

void perspective(float fov,float aspect,float zn,float zf,float* M){
    float t = tanf(fov*0.5f);
    for(int i=0;i<16;++i) M[i]=0;
    M[0]=1/(aspect*t); M[5]=1/t; M[10]=-(zf+zn)/(zf-zn); M[11]=-1; M[14]=-(2*zf*zn)/(zf-zn);
}
void identity(float* M){ for(int i=0;i<16;++i) M[i]=(i%5==0)?1:0; }
void mul(const float* A,const float* B,float* C){
    for(int r=0;r<4;++r)for(int c=0;c<4;++c){
        C[r*4+c]=0; for(int k=0;k<4;++k) C[r*4+c]+=A[r*4+k]*B[k*4+c];
    }
}
void rotateY(float a,float* R){
    identity(R);
    float c=cosf(a), s=sinf(a);
    R[0]=c; R[2]=s; R[8]=-s; R[10]=c;
}

void display(){
    angle += 0.01f;
    glEnable(GL_DEPTH_TEST);
    glViewport(0,0,winW,winH);
    glClearColor(0.1f,0.12f,0.15f,1.0f);
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);

    float model[16], view[16], proj[16], rot[16], tmp[16];
    rotateY(angle, rot);
    identity(model); // model = rot (we can multiply in shader via uniform; here we just send rot)
    for(int i=0;i<16;++i) model[i]=rot[i];

    identity(view); view[14] = -5.0f;
    perspective(3.14159f/4, (float)winW/winH, 0.1f, 100.0f, proj);

    glUseProgram(prog);
    glUniformMatrix4fv(glGetUniformLocation(prog,"model"),1,GL_FALSE,model);
    glUniformMatrix4fv(glGetUniformLocation(prog,"view"),1,GL_FALSE,view);
    glUniformMatrix4fv(glGetUniformLocation(prog,"projection"),1,GL_FALSE,proj);

    // Directional light coming from (-1, -1, -1) towards origin
    glUniform3f(glGetUniformLocation(prog,"lightDir"), -1.0f, -1.0f, -1.0f);
    glUniform3f(glGetUniformLocation(prog,"lightColor"), 1.0f, 1.0f, 1.0f);
    glUniform3f(glGetUniformLocation(prog,"objectColor"), 0.8f, 0.4f, 0.2f);

    glBindVertexArray(vao);
    glDrawElements(GL_TRIANGLES,36,GL_UNSIGNED_INT,0);
    glBindVertexArray(0);

    glutSwapBuffers();
}
void reshape(int w,int h){ winW=w; winH=h; }
void idle(){ glutPostRedisplay(); }

int main(int argc,char** argv){
    glutInit(&argc, argv);
    glutInitContextVersion(3,3);
    glutInitContextProfile(GLUT_CORE_PROFILE);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA | GLUT_DEPTH);
    glutInitWindowSize(winW,winH);
    glutCreateWindow("Shaders + Directional Lighting");
    GLenum err = glewInit(); if(err!=GLEW_OK){ fprintf(stderr,"GLEW init failed\n"); return 1; }

    prog = linkProgram(VS,FS);
    makeCube();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutIdleFunc(idle);
    glutMainLoop();
    return 0;
}
