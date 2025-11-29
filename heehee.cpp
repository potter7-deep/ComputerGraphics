// fbo_to_texture.cpp
#include <GL/glew.h>
#include <GL/freeglut.h>
#include <cstdio>
#include <cmath>
#include <vector>
#include <string>

static int winW = 800, winH = 600;
static GLuint fbo = 0, fboColorTex = 0, fboDepthRb = 0;
static GLuint cubeVAO = 0, cubeVBO = 0;
static GLuint quadVAO = 0, quadVBO = 0;
static GLuint sceneProg = 0, quadProg = 0;
static float angle = 0.0f;

const char* sceneVS = R"GLSL(
#version 330 core
layout(location=0) in vec3 aPos;
layout(location=1) in vec3 aColor;
uniform mat4 MVP;
out vec3 vColor;
void main(){
    vColor = aColor;
    gl_Position = MVP * vec4(aPos,1.0);
}
)GLSL";

const char* sceneFS = R"GLSL(
#version 330 core
in vec3 vColor;
out vec4 FragColor;
void main(){
    FragColor = vec4(vColor,1.0);
}
)GLSL";

const char* quadVS = R"GLSL(
#version 330 core
layout(location=0) in vec2 aPos;
layout(location=1) in vec2 aUV;
out vec2 vUV;
void main(){
    vUV = aUV;
    gl_Position = vec4(aPos,0.0,1.0);
}
)GLSL";

const char* quadFS = R"GLSL(
#version 330 core
in vec2 vUV;
out vec4 FragColor;
uniform sampler2D tex;
void main(){
    FragColor = texture(tex, vUV);
}
)GLSL";

GLuint compileShader(GLenum type, const char* src){
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, nullptr);
    glCompileShader(s);
    GLint ok; glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if(!ok){ char log[1024]; glGetShaderInfoLog(s,1024,nullptr,log); fprintf(stderr,"Shader error: %s\n",log); }
    return s;
}
GLuint linkProgram(const char* vsSrc, const char* fsSrc){
    GLuint vs = compileShader(GL_VERTEX_SHADER, vsSrc);
    GLuint fs = compileShader(GL_FRAGMENT_SHADER, fsSrc);
    GLuint p = glCreateProgram();
    glAttachShader(p, vs); glAttachShader(p, fs);
    glLinkProgram(p);
    GLint ok; glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if(!ok){ char log[1024]; glGetProgramInfoLog(p,1024,nullptr,log); fprintf(stderr,"Link error: %s\n",log); }
    glDeleteShader(vs); glDeleteShader(fs);
    return p;
}

void makeCube(){
    // Pos (x,y,z) + Color (r,g,b)
    float v[] = {
        // front
        -1,-1, 1, 1,0,0,  1,-1, 1, 0,1,0,  1, 1, 1, 0,0,1,  -1, 1, 1, 1,1,0,
        // back
        -1,-1,-1, 1,0,1,  -1, 1,-1, 0,1,1,  1, 1,-1, 1,1,1,  1,-1,-1, 0,0,0,
        // left
        -1,-1,-1, 1,0,1,  -1,-1, 1, 1,0,0,  -1, 1, 1, 1,1,0,  -1, 1,-1, 0,1,1,
        // right
         1,-1,-1, 0,0,0,   1, 1,-1, 1,1,1,   1, 1, 1, 0,0,1,   1,-1, 1, 0,1,0,
        // top
        -1, 1,-1, 0,1,1,  -1, 1, 1, 1,1,0,   1, 1, 1, 0,0,1,   1, 1,-1, 1,1,1,
        // bottom
        -1,-1,-1, 1,0,1,   1,-1,-1, 0,0,0,   1,-1, 1, 0,1,0,  -1,-1, 1, 1,0,0,
    };
    unsigned int idx[] = {
        0,1,2, 0,2,3, 4,5,6, 4,6,7,
        8,9,10, 8,10,11, 12,13,14, 12,14,15,
        16,17,18, 16,18,19, 20,21,22, 20,22,23
    };
    GLuint EBO;
    glGenVertexArrays(1, &cubeVAO);
    glBindVertexArray(cubeVAO);
    glGenBuffers(1, &cubeVBO);
    glBindBuffer(GL_ARRAY_BUFFER, cubeVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(v), v, GL_STATIC_DRAW);
    glGenBuffers(1, &EBO);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(idx), idx, GL_STATIC_DRAW);
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,6*sizeof(float),(void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,6*sizeof(float),(void*)(3*sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);
}

void makeQuad(){
    // Fullscreen quad: pos (x,y), uv (u,v)
    float q[] = {
        -1,-1, 0,0,
         1,-1, 1,0,
         1, 1, 1,1,
        -1, 1, 0,1
    };
    unsigned int qi[] = {0,1,2, 0,2,3};
    GLuint EBO;
    glGenVertexArrays(1, &quadVAO);
    glBindVertexArray(quadVAO);
    glGenBuffers(1, &quadVBO);
    glBindBuffer(GL_ARRAY_BUFFER, quadVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(q), q, GL_STATIC_DRAW);
    glGenBuffers(1, &EBO);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(qi), qi, GL_STATIC_DRAW);
    glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,4*sizeof(float),(void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1,2,GL_FLOAT,GL_FALSE,4*sizeof(float),(void*)(2*sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);
}

void makeFBO(int w, int h){
    if(fboColorTex){ glDeleteTextures(1,&fboColorTex); fboColorTex=0; }
    if(fboDepthRb){ glDeleteRenderbuffers(1,&fboDepthRb); fboDepthRb=0; }
    if(fbo){ glDeleteFramebuffers(1,&fbo); fbo=0; }

    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);

    glGenTextures(1, &fboColorTex);
    glBindTexture(GL_TEXTURE_2D, fboColorTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, w, h, 0, GL_RGB, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fboColorTex, 0);

    glGenRenderbuffers(1, &fboDepthRb);
    glBindRenderbuffer(GL_RENDERBUFFER, fboDepthRb);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, w, h);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, fboDepthRb);

    GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    if(status != GL_FRAMEBUFFER_COMPLETE){
        fprintf(stderr, "FBO incomplete: 0x%x\n", status);
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void perspective(float fov, float aspect, float zn, float zf, float* M){
    float t = tanf(fov*0.5f);
    for(int i=0;i<16;++i) M[i]=0;
    M[0]=1/(aspect*t); M[5]=1/t; M[10]=-(zf+zn)/(zf-zn); M[11]=-1; M[14]=-(2*zf*zn)/(zf-zn);
}
void mul(const float* A,const float* B,float* C){
    for(int r=0;r<4;++r)for(int c=0;c<4;++c){
        C[r*4+c]=0; for(int k=0;k<4;++k) C[r*4+c]+=A[r*4+k]*B[k*4+c];
    }
}
void identity(float* M){ for(int i=0;i<16;++i) M[i]=(i%5==0)?1:0; }

void renderSceneToFBO(){
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glViewport(0,0,winW,winH);
    glEnable(GL_DEPTH_TEST);
    glClearColor(0.1f,0.1f,0.2f,1.0f);
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);

    float P[16], V[16], R[16], M[16], VP[16], MVP[16];
    perspective(3.14159f/4.0f, (float)winW/winH, 0.1f, 100.0f, P);
    identity(V); V[14] = -5.0f;
    identity(R);
    float c = cosf(angle), s = sinf(angle);
    R[0]=c; R[2]=s; R[8]=-s; R[10]=c;
    identity(M);
    mul(V,R,VP); // VP = V*R
    mul(P,VP,MVP); // MVP = P*(V*R)

    glUseProgram(sceneProg);
    GLint loc = glGetUniformLocation(sceneProg,"MVP");
    glUniformMatrix4fv(loc,1,GL_FALSE,MVP);
    glBindVertexArray(cubeVAO);
    glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void renderQuad(){
    glViewport(0,0,winW,winH);
    glDisable(GL_DEPTH_TEST);
    glClearColor(0.0f,0.0f,0.0f,1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    glUseProgram(quadProg);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, fboColorTex);
    glUniform1i(glGetUniformLocation(quadProg,"tex"),0);
    glBindVertexArray(quadVAO);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

void display(){
    angle += 0.01f;
    renderSceneToFBO();
    renderQuad();
    glutSwapBuffers();
}
void reshape(int w,int h){
    winW=w; winH=h;
    makeFBO(winW,winH);
}
void idle(){ glutPostRedisplay(); }

int main(int argc,char** argv){
    glutInit(&argc, argv);
    glutInitContextVersion(3,3);
    glutInitContextProfile(GLUT_CORE_PROFILE);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA | GLUT_DEPTH);
    glutInitWindowSize(winW,winH);
    glutCreateWindow("FBO -> Texture -> Quad");

    GLenum err = glewInit();
    if(err != GLEW_OK){ fprintf(stderr,"GLEW init error\n"); return 1; }

    sceneProg = linkProgram(sceneVS, sceneFS);
    quadProg  = linkProgram(quadVS,  quadFS);

    makeCube();
    makeQuad();
    makeFBO(winW,winH);

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutIdleFunc(idle);
    glutMainLoop();
    return 0;
}
