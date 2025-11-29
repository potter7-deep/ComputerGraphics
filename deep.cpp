#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <vector>
#include <cmath>

// Vertex shader source
const char* vertexShaderSource = R"(
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;

out vec3 FragPos;
out vec3 Normal;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main()
{
    FragPos = vec3(model * vec4(aPos, 1.0));
    Normal = mat3(transpose(inverse(model))) * aNormal;
    gl_Position = projection * view * vec4(FragPos, 1.0);
}
)";

// Fragment shader source with single directional light
const char* fragmentShaderSourceSingleLight = R"(
#version 330 core
out vec4 FragColor;

in vec3 FragPos;
in vec3 Normal;

// Material properties
struct Material {
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float shininess;
};

// Directional light properties
struct DirLight {
    vec3 direction;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

uniform Material material;
uniform DirLight dirLight;
uniform vec3 viewPos;

void main()
{
    // Ambient
    vec3 ambient = dirLight.ambient * material.ambient;
    
    // Diffuse
    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(-dirLight.direction);
    float diff = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = dirLight.diffuse * (diff * material.diffuse);
    
    // Specular
    vec3 viewDir = normalize(viewPos - FragPos);
    vec3 reflectDir = reflect(-lightDir, norm);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);
    vec3 specular = dirLight.specular * (spec * material.specular);
    
    vec3 result = ambient + diffuse + specular;
    FragColor = vec4(result, 1.0);
}
)";

// Fragment shader source with multiple light sources
const char* fragmentShaderSourceMultipleLights = R"(
#version 330 core
out vec4 FragColor;

in vec3 FragPos;
in vec3 Normal;

// Material properties
struct Material {
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float shininess;
};

// Light properties
struct DirLight {
    vec3 direction;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

struct PointLight {
    vec3 position;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float constant;
    float linear;
    float quadratic;
};

struct SpotLight {
    vec3 position;
    vec3 direction;
    float cutOff;
    float outerCutOff;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float constant;
    float linear;
    float quadratic;
};

uniform Material material;
uniform DirLight dirLight;
uniform PointLight pointLights[4];
uniform SpotLight spotLight;
uniform int numPointLights;
uniform vec3 viewPos;

// Function prototypes
vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewDir);
vec3 CalcPointLight(PointLight light, vec3 normal, vec3 fragPos, vec3 viewDir);
vec3 CalcSpotLight(SpotLight light, vec3 normal, vec3 fragPos, vec3 viewDir);

void main()
{
    // Properties
    vec3 norm = normalize(Normal);
    vec3 viewDir = normalize(viewPos - FragPos);
    
    // Phase 1: Directional lighting
    vec3 result = CalcDirLight(dirLight, norm, viewDir);
    
    // Phase 2: Point lights
    for(int i = 0; i < numPointLights; i++)
        result += CalcPointLight(pointLights[i], norm, FragPos, viewDir);
    
    // Phase 3: Spot light
    result += CalcSpotLight(spotLight, norm, FragPos, viewDir);
    
    FragColor = vec4(result, 1.0);
}

// Calculates the color when using a directional light.
vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewDir)
{
    vec3 lightDir = normalize(-light.direction);
    
    // Diffuse shading
    float diff = max(dot(normal, lightDir), 0.0);
    
    // Specular shading
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);
    
    // Combine results
    vec3 ambient = light.ambient * material.ambient;
    vec3 diffuse = light.diffuse * diff * material.diffuse;
    vec3 specular = light.specular * spec * material.specular;
    
    return (ambient + diffuse + specular);
}

// Calculates the color when using a point light.
vec3 CalcPointLight(PointLight light, vec3 normal, vec3 fragPos, vec3 viewDir)
{
    vec3 lightDir = normalize(light.position - fragPos);
    
    // Diffuse shading
    float diff = max(dot(normal, lightDir), 0.0);
    
    // Specular shading
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);
    
    // Attenuation
    float distance = length(light.position - fragPos);
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * (distance * distance));
    
    // Combine results
    vec3 ambient = light.ambient * material.ambient;
    vec3 diffuse = light.diffuse * diff * material.diffuse;
    vec3 specular = light.specular * spec * material.specular;
    
    ambient *= attenuation;
    diffuse *= attenuation;
    specular *= attenuation;
    
    return (ambient + diffuse + specular);
}

// Calculates the color when using a spot light.
vec3 CalcSpotLight(SpotLight light, vec3 normal, vec3 fragPos, vec3 viewDir)
{
    vec3 lightDir = normalize(light.position - fragPos);
    
    // Diffuse shading
    float diff = max(dot(normal, lightDir), 0.0);
    
    // Specular shading
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);
    
    // Attenuation
    float distance = length(light.position - fragPos);
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * (distance * distance));
    
    // Spotlight intensity
    float theta = dot(lightDir, normalize(-light.direction));
    float epsilon = light.cutOff - light.outerCutOff;
    float intensity = clamp((theta - light.outerCutOff) / epsilon, 0.0, 1.0);
    
    // Combine results
    vec3 ambient = light.ambient * material.ambient;
    vec3 diffuse = light.diffuse * diff * material.diffuse;
    vec3 specular = light.specular * spec * material.specular;
    
    ambient *= attenuation * intensity;
    diffuse *= attenuation * intensity;
    specular *= attenuation * intensity;
    
    return (ambient + diffuse + specular);
}
)";

// Function prototypes
unsigned int compileShader(unsigned int type, const char* source);
unsigned int createShaderProgram(const char* vertexSource, const char* fragmentSource);
void createCube(std::vector<float>& vertices, std::vector<unsigned int>& indices);
void processInput(GLFWwindow* window);
void framebuffer_size_callback(GLFWwindow* window, int width, int height);

// Camera settings
glm::vec3 cameraPos = glm::vec3(0.0f, 0.0f, 5.0f);
glm::vec3 cameraFront = glm::vec3(0.0f, 0.0f, -1.0f);
glm::vec3 cameraUp = glm::vec3(0.0f, 1.0f, 0.0f);
float deltaTime = 0.0f;
float lastFrame = 0.0f;

int main()
{
    // Initialize GLFW
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(1200, 800, "Assignment 3: Shaders & Multiple Lighting", NULL, NULL);
    if (!window) {
        std::cerr << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    // Initialize GLEW
    if (glewInit() != GLEW_OK) {
        std::cerr << "Failed to initialize GLEW" << std::endl;
        return -1;
    }

    // Enable depth testing
    glEnable(GL_DEPTH_TEST);

    // Compile shaders
    unsigned int singleLightShader = createShaderProgram(vertexShaderSource, fragmentShaderSourceSingleLight);
    unsigned int multipleLightsShader = createShaderProgram(vertexShaderSource, fragmentShaderSourceMultipleLights);

    // Create cube geometry
    std::vector<float> cubeVertices;
    std::vector<unsigned int> cubeIndices;
    createCube(cubeVertices, cubeIndices);

    // Setup VAO, VBO, and EBO for cube
    unsigned int cubeVAO, cubeVBO, cubeEBO;
    glGenVertexArrays(1, &cubeVAO);
    glGenBuffers(1, &cubeVBO);
    glGenBuffers(1, &cubeEBO);

    glBindVertexArray(cubeVAO);
    glBindBuffer(GL_ARRAY_BUFFER, cubeVBO);
    glBufferData(GL_ARRAY_BUFFER, cubeVertices.size() * sizeof(float), cubeVertices.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, cubeEBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, cubeIndices.size() * sizeof(unsigned int), cubeIndices.data(), GL_STATIC_DRAW);

    // Position attribute
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    // Normal attribute
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // Material properties (gold-like material)
    glm::vec3 materialAmbient = glm::vec3(0.24725f, 0.1995f, 0.0745f);
    glm::vec3 materialDiffuse = glm::vec3(0.75164f, 0.60648f, 0.22648f);
    glm::vec3 materialSpecular = glm::vec3(0.628281f, 0.555802f, 0.366065f);
    float materialShininess = 51.2f;

    // Main loop
    while (!glfwWindowShouldClose(window)) {
        // Calculate delta time
        float currentFrame = glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        processInput(window);

        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // Set up view and projection matrices
        glm::mat4 view = glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp);
        glm::mat4 projection = glm::perspective(glm::radians(45.0f), 1200.0f / 800.0f, 0.1f, 100.0f);

        // Switch between single light and multiple lights based on time
        bool useMultipleLights = (int)currentFrame % 10 < 5;
        unsigned int currentShader = useMultipleLights ? multipleLightsShader : singleLightShader;
        glUseProgram(currentShader);

        // Set matrices
        glUniformMatrix4fv(glGetUniformLocation(currentShader, "view"), 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(currentShader, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
        glUniform3f(glGetUniformLocation(currentShader, "viewPos"), cameraPos.x, cameraPos.y, cameraPos.z);

        // Set material properties
        glUniform3f(glGetUniformLocation(currentShader, "material.ambient"), materialAmbient.r, materialAmbient.g, materialAmbient.b);
        glUniform3f(glGetUniformLocation(currentShader, "material.diffuse"), materialDiffuse.r, materialDiffuse.g, materialDiffuse.b);
        glUniform3f(glGetUniformLocation(currentShader, "material.specular"), materialSpecular.r, materialSpecular.g, materialSpecular.b);
        glUniform1f(glGetUniformLocation(currentShader, "material.shininess"), materialShininess);

        if (useMultipleLights) {
            // Multiple lights configuration
            
            // Directional light (like sunlight)
            glUniform3f(glGetUniformLocation(currentShader, "dirLight.direction"), -0.2f, -1.0f, -0.3f);
            glUniform3f(glGetUniformLocation(currentShader, "dirLight.ambient"), 0.2f, 0.2f, 0.2f);
            glUniform3f(glGetUniformLocation(currentShader, "dirLight.diffuse"), 0.5f, 0.5f, 0.5f);
            glUniform3f(glGetUniformLocation(currentShader, "dirLight.specular"), 1.0f, 1.0f, 1.0f);

            // Point lights
            glUniform1i(glGetUniformLocation(currentShader, "numPointLights"), 4);
            
            // Point light 1 (red)
            glUniform3f(glGetUniformLocation(currentShader, "pointLights[0].position"), 2.0f * sin(currentFrame), 0.0f, 2.0f * cos(currentFrame));
            glUniform3f(glGetUniformLocation(currentShader, "pointLights[0].ambient"), 0.1f, 0.0f, 0.0f);
            glUniform3f(glGetUniformLocation(currentShader, "pointLights[0].diffuse"), 0.8f, 0.0f, 0.0f);
            glUniform3f(glGetUniformLocation(currentShader, "pointLights[0].specular"), 1.0f, 0.0f, 0.0f);
            glUniform1f(glGetUniformLocation(currentShader, "pointLights[0].constant"), 1.0f);
            glUniform1f(glGetUniformLocation(currentShader, "pointLights[0].linear"), 0.09f);
            glUniform1f(glGetUniformLocation(currentShader, "pointLights[0].quadratic"), 0.032f);

            // Point light 2 (green)
            glUniform3f(glGetUniformLocation(currentShader, "pointLights[1].position"), 2.0f * cos(currentFrame), 0.0f, 2.0f * sin(currentFrame));
            glUniform3f(glGetUniformLocation(currentShader, "pointLights[1].ambient"), 0.0f, 0.1f, 0.0f);
            glUniform3f(glGetUniformLocation(currentShader, "pointLights[1].diffuse"), 0.0f, 0.8f, 0.0f);
            glUniform3f(glGetUniformLocation(currentShader, "pointLights[1].specular"), 0.0f, 1.0f, 0.0f);
            glUniform1f(glGetUniformLocation(currentShader, "pointLights[1].constant"), 1.0f);
            glUniform1f(glGetUniformLocation(currentShader, "pointLights[1].linear"), 0.09f);
            glUniform1f(glGetUniformLocation(currentShader, "pointLights[1].quadratic"), 0.032f);

            // Point light 3 (blue)
            glUniform3f(glGetUniformLocation(currentShader, "pointLights[2].position"), 0.0f, 2.0f * sin(currentFrame), 2.0f * cos(currentFrame));
            glUniform3f(glGetUniformLocation(currentShader, "pointLights[2].ambient"), 0.0f, 0.0f, 0.1f);
            glUniform3f(glGetUniformLocation(currentShader, "pointLights[2].diffuse"), 0.0f, 0.0f, 0.8f);
            glUniform3f(glGetUniformLocation(currentShader, "pointLights[2].specular"), 0.0f, 0.0f, 1.0f);
            glUniform1f(glGetUniformLocation(currentShader, "pointLights[2].constant"), 1.0f);
            glUniform1f(glGetUniformLocation(currentShader, "pointLights[2].linear"), 0.09f);
            glUniform1f(glGetUniformLocation(currentShader, "pointLights[2].quadratic"), 0.032f);

            // Point light 4 (yellow)
            glUniform3f(glGetUniformLocation(currentShader, "pointLights[3].position"), 0.0f, 2.0f * cos(currentFrame), 2.0f * sin(currentFrame));
            glUniform3f(glGetUniformLocation(currentShader, "pointLights[3].ambient"), 0.1f, 0.1f, 0.0f);
            glUniform3f(glGetUniformLocation(currentShader, "pointLights[3].diffuse"), 0.8f, 0.8f, 0.0f);
            glUniform3f(glGetUniformLocation(currentShader, "pointLights[3].specular"), 1.0f, 1.0f, 0.0f);
            glUniform1f(glGetUniformLocation(currentShader, "pointLights[3].constant"), 1.0f);
            glUniform1f(glGetUniformLocation(currentShader, "pointLights[3].linear"), 0.09f);
            glUniform1f(glGetUniformLocation(currentShader, "pointLights[3].quadratic"), 0.032f);

            // Spot light (flashlight following camera)
            glUniform3f(glGetUniformLocation(currentShader, "spotLight.position"), cameraPos.x, cameraPos.y, cameraPos.z);
            glUniform3f(glGetUniformLocation(currentShader, "spotLight.direction"), cameraFront.x, cameraFront.y, cameraFront.z);
            glUniform1f(glGetUniformLocation(currentShader, "spotLight.cutOff"), glm::cos(glm::radians(12.5f)));
            glUniform1f(glGetUniformLocation(currentShader, "spotLight.outerCutOff"), glm::cos(glm::radians(17.5f)));
            glUniform3f(glGetUniformLocation(currentShader, "spotLight.ambient"), 0.1f, 0.1f, 0.1f);
            glUniform3f(glGetUniformLocation(currentShader, "spotLight.diffuse"), 1.0f, 1.0f, 1.0f);
            glUniform3f(glGetUniformLocation(currentShader, "spotLight.specular"), 1.0f, 1.0f, 1.0f);
            glUniform1f(glGetUniformLocation(currentShader, "spotLight.constant"), 1.0f);
            glUniform1f(glGetUniformLocation(currentShader, "spotLight.linear"), 0.09f);
            glUniform1f(glGetUniformLocation(currentShader, "spotLight.quadratic"), 0.032f);

        } else {
            // Single directional light configuration
            glUniform3f(glGetUniformLocation(currentShader, "dirLight.direction"), -0.2f, -1.0f, -0.3f);
            glUniform3f(glGetUniformLocation(currentShader, "dirLight.ambient"), 0.2f, 0.2f, 0.2f);
            glUniform3f(glGetUniformLocation(currentShader, "dirLight.diffuse"), 0.5f, 0.5f, 0.5f);
            glUniform3f(glGetUniformLocation(currentShader, "dirLight.specular"), 1.0f, 1.0f, 1.0f);
        }

        // Render multiple cubes in a grid
        glBindVertexArray(cubeVAO);
        for (int x = -2; x <= 2; x += 2) {
            for (int z = -2; z <= 2; z += 2) {
                glm::mat4 model = glm::mat4(1.0f);
                model = glm::translate(model, glm::vec3(x, 0.0f, z));
                model = glm::rotate(model, currentFrame * glm::radians(20.0f * (x + z + 4)), glm::vec3(0.5f, 1.0f, 0.0f));
                glUniformMatrix4fv(glGetUniformLocation(currentShader, "model"), 1, GL_FALSE, glm::value_ptr(model));
                
                glDrawElements(GL_TRIANGLES, cubeIndices.size(), GL_UNSIGNED_INT, 0);
            }
        }

        // Display current lighting mode
        std::string mode = useMultipleLights ? "Multiple Lights Mode" : "Single Directional Light Mode";
        glfwSetWindowTitle(window, ("Assignment 3: Shaders & Multiple Lighting - " + mode).c_str());

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // Cleanup
    glDeleteVertexArrays(1, &cubeVAO);
    glDeleteBuffers(1, &cubeVBO);
    glDeleteBuffers(1, &cubeEBO);
    glDeleteProgram(singleLightShader);
    glDeleteProgram(multipleLightsShader);

    glfwTerminate();
    return 0;
}

unsigned int compileShader(unsigned int type, const char* source)
{
    unsigned int id = glCreateShader(type);
    glShaderSource(id, 1, &source, nullptr);
    glCompileShader(id);

    int result;
    glGetShaderiv(id, GL_COMPILE_STATUS, &result);
    if (!result) {
        int length;
        glGetShaderiv(id, GL_INFO_LOG_LENGTH, &length);
        char* message = (char*)alloca(length * sizeof(char));
        glGetShaderInfoLog(id, length, &length, message);
        std::cout << "Failed to compile " << (type == GL_VERTEX_SHADER ? "vertex" : "fragment") << " shader!" << std::endl;
        std::cout << message << std::endl;
        glDeleteShader(id);
        return 0;
    }

    return id;
}

unsigned int createShaderProgram(const char* vertexSource, const char* fragmentSource)
{
    unsigned int program = glCreateProgram();
    unsigned int vs = compileShader(GL_VERTEX_SHADER, vertexSource);
    unsigned int fs = compileShader(GL_FRAGMENT_SHADER, fragmentSource);

    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);
    glValidateProgram(program);

    glDeleteShader(vs);
    glDeleteShader(fs);

    return program;
}

void createCube(std::vector<float>& vertices, std::vector<unsigned int>& indices)
{
    // Cube vertices with positions and normals
    float cube[] = {
        // positions          // normals
        -0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,
         0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,
         0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,
        -0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,

        -0.5f, -0.5f,  0.5f,  0.0f,  0.0f, 1.0f,
         0.5f, -0.5f,  0.5f,  0.0f,  0.0f, 1.0f,
         0.5f,  0.5f,  0.5f,  0.0f,  0.0f, 1.0f,
        -0.5f,  0.5f,  0.5f,  0.0f,  0.0f, 1.0f,

        -0.5f,  0.5f,  0.5f, -1.0f,  0.0f,  0.0f,
        -0.5f,  0.5f, -0.5f, -1.0f,  0.0f,  0.0f,
        -0.5f, -0.5f, -0.5f, -1.0f,  0.0f,  0.0f,
        -0.5f, -0.5f,  0.5f, -1.0f,  0.0f,  0.0f,

         0.5f,  0.5f,  0.5f,  1.0f,  0.0f,  0.0f,
         0.5f,  0.5f, -0.5f,  1.0f,  0.0f,  0.0f,
         0.5f, -0.5f, -0.5f,  1.0f,  0.0f,  0.0f,
         0.5f, -0.5f,  0.5f,  1.0f,  0.0f,  0.0f,

        -0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,
         0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,
         0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,
        -0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,

        -0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,
         0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,
         0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,
        -0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f
    };

    unsigned int cubeIndices[] = {
        0, 1, 2, 2, 3, 0,
        4, 5, 6, 6, 7, 4,
        8, 9, 10, 10, 11, 8,
        12, 13, 14, 14, 15, 12,
        16, 17, 18, 18, 19, 16,
        20, 21, 22, 22, 23, 20
    };

    vertices.assign(cube, cube + sizeof(cube) / sizeof(float));
    indices.assign(cubeIndices, cubeIndices + sizeof(cubeIndices) / sizeof(unsigned int));
}

void processInput(GLFWwindow* window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    float cameraSpeed = 2.5f * deltaTime;
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        cameraPos += cameraSpeed * cameraFront;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        cameraPos -= cameraSpeed * cameraFront;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        cameraPos -= glm::normalize(glm::cross(cameraFront, cameraUp)) * cameraSpeed;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        cameraPos += glm::normalize(glm::cross(cameraFront, cameraUp)) * cameraSpeed;
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}