#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <vector>
#include <string>
#include <algorithm> // for std::min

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

// Fragment shader source for color blindness simulation
const char* fragmentShaderSource = R"(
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
    else { // Normal vision (type 0)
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
    GLuint shaderProgram;
    int currentBlindnessType;
    int width, height;
    bool glfwInitialized;

public:
    // initialize members properly to avoid undefined behavior
    ColorBlindnessSimulator(int w, int h)
        : window(nullptr), VAO(0), VBO(0), EBO(0),
          texture(0), shaderProgram(0),
          currentBlindnessType(0), width(w), height(h),
          glfwInitialized(false) {}

    ~ColorBlindnessSimulator() {
        cleanup();
    }

    bool initialize() {
        // Initialize GLFW
        if (!glfwInit()) {
            std::cerr << "Failed to initialize GLFW" << std::endl;
            return false;
        }
        glfwInitialized = true;

        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    #ifdef __APPLE__
        glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
    #endif

        window = glfwCreateWindow(width, height, "Color Blindness Simulator - Press 1-5 to change mode", NULL, NULL);
        if (!window) {
            std::cerr << "Failed to create GLFW window" << std::endl;
            cleanup();
            return false;
        }

        glfwMakeContextCurrent(window);

        // Initialize GLEW (after context is current)
        glewExperimental = GL_TRUE;
        GLenum glewError = glewInit();
        if (glewError != GLEW_OK) {
            const char* errStr = reinterpret_cast<const char*>(glewGetErrorString(glewError));
            std::cerr << "Failed to initialize GLEW: " << (errStr ? errStr : "Unknown error") << std::endl;
            cleanup();
            return false;
        }

        // optional: clear any GL errors that GLEW might have generated
        while (glGetError() != GL_NO_ERROR) {}

        // Check OpenGL version
        const GLubyte* ver = glGetString(GL_VERSION);
        std::cout << "OpenGL version: " << (ver ? reinterpret_cast<const char*>(ver) : "Unknown") << std::endl;

        setupBuffers();
        if (!compileShaders()) {
            cleanup();
            return false;
        }

        createSampleTexture();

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

        // Position attribute (location = 0)
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);

        // Texture coordinate attribute (location = 1)
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
        glEnableVertexAttribArray(1);

        // Unbind VAO (EBO stays associated with VAO)
        glBindVertexArray(0);
    }

    bool compileShaders() {
        // Create and compile vertex shader
        GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);
        glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
        glCompileShader(vertexShader);
        if (!checkCompileErrors(vertexShader, "VERTEX")) {
            glDeleteShader(vertexShader);
            return false;
        }

        // Create and compile fragment shader
        GLuint fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
        glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
        glCompileShader(fragmentShader);
        if (!checkCompileErrors(fragmentShader, "FRAGMENT")) {
            glDeleteShader(vertexShader);
            glDeleteShader(fragmentShader);
            return false;
        }

        // Create shader program
        shaderProgram = glCreateProgram();
        glAttachShader(shaderProgram, vertexShader);
        glAttachShader(shaderProgram, fragmentShader);
        glLinkProgram(shaderProgram);
        if (!checkCompileErrors(shaderProgram, "PROGRAM")) {
            glDeleteShader(vertexShader);
            glDeleteShader(fragmentShader);
            glDeleteProgram(shaderProgram);
            shaderProgram = 0;
            return false;
        }

        // Clean up shaders (they're linked into program)
        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);

        return true;
    }

    bool checkCompileErrors(GLuint object, const std::string& type) {
        GLint success = 0;
        GLchar infoLog[1024];
        if (type == "PROGRAM") {
            glGetProgramiv(object, GL_LINK_STATUS, &success);
            if (!success) {
                glGetProgramInfoLog(object, sizeof(infoLog), NULL, infoLog);
                std::cerr << "PROGRAM_LINKING_ERROR of type: " << type << "\n" << infoLog << std::endl;
                return false;
            }
        } else {
            glGetShaderiv(object, GL_COMPILE_STATUS, &success);
            if (!success) {
                glGetShaderInfoLog(object, sizeof(infoLog), NULL, infoLog);
                std::cerr << "SHADER_COMPILATION_ERROR of type: " << type << "\n" << infoLog << std::endl;
                return false;
            }
        }
        return true;
    }

    void createSampleTexture() {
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

                // Add some patterns for better visualization
                if ((x / 16 + y / 16) % 2 == 0) {
                    // Make some pixels brighter to create a pattern
                    imageData[idx] = static_cast<unsigned char>(std::min(255, int(imageData[idx]) + 50));
                    imageData[idx+1] = static_cast<unsigned char>(std::min(255, int(imageData[idx+1]) + 50));
                    imageData[idx+2] = static_cast<unsigned char>(std::min(255, int(imageData[idx+2]) + 50));
                }
            }
        }

        glGenTextures(1, &texture);
        glBindTexture(GL_TEXTURE_2D, texture);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        glPixelStorei(GL_UNPACK_ALIGNMENT, 1); // ensure proper alignment for tightly packed data
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, texWidth, texHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, imageData.data());
        glGenerateMipmap(GL_TEXTURE_2D);

        glBindTexture(GL_TEXTURE_2D, 0);
    }

    void render() {
        if (!shaderProgram) return;

        glUseProgram(shaderProgram);

        // Set uniform (must use program first)
        GLint typeLoc = glGetUniformLocation(shaderProgram, "colorBlindnessType");
        if (typeLoc != -1) {
            glUniform1i(typeLoc, currentBlindnessType);
        }

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, texture);
        GLint texLoc = glGetUniformLocation(shaderProgram, "ourTexture");
        if (texLoc != -1) {
            glUniform1i(texLoc, 0);
        }

        glBindVertexArray(VAO);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
        glBindVertexArray(0);

        // unbind texture for cleanliness
        glBindTexture(GL_TEXTURE_2D, 0);
        glUseProgram(0);
    }

    void processInput() {
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            glfwSetWindowShouldClose(window, true);

        if (glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS) {
            currentBlindnessType = 0; // Normal
            std::cout << "Mode: Normal Vision" << std::endl;
        }
        if (glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS) {
            currentBlindnessType = 1; // Protanopia
            std::cout << "Mode: Protanopia (Red-blind)" << std::endl;
        }
        if (glfwGetKey(window, GLFW_KEY_3) == GLFW_PRESS) {
            currentBlindnessType = 2; // Deuteranopia
            std::cout << "Mode: Deuteranopia (Green-blind)" << std::endl;
        }
        if (glfwGetKey(window, GLFW_KEY_4) == GLFW_PRESS) {
            currentBlindnessType = 3; // Tritanopia
            std::cout << "Mode: Tritanopia (Blue-blind)" << std::endl;
        }
        if (glfwGetKey(window, GLFW_KEY_5) == GLFW_PRESS) {
            currentBlindnessType = 4; // Achromatopsia
            std::cout << "Mode: Achromatopsia (Complete color blindness)" << std::endl;
        }
    }

    void run() {
        std::cout << "Color Blindness Simulator Controls:" << std::endl;
        std::cout << "1 - Normal Vision" << std::endl;
        std::cout << "2 - Protanopia (Red-blind)" << std::endl;
        std::cout << "3 - Deuteranopia (Green-blind)" << std::endl;
        std::cout << "4 - Tritanopia (Blue-blind)" << std::endl;
        std::cout << "5 - Achromatopsia (Complete color blindness)" << std::endl;
        std::cout << "ESC - Exit" << std::endl;

        while (!glfwWindowShouldClose(window)) {
            processInput();

            glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);

            render();

            glfwSwapBuffers(window);
            glfwPollEvents();
        }
    }

    void cleanup() {
        if (shaderProgram) {
            glDeleteProgram(shaderProgram);
            shaderProgram = 0;
        }
        if (texture) {
            glDeleteTextures(1, &texture);
            texture = 0;
        }
        if (VAO) {
            glDeleteVertexArrays(1, &VAO);
            VAO = 0;
        }
        if (VBO) {
            glDeleteBuffers(1, &VBO);
            VBO = 0;
        }
        if (EBO) {
            glDeleteBuffers(1, &EBO);
            EBO = 0;
        }
        if (window) {
            glfwDestroyWindow(window);
            window = nullptr;
        }
        if (glfwInitialized) {
            glfwTerminate();
            glfwInitialized = false;
        }
    }
};

int main() {
    ColorBlindnessSimulator simulator(800, 600);

    if (!simulator.initialize()) {
        std::cerr << "Failed to initialize simulator!" << std::endl;
        return -1;
    }

    simulator.run();
    // cleanup happens in destructor
    return 0;
}