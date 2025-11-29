// texture_on_cube.cpp
#include <GL/glew.h>
#include <GL/freeglut.h>
#include <cstdio>
#include <cmath>
#include <vector>

// Include stb_image (place stb_image.h in the same directory)
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

static int winW=800, winH=600;
static GLuint prog=0, vao=0, vbo=0, ebo=0, tex=0;
static float angle=0.0f;

const char* VS = R"GLSL(
#version 330 core
layout(location=0) in vec3 aPos;
layout(location=1) in vec2 aUV;
uniform mat4 MVP;
out vec2 vUV;
void main(){
    vUV = aUV;
    gl_Position = MVP * vec4(aPos,1.0);
}
)GLSL";

const char* FS = R"GLSL(
#version 330 core
in vec2 vUV;
out vec4 FragColor;
uniform sampler2D diffuseTex;
void main(){
    FragColor = texture(diffuseTex, vUV);
}
)GLSL";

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

GLuint createTextureFromFile(const char* path){
    int w,h,n;
    stbi_uc* data = stbi_load(path,&w,&h,&n,0);
    GLuint t=0;
    if(data){
        GLenum format = (n==1)?GL_RED: (n==3)?GL_RGB:GL_RGBA;
        glGenTextures(1,&t);
        glBindTexture(GL_TEXTURE_2D,t);
        glTexImage2D(GL_TEXTURE_2D,0,format,w,h,0,format,GL_UNSIGNED_BYTE,data);
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
        stbi_image_free(data);
        fprintf(stdout,"Loaded texture: %s (%dx%d, channels=%d)\n",path,w,h,n);
    } else {
        fprintf(stderr,"Failed to load %s; using checkerboard fallback.\n", path);
        const int W=256,H=256;
        std::vector<unsigned char> img(W*H*3);
        for(int y=0;y<H;++y)for(int x=0;x<W;++x){
            int c = ((x/16)+(y/16))%2 ? 255 : 40;
            img[3*(y*W+x)+0]=c; img[3*(y*W+x)+1]=c; img[3*(y*W+x)+2]=c;
        }
        glGenTextures(1,&t);
        glBindTexture(GL_TEXTURE_2D,t);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,W,H,0,GL_RGB,GL_UNSIGNED_BYTE,img.data());
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
    }
    return t;
}

void makeCube(){
    // pos (x,y,z), uv (u,v)
    float v[] = {
        // front
        -1,-1, 1, 0,0,   1,-1, 1, 1,0,   1, 1, 1, 1,1,  -1, 1, 1, 0,1,
        // back
        -1,-1,-1, 1,0,  -1, 1,-1, 1,1,   1, 1,-1, 0,1,   1,-1,-1, 0,0,
        // left
        -1,-1,-1, 0,0,  -1,-1, 1, 1,0,  -1, 1, 1, 1,1,  -1, 1,-1, 0,1,
        // right
         1,-1,-1, 1,0,   1, 1,-1, 1,1,   1, 1, 1, 0,1,   1,-1, 1, 0,0,
        // top
        -1, 1,-1, 0,1,  -1, 1, 1, 0,0,   1, 1, 1, 1,0,   1, 1,-1, 1,1,
        // bottom
        -1,-1,-1, 0,0,   1,-1,-1, 1,0,   1,-1, 1, 1,1,  -1,-1, 1, 0,1,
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
    glBufferData(GL_ARRAY_BUFFER,sizeof(v),v,GL_STATIC_DRAW);
    glGenBuffers(1,&ebo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(idx), idx, GL_STATIC_DRAW);
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,5*sizeof(float),(void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1,2,GL_FLOAT,GL_FALSE,5*sizeof(float),(void*)(3*sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);
}

void display(){
    angle += 0.01f;
    glEnable(GL_DEPTH_TEST);
    glViewport(0,0,winW,winH);
    glClearColor(0.2f,0.25f,0.3f,1.0f);
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);

    float P[16], V[16], R[16], MVP[16], T[16];
    perspective(3.14159f/4, (float)winW/winH, 0.1f, 100.0f, P);
    identity(V); V[14] = -5.0f;
    identity(R);
    float c=cosf(angle), s=sinf(angle);
    R[0]=c; R[2]=s; R[8]=-s; R[10]=c;
    mul(P,V,T); mul(T,R,MVP);

    glUseProgram(prog);
    glUniformMatrix4fv(glGetUniformLocation(prog,"MVP"),1,GL_FALSE,MVP);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, tex);
    glUniform1i(glGetUniformLocation(prog,"diffuseTex"),0);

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
    glutCreateWindow("Texture on Cube");
    GLenum err = glewInit(); if(err!=GLEW_OK){ fprintf(stderr,"GLEW init failed\n"); return 1; }

    prog = linkProgram(VS,FS);
    makeCube();

    tex = createTextureFromFile("texture.jpg");

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutIdleFunc(idle);
    glutMainLoop();
    return 0;
}
