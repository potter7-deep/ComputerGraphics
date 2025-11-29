#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include "stb_imagee.h"
#include <iostream>
#include <vector>
#include <string>

// Vertex shader source
const char* vertexShaderSource = R"(
#version 330 core
layout (location = 0) in vec2 aPos;
layout (location = 1) in vec2 aTexCoord;

out vec2 TexCoord;

void main()
{
    gl_Position = vec4(aPos, 0.0, 1.0);
    TexCoord = aTexCoord;
}
)";

// Fragment shader source for normal rendering
const char* fragmentShaderSourceNormal = R"(
#version 330 core
out vec4 FragColor;
in vec2 TexCoord;

uniform sampler2D ourTexture;
uniform int colorBlindnessType;

// Normal color vision
vec3 applyNormal(vec3 color)
{
    return color;
}

void main()
{
    vec4 texColor = texture(ourTexture, TexCoord);
    FragColor = vec4(applyNormal(texColor.rgb), texColor.a);
}
)";

// Fragment shader source for color blindness simulation
const char* fragmentShaderSourceColorBlind = R"(
#version 330 core
out vec4 FragColor;
in vec2 TexCoord;

uniform sampler2D ourTexture;
uniform int colorBlindnessType;

// Color transformation matrices for different types of color blindness
mat3 getTransformationMatrix(int type)
{
    if (type == 1) { // Protanopia (red-blind)
        return mat3(
            0.567, 0.433, 0.000,
            0.558, 0.442, 0.000,
            0.000, 0.242, 0.758
        );
    }
    else if (type == 2) { // Deuteranopia (green-blind)
        return mat3(
            0.625, 0.375, 0.000,
            0.700, 0.300, 0.000,
            0.000, 0.300, 0.700
        );
    }
    else if (type == 3) { // Tritanopia (blue-blind)
        return mat3(
            0.950, 0.050, 0.000,
            0.000, 0.433, 0.567,
            0.000, 0.475, 0.525
        );
    }
    else if (type == 4) { // Achromatopsia (complete color blindness)
        return mat3(
            0.299, 0.587, 0.114,
            0.299, 0.587, 0.114,
            0.299, 0.587, 0.114
        );
    }
    else { // Normal vision
        return mat3(1.0);
    }
}

void main()
{
    vec4 originalColor = texture(ourTexture, TexCoord);
    mat3 transform = getTransformationMatrix(colorBlindnessType);
    vec3 transformedColor = transform * originalColor.rgb;
    
    FragColor = vec4(transformedColor, originalColor.a);
}
)";

class ColorBlindnessSimulator {
private:
    GLFWwindow* window;
    GLuint VAO, VBO, EBO;
    GLuint texture;
    GLuint shaderProgramNormal, shaderProgramColorBlind;
    int currentBlindnessType;
    int width, height;

public:
    ColorBlindnessSimulator(int w, int h) : width(w), height(h), currentBlindnessType(0) {}

    bool initialize() {
        // Initialize GLFW
        if (!glfwInit()) {
            std::cerr << "Failed to initialize GLFW" << std::endl;
            return false;
        }

        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

        window = glfwCreateWindow(width, height, "Color Blindness Simulator - Press 1-5 to change mode", NULL, NULL);
        if (!window) {
            std::cerr << "Failed to create GLFW window" << std::endl;
            glfwTerminate();
            return false;
        }

        glfwMakeContextCurrent(window);

        // Initialize GLEW
        if (glewInit() != GLEW_OK) {
            std::cerr << "Failed to initialize GLEW" << std::endl;
            return false;
        }

        setupBuffers();
        if (!compileShaders()) {
            return false;
        }

        return true;
    }

    void setupBuffers() {
        // Vertex data for a full-screen quad
        float vertices[] = {
            // positions   // texture coords
            -1.0f,  1.0f,  0.0f, 1.0f,  // top-left
            -1.0f, -1.0f,  0.0f, 0.0f,  // bottom-left
             1.0f, -1.0f,  1.0f, 0.0f,  // bottom-right
             1.0f,  1.0f,  1.0f, 1.0f   // top-right
        };

        unsigned int indices[] = {
            0, 1, 2,
            0, 2, 3
        };

        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glGenBuffers(1, &EBO);

        glBindVertexArray(VAO);

        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

        // Position attribute
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);

        // Texture coordinate attribute
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
        glEnableVertexAttribArray(1);
    }

    bool compileShaders() {
        // Compile normal shader
        shaderProgramNormal = createShaderProgram(vertexShaderSource, fragmentShaderSourceNormal);
        if (shaderProgramNormal == 0) return false;

        // Compile color blind shader
        shaderProgramColorBlind = createShaderProgram(vertexShaderSource, fragmentShaderSourceColorBlind);
        if (shaderProgramColorBlind == 0) return false;

        return true;
    }

    GLuint createShaderProgram(const char* vertexSource, const char* fragmentSource) {
        GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);
        glShaderSource(vertexShader, 1, &vertexSource, NULL);
        glCompileShader(vertexShader);
        if (!checkCompileErrors(vertexShader, "VERTEX")) {
            return 0;
        }

        GLuint fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
        glShaderSource(fragmentShader, 1, &fragmentSource, NULL);
        glCompileShader(fragmentShader);
        if (!checkCompileErrors(fragmentShader, "FRAGMENT")) {
            return 0;
        }

        GLuint program = glCreateProgram();
        glAttachShader(program, vertexShader);
        glAttachShader(program, fragmentShader);
        glLinkProgram(program);
        if (!checkCompileErrors(program, "PROGRAM")) {
            return 0;
        }

        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);

        return program;
    }

    bool checkCompileErrors(GLuint shader, std::string type) {
        GLint success;
        GLchar infoLog[1024];
        if (type != "PROGRAM") {
            glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
            if (!success) {
                glGetShaderInfoLog(shader, 1024, NULL, infoLog);
                std::cerr << "SHADER_COMPILATION_ERROR of type: " << type << "\n" << infoLog << std::endl;
                return false;
            }
        } else {
            glGetProgramiv(shader, GL_LINK_STATUS, &success);
            if (!success) {
                glGetProgramInfoLog(shader, 1024, NULL, infoLog);
                std::cerr << "PROGRAM_LINKING_ERROR of type: " << type << "\n" << infoLog << std::endl;
                return false;
            }
        }
        return true;
    }

    bool loadTexture(const char* imagePath) {
        stbi_set_flip_vertically_on_load(true);

        int imgWidth, imgHeight, nrChannels;
        unsigned char* data = stbi_load(imagePath, &imgWidth, &imgHeight, &nrChannels, 0);
        if (!data) {
            std::cerr << "Failed to load texture: " << imagePath << std::endl;
            return false;
        }

        glGenTextures(1, &texture);
        glBindTexture(GL_TEXTURE_2D, texture);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        GLenum format = (nrChannels == 4) ? GL_RGBA : GL_RGB;
        glTexImage2D(GL_TEXTURE_2D, 0, format, imgWidth, imgHeight, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);

        stbi_image_free(data);
        return true;
    }

    void render() {
        GLuint currentProgram = (currentBlindnessType == 0) ? shaderProgramNormal : shaderProgramColorBlind;
        
        glUseProgram(currentProgram);
        glUniform1i(glGetUniformLocation(currentProgram, "colorBlindnessType"), currentBlindnessType);
        
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, texture);
        glUniform1i(glGetUniformLocation(currentProgram, "ourTexture"), 0);

        glBindVertexArray(VAO);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
    }

    void run() {
        // Create a sample texture if no image is loaded
        if (texture == 0) {
            createSampleTexture();
        }

        while (!glfwWindowShouldClose(window)) {
            processInput();

            glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);

            render();

            glfwSwapBuffers(window);
            glfwPollEvents();
        }
    }

    void createSampleTexture() {
        // Create a simple test pattern
        const int texWidth = 256;
        const int texHeight = 256;
        std::vector<unsigned char> imageData(texWidth * texHeight * 3);

        for (int y = 0; y < texHeight; ++y) {
            for (int x = 0; x < texWidth; ++x) {
                int idx = (y * texWidth + x) * 3;
                
                // Create colored regions
                if (x < texWidth/3) {
                    // Red region
                    imageData[idx] = 255;     // R
                    imageData[idx+1] = 0;     // G
                    imageData[idx+2] = 0;     // B
                } else if (x < 2*texWidth/3) {
                    // Green region
                    imageData[idx] = 0;       // R
                    imageData[idx+1] = 255;   // G
                    imageData[idx+2] = 0;     // B
                } else {
                    // Blue region
                    imageData[idx] = 0;       // R
                    imageData[idx+1] = 0;     // G
                    imageData[idx+2] = 255;   // B
                }
            }
        }

        glGenTextures(1, &texture);
        glBindTexture(GL_TEXTURE_2D, texture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, texWidth, texHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, imageData.data());
        glGenerateMipmap(GL_TEXTURE_2D);
    }

    void processInput() {
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            glfwSetWindowShouldClose(window, true);

        if (glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS)
            currentBlindnessType = 0; // Normal
        if (glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS)
            currentBlindnessType = 1; // Protanopia
        if (glfwGetKey(window, GLFW_KEY_3) == GLFW_PRESS)
            currentBlindnessType = 2; // Deuteranopia
        if (glfwGetKey(window, GLFW_KEY_4) == GLFW_PRESS)
            currentBlindnessType = 3; // Tritanopia
        if (glfwGetKey(window, GLFW_KEY_5) == GLFW_PRESS)
            currentBlindnessType = 4; // Achromatopsia
    }

    ~ColorBlindnessSimulator() {
        glDeleteVertexArrays(1, &VAO);
        glDeleteBuffers(1, &VBO);
        glDeleteBuffers(1, &EBO);
        glDeleteTextures(1, &texture);
        glDeleteProgram(shaderProgramNormal);
        glDeleteProgram(shaderProgramColorBlind);
        glfwTerminate();
    }
};

int main() {
    ColorBlindnessSimulator simulator(800, 600);
    
    if (!simulator.initialize()) {
        return -1;
    }

    // Load an image if available, otherwise a sample texture will be created
    // simulator.loadTexture("your_image.jpg");

    simulator.run();
    return 0;
}