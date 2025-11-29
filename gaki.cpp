// main.cpp
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <commdlg.h>

#include <iostream>
#include <vector>
#include <string>
#include <algorithm>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <fstream>
#include <sstream>

// ---------------- helper: read shader file ----------------
std::string readFile(const char* path) {
    std::ifstream t(path);
    if (!t.is_open()) {
        std::cerr << "Failed to open " << path << "\n";
        return std::string();
    }
    std::stringstream buffer;
    buffer << t.rdbuf();
    return buffer.str();
}

GLuint compileShader(GLenum type, const char* src) {
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, nullptr);
    glCompileShader(s);
    GLint ok;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetShaderInfoLog(s, 1024, nullptr, log);
        std::cerr << "Shader compile error: " << log << "\n";
    }
    return s;
}

GLuint createProgram(const std::string& vsrc, const std::string& fsrc) {
    GLuint vs = compileShader(GL_VERTEX_SHADER, vsrc.c_str());
    GLuint fs = compileShader(GL_FRAGMENT_SHADER, fsrc.c_str());
    GLuint prog = glCreateProgram();
    glAttachShader(prog, vs);
    glAttachShader(prog, fs);
    glLinkProgram(prog);
    GLint ok;
    glGetProgramiv(prog, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetProgramInfoLog(prog, 1024, nullptr, log);
        std::cerr << "Program link error: " << log << "\n";
    }
    glDeleteShader(vs);
    glDeleteShader(fs);
    return prog;
}

// ---------------- key callback ----------------
int currentMode = 2; // default: saturation on right
float satFactor = 1.8f;
float hueShift = 0.0f;

void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if (action != GLFW_PRESS) return;
    if (key == GLFW_KEY_ESCAPE) glfwSetWindowShouldClose(window, GLFW_TRUE);
    if (key == GLFW_KEY_1) currentMode = 0;
    if (key == GLFW_KEY_2) currentMode = 1;
    if (key == GLFW_KEY_3) currentMode = 2;
    if (key == GLFW_KEY_4) currentMode = 3;
    if (key == GLFW_KEY_UP) satFactor += 0.1f;
    if (key == GLFW_KEY_DOWN) satFactor = std::max(0.0f, satFactor - 0.1f);
    if (key == GLFW_KEY_LEFT) hueShift -= 10.0f;
    if (key == GLFW_KEY_RIGHT) hueShift += 10.0f;
    std::cout << "Mode: " << currentMode << " sat=" << satFactor << " hue=" << hueShift << "\n";
}

// ---------------- file-open dialog (Windows) ----------------
std::string openImageFileDialog() {
    char filename[MAX_PATH] = "";
    OPENFILENAMEA ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = nullptr;
    ofn.lpstrFilter = "Image Files\0*.png;*.jpg;*.jpeg;*.bmp;*.tga\0All Files\0*.*\0";
    ofn.lpstrFile = filename;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    ofn.lpstrTitle = "Select an image";
    if (GetOpenFileNameA(&ofn)) {
        return std::string(filename);
    }
    return std::string();
}

// ---------------- main ----------------
int main() {
    if (!glfwInit()) {
        std::cerr << "Failed to init GLFW\n";
        return -1;
    }

    // OpenGL 3.3 core
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(1024, 600, "Image Filter - Left:Original Right:Processed", nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create window\n";
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetKeyCallback(window, key_callback);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to initialize GLAD\n";
        return -1;
    }

    // ---------------- load shaders ----------------
    std::string vsrc = readFile("shader.vert");
    std::string fsrc = readFile("shader.frag");
    if (vsrc.empty() || fsrc.empty()) {
        std::cerr << "Shaders missing. Make sure shader.vert and shader.frag are in the working (Debug) folder.\n";
        return -1;
    }
    GLuint program = createProgram(vsrc, fsrc);

    // ---------------- full-screen quad ----------------
    float vertices[] = {
        -1.0f,  1.0f,  0.0f, 1.0f,
        -1.0f, -1.0f,  0.0f, 0.0f,
         1.0f, -1.0f,  1.0f, 0.0f,

        -1.0f,  1.0f,  0.0f, 1.0f,
         1.0f, -1.0f,  1.0f, 0.0f,
         1.0f,  1.0f,  1.0f, 1.0f
    };

    GLuint VAO, VBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);

    // ---------------- load image ----------------
    int width, height, channels;
    stbi_set_flip_vertically_on_load(true);

    std::string imagePath = openImageFileDialog();
    if (imagePath.empty()) {
        // fallback to the original hardcoded name
        imagePath = "pexels-sulimansallehi-1704488.jpg";
    }

    unsigned char* data = stbi_load(imagePath.c_str(), &width, &height, &channels, 0);
    if (!data) {
        std::cerr << "Failed to load image '" << imagePath << "'. Make sure it is in the working folder or choose another file.\n";
        return -1;
    }
    std::cout << "Loaded image: " << imagePath << " (" << width << "x" << height << ") channels=" << channels << "\n";

    GLuint tex;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    GLenum format = (channels == 4) ? GL_RGBA : GL_RGB;
    glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    stbi_image_free(data);

    // ---------------- uniforms ----------------
    glUseProgram(program);
    glUniform1i(glGetUniformLocation(program, "uTexture"), 0);

    // Cache uniform locations
    GLint locMode = glGetUniformLocation(program, "mode");
    GLint locSat = glGetUniformLocation(program, "satFactor");
    GLint locHue = glGetUniformLocation(program, "hueShift");
    GLint locRes = glGetUniformLocation(program, "uResolution");

    while (!glfwWindowShouldClose(window)) {
        glClearColor(0.15f, 0.15f, 0.15f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        int fbw, fbh;
        glfwGetFramebufferSize(window, &fbw, &fbh);

        // update uniforms
        glUseProgram(program);
        glUniform1i(locMode, currentMode);
        glUniform1f(locSat, satFactor);
        glUniform1f(locHue, hueShift);
        glUniform2f(locRes, (float)fbw, (float)fbh);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, tex);

        glBindVertexArray(VAO);
        glDrawArrays(GL_TRIANGLES, 0, 6);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // ---------------- cleanup ----------------
    glDeleteTextures(1, &tex);
    glDeleteProgram(program);
    glDeleteBuffers(1, &VBO);
    glDeleteVertexArrays(1, &VAO);
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}