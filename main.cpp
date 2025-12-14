#define GLEW_STATIC
#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "shader.h"
#include "camera.h"
#include "model.h"
#include "stb_image.h"

#include <iostream>
#include <vector>
#include <cmath>

// Window settings
const unsigned int SCR_WIDTH = 1280;
const unsigned int SCR_HEIGHT = 720;

// Camera
Camera camera(glm::vec3(0.0f, 10.0f, 30.0f));
float lastX = SCR_WIDTH / 2.0f;
float lastY = SCR_HEIGHT / 2.0f;
bool firstMouse = true;

// Timing
float deltaTime = 0.0f;
float lastFrame = 0.0f;

// Feature toggles
bool showNormals = false;
bool showStencil = true;
int selectedObject = 0;

// Orbit parameters
const float ORBIT_RADIUS = 15.0f;
const float ORBIT_RADIUS_OUTER = 25.0f;
const float ORBIT_SPEED = 0.3f;
const int OBJECTS_PER_TYPE = 3;
const int NUM_ROCKETS = 3;

// Function prototypes
// Function prototypes
void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void mouse_callback(GLFWwindow* window, double xpos, double ypos);
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
void processInput(GLFWwindow* window);
unsigned int loadCubemap(std::vector<std::string> faces);
void setupSkybox(unsigned int& skyboxVAO, unsigned int& skyboxVBO);
void setupShadowMap(unsigned int& depthMapFBO, unsigned int& depthMap);
// (Debug cube removed)

int main()
{
    // Initialize GLFW
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_STENCIL_BITS, 8);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Lab 3", NULL, NULL);
    if (window == NULL)
    {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    // Initialize GLEW
    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK)
    {
        std::cout << "Failed to initialize GLEW" << std::endl;
        return -1;
    }

    // OpenGL configuration
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_STENCIL_TEST);
    glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);

    // Build and compile shaders
    Shader basicShader("../shaders/basic.vert", "../shaders/basic.frag");
    Shader sunShader("../shaders/sun.vert", "../shaders/sun.frag");
    Shader skyboxShader("../shaders/skybox.vert", "../shaders/skybox.frag");
    Shader shadowShader("../shaders/shadow.vert", "../shaders/shadow.frag");
    Shader stencilShader("../shaders/stencil.vert", "../shaders/stencil.frag");
    Shader geometryShader("../shaders/geometry.vert", "../shaders/geometry.frag", "../shaders/geometry.geom");

    // Load models
    std::cout << "Loading models..." << std::endl;
    Model sunModel("../models/sun/source/model.glb");
    Model pooModel("../models/poo.glb");
    Model f16Model("../models/low-poly_f16.glb");
    Model moneyModel("../models/low_poly_stack_of_money.glb");
    Model rocketModel("../models/rocket.glb");
    std::cout << "Models loaded!" << std::endl;
    if (sunModel.textures_loaded.size() > 0) {
        std::cout << "Sun model textures: " << sunModel.textures_loaded.size() << std::endl;
    }
    
    // Debug Rocket Model removed
    
    // Setup skybox
    unsigned int skyboxVAO, skyboxVBO;
    setupSkybox(skyboxVAO, skyboxVBO);

    std::vector<std::string> faces = {
        "../textures/skybox/right.png",
        "../textures/skybox/left.png",
        "../textures/skybox/top.png",
        "../textures/skybox/bottom.png",
        "../textures/skybox/front.png",
        "../textures/skybox/back.png"
    };
    unsigned int cubemapTexture = loadCubemap(faces);

    // Setup shadow map
    unsigned int depthMapFBO, depthMap;
    setupShadowMap(depthMapFBO, depthMap);
    const unsigned int SHADOW_WIDTH = 1024, SHADOW_HEIGHT = 1024;

    // Light setup
    // Light setup
    glm::vec3 lightPos(0.0f, 20.0f, 0.0f);
    glm::vec3 lightDir(-0.2f, -1.0f, -0.3f);

    skyboxShader.use();
    skyboxShader.setInt("skybox", 0);

    // Render loop
    while (!glfwWindowShouldClose(window))
    {
        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        processInput(window);

        // Shadow pass
        glm::mat4 lightProjection = glm::ortho(-30.0f, 30.0f, -30.0f, 30.0f, 1.0f, 50.0f);
        glm::mat4 lightView = glm::lookAt(glm::vec3(0.0f, 20.0f, 10.0f), glm::vec3(0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        glm::mat4 lightSpaceMatrix = lightProjection * lightView;

        shadowShader.use();
        shadowShader.setMat4("lightSpaceMatrix", lightSpaceMatrix);
        
        glViewport(0, 0, SHADOW_WIDTH, SHADOW_HEIGHT);
        glBindFramebuffer(GL_FRAMEBUFFER, depthMapFBO);
        glClear(GL_DEPTH_BUFFER_BIT);

        // Render orbiting objects to shadow map
        for (int i = 0; i < OBJECTS_PER_TYPE * 3; i++) {
            float angle = currentFrame * ORBIT_SPEED + (i * 2.0f * glm::pi<float>() / (OBJECTS_PER_TYPE * 3));
            float x = ORBIT_RADIUS * cos(angle);
            float z = ORBIT_RADIUS * sin(angle);
            
            glm::mat4 model = glm::mat4(1.0f);
            model = glm::translate(model, glm::vec3(x, 0.0f, z));
            model = glm::rotate(model, angle, glm::vec3(0.0f, 1.0f, 0.0f));
            
            int objectType = i % 3;
            if (objectType == 0) {
                model = glm::rotate(model, glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
                model = glm::scale(model, glm::vec3(0.9f));
                shadowShader.setMat4("model", model);
                pooModel.Draw(shadowShader);
            } else if (objectType == 1) {
                model = glm::rotate(model, glm::radians(90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
                model = glm::scale(model, glm::vec3(3.0f));
                shadowShader.setMat4("model", model);
                f16Model.Draw(shadowShader);
            } else {
                model = glm::scale(model, glm::vec3(0.5f));
                shadowShader.setMat4("model", model);
                moneyModel.Draw(shadowShader);
            }
        }

        // Render rockets (outer orbit) to shadow map
        for (int i = 0; i < NUM_ROCKETS; i++) {
            float angle = currentFrame * (ORBIT_SPEED * 0.7f) + (i * 2.0f * glm::pi<float>() / NUM_ROCKETS); 
            float x = ORBIT_RADIUS_OUTER * cos(angle);
            float z = ORBIT_RADIUS_OUTER * sin(angle);
            
            glm::mat4 model = glm::mat4(1.0f);
            model = glm::translate(model, glm::vec3(x, 1.0f, z)); // Raised orbit to Y=10.0
            model = glm::rotate(model, angle, glm::vec3(0.0f, 1.0f, 0.0f));
            model = glm::rotate(model, glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f)); 
            model = glm::scale(model, glm::vec3(60.0f)); // Scaled up 3x from 20.0 (total huge)
            
            shadowShader.setMat4("model", model);
            // Disable culling for rocket shadows too
            glDisable(GL_CULL_FACE);
            rocketModel.Draw(shadowShader);
            glEnable(GL_CULL_FACE);
        }

        glBindFramebuffer(GL_FRAMEBUFFER, 0);

        // Main render pass
        glViewport(0, 0, SCR_WIDTH, SCR_HEIGHT);
        glClearColor(0.05f, 0.05f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

        glm::mat4 projection = glm::perspective(glm::radians(camera.Zoom), (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 100.0f);
        glm::mat4 view = camera.GetViewMatrix();

        // Render Sun (center)
        sunShader.use();
        sunShader.setMat4("projection", projection);
        sunShader.setMat4("view", view);
        sunShader.setFloat("time", currentFrame);
        sunShader.setVec3("sunColor", glm::vec3(1.0f, 0.8f, 0.2f));
        sunShader.setBool("hasTexture", sunModel.textures_loaded.size() > 0);

        glm::mat4 sunModelMatrix = glm::mat4(1.0f);
        sunModelMatrix = glm::scale(sunModelMatrix, glm::vec3(3.0f)); // Adjust scale for sun
        sunShader.setMat4("model", sunModelMatrix);
        sunModel.Draw(sunShader);

        // Setup basic shader for orbiting objects
        basicShader.use();
        basicShader.setMat4("projection", projection);
        basicShader.setMat4("view", view);
        basicShader.setMat4("lightSpaceMatrix", lightSpaceMatrix);
        basicShader.setVec3("viewPos", camera.Position);

        // Point light (sun)
        basicShader.setVec3("pointLight.position", glm::vec3(0.0f, 0.0f, 0.0f));
        basicShader.setVec3("pointLight.ambient", glm::vec3(0.35f)); // Reduced from 0.5
        basicShader.setVec3("pointLight.diffuse", glm::vec3(1.2f));  // Reduced from 1.5
        basicShader.setVec3("pointLight.specular", glm::vec3(1.0f));
        // Adjusted attenuation for distance ~50
        basicShader.setFloat("pointLight.constant", 1.0f);
        basicShader.setFloat("pointLight.linear", 0.022f); // Reduced from 0.045
        basicShader.setFloat("pointLight.quadratic", 0.0019f); // Reduced from 0.0075

        // Directional light
        basicShader.setVec3("dirLight.direction", lightDir);
        basicShader.setVec3("dirLight.ambient", glm::vec3(0.2f)); // Reduced from 0.3
        basicShader.setVec3("dirLight.diffuse", glm::vec3(0.6f)); // Reduced from 0.8
        basicShader.setVec3("dirLight.specular", glm::vec3(0.5f));

        // Bind shadow map
        glActiveTexture(GL_TEXTURE15);
        glBindTexture(GL_TEXTURE_2D, depthMap);
        basicShader.setInt("shadowMap", 15);

        // Render orbiting objects (9 total: 3 poo, 3 f16, 3 money, alternating)
        glStencilFunc(GL_ALWAYS, 1, 0xFF);
        glStencilMask(0xFF);

        for (int i = 0; i < OBJECTS_PER_TYPE * 3; i++) {
            float angle = currentFrame * ORBIT_SPEED + (i * 2.0f * glm::pi<float>() / (OBJECTS_PER_TYPE * 3));
            float x = ORBIT_RADIUS * cos(angle);
            float z = ORBIT_RADIUS * sin(angle);
            
            glm::mat4 model = glm::mat4(1.0f);
            model = glm::translate(model, glm::vec3(x, 0.0f, z));
            model = glm::rotate(model, angle, glm::vec3(0.0f, 1.0f, 0.0f));
            
            int objectType = i % 3;
            
            // Enable stencil for selected object
            if (showStencil && i == selectedObject) {
                glStencilFunc(GL_ALWAYS, 1, 0xFF);
                glStencilMask(0xFF);
            } else {
                glStencilMask(0x00);
            }

            if (objectType == 0) {
                // Poo
                model = glm::rotate(model, glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
                model = glm::scale(model, glm::vec3(0.9f));
                basicShader.setMat4("model", model);
                basicShader.setBool("hasTexture", pooModel.textures_loaded.size() > 0);
                basicShader.setVec3("objectColor", glm::vec3(0.3f, 0.2f, 0.1f)); // Dimmed by 50% (from 0.6, 0.4, 0.2)
                pooModel.Draw(basicShader);
            } else if (objectType == 1) {
                // F16
                model = glm::rotate(model, glm::radians(90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
                model = glm::scale(model, glm::vec3(3.0f));
                basicShader.setMat4("model", model);
                basicShader.setBool("hasTexture", f16Model.textures_loaded.size() > 0);
                basicShader.setVec3("objectColor", glm::vec3(0.5f, 0.5f, 0.6f));
                f16Model.Draw(basicShader);
            } else {
                // Money
                model = glm::scale(model, glm::vec3(0.5f));
                basicShader.setMat4("model", model);
                basicShader.setBool("hasTexture", moneyModel.textures_loaded.size() > 0);
                basicShader.setVec3("objectColor", glm::vec3(0.2f, 0.7f, 0.2f));
                moneyModel.Draw(basicShader);
            }

            // Draw stencil outline for selected object
            if (showStencil && i == selectedObject) {
                glStencilFunc(GL_NOTEQUAL, 1, 0xFF);
                glStencilMask(0x00);
                glDisable(GL_DEPTH_TEST);

                stencilShader.use();
                stencilShader.setMat4("projection", projection);
                stencilShader.setMat4("view", view);
                stencilShader.setVec3("outlineColor", glm::vec3(1.0f, 0.5f, 0.0f));

                glm::mat4 outlineModel = glm::mat4(1.0f);
                outlineModel = glm::translate(outlineModel, glm::vec3(x, 0.0f, z));
                outlineModel = glm::rotate(outlineModel, angle, glm::vec3(0.0f, 1.0f, 0.0f));
                
                if (objectType == 0) {
                    outlineModel = glm::rotate(outlineModel, glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
                    outlineModel = glm::scale(outlineModel, glm::vec3(0.95f));
                    stencilShader.setMat4("model", outlineModel);
                    pooModel.Draw(stencilShader);
                } else if (objectType == 1) {
                    outlineModel = glm::rotate(outlineModel, glm::radians(90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
                    outlineModel = glm::scale(outlineModel, glm::vec3(3.2f));
                    stencilShader.setMat4("model", outlineModel);
                    f16Model.Draw(stencilShader);
                } else {
                    outlineModel = glm::scale(outlineModel, glm::vec3(0.52f));
                    stencilShader.setMat4("model", outlineModel);
                    moneyModel.Draw(stencilShader);
                }

                glStencilMask(0xFF);
                glStencilFunc(GL_ALWAYS, 0, 0xFF);
                glEnable(GL_DEPTH_TEST);
                
                basicShader.use();
            }
        }

        // Render rockets (outer orbit)
        for (int i = 0; i < NUM_ROCKETS; i++) {
            float angle = currentFrame * (ORBIT_SPEED * 0.7f) + (i * 2.0f * glm::pi<float>() / NUM_ROCKETS);
            float x = ORBIT_RADIUS_OUTER * cos(angle);
            float z = ORBIT_RADIUS_OUTER * sin(angle);
            
            glm::mat4 model = glm::mat4(1.0f);
            model = glm::translate(model, glm::vec3(x, 1.0f, z)); // Raised orbit to Y=1.0
            model = glm::rotate(model, angle, glm::vec3(0.0f, 1.0f, 0.0f));
            model = glm::rotate(model, glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f)); 
            model = glm::scale(model, glm::vec3(60.0f)); // Scaled up 3x from 20.0

            int objectIndex = OBJECTS_PER_TYPE * 3 + i;

            if (showStencil && objectIndex == selectedObject) {
                glStencilFunc(GL_ALWAYS, 1, 0xFF);
                glStencilMask(0xFF);
            } else {
                glStencilMask(0x00);
            }

            basicShader.setMat4("model", model);
            basicShader.setBool("hasTexture", rocketModel.textures_loaded.size() > 0);
            basicShader.setVec3("objectColor", glm::vec3(0.8f, 0.2f, 0.2f)); 
            
            glDisable(GL_CULL_FACE); // Disable culling ensures it is visible from all angles
            rocketModel.Draw(basicShader);
            glEnable(GL_CULL_FACE);

            if (showStencil && objectIndex == selectedObject) {
                glStencilFunc(GL_NOTEQUAL, 1, 0xFF);
                glStencilMask(0x00);
                glDisable(GL_DEPTH_TEST);

                stencilShader.use();
                stencilShader.setMat4("projection", projection);
                stencilShader.setMat4("view", view);
                stencilShader.setVec3("outlineColor", glm::vec3(1.0f, 0.5f, 0.0f));

                glm::mat4 outlineModel = glm::scale(model, glm::vec3(1.05f));
                stencilShader.setMat4("model", outlineModel);
                
                glDisable(GL_CULL_FACE);
                rocketModel.Draw(stencilShader);
                glEnable(GL_CULL_FACE);

                glStencilMask(0xFF);
                glStencilFunc(GL_ALWAYS, 0, 0xFF);
                glEnable(GL_DEPTH_TEST);
                
                basicShader.use();
            }
        }

        // Draw geometry shader normals visualization
        if (showNormals) {
            geometryShader.use();
            geometryShader.setMat4("projection", projection);
            geometryShader.setMat4("view", view);
            geometryShader.setVec3("normalColor", glm::vec3(1.0f, 1.0f, 0.0f));
            
            // Draw normals for sun
            geometryShader.setMat4("model", sunModelMatrix);
            sunModel.Draw(geometryShader);
        }

        // Draw skybox last
        glDepthFunc(GL_LEQUAL);
        skyboxShader.use();
        view = glm::mat4(glm::mat3(camera.GetViewMatrix())); // Remove translation
        skyboxShader.setMat4("view", view);
        skyboxShader.setMat4("projection", projection);

        glBindVertexArray(skyboxVAO);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_CUBE_MAP, cubemapTexture);
        glDrawArrays(GL_TRIANGLES, 0, 36);
        glBindVertexArray(0);
        glDepthFunc(GL_LESS);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteVertexArrays(1, &skyboxVAO);
    glDeleteBuffers(1, &skyboxVBO);

    glfwTerminate();
    return 0;
}

void processInput(GLFWwindow* window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        camera.ProcessKeyboard(FORWARD, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        camera.ProcessKeyboard(BACKWARD, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        camera.ProcessKeyboard(LEFT, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        camera.ProcessKeyboard(RIGHT, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)
        camera.ProcessKeyboard(UP, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS)
        camera.ProcessKeyboard(DOWN, deltaTime);

    // Toggle features
    static bool nPressed = false;
    if (glfwGetKey(window, GLFW_KEY_N) == GLFW_PRESS && !nPressed) {
        showNormals = !showNormals;
        nPressed = true;
    }
    if (glfwGetKey(window, GLFW_KEY_N) == GLFW_RELEASE)
        nPressed = false;

    static bool oPressed = false;
    if (glfwGetKey(window, GLFW_KEY_O) == GLFW_PRESS && !oPressed) {
        showStencil = !showStencil;
        oPressed = true;
    }
    if (glfwGetKey(window, GLFW_KEY_O) == GLFW_RELEASE)
        oPressed = false;

    // Select object for stencil outline
    static bool tabPressed = false;
    if (glfwGetKey(window, GLFW_KEY_TAB) == GLFW_PRESS && !tabPressed) {
        // Total objects = 9 (inner) + 3 (outer) = 12
        selectedObject = (selectedObject + 1) % (OBJECTS_PER_TYPE * 3 + NUM_ROCKETS);
        tabPressed = true;
    }
    if (glfwGetKey(window, GLFW_KEY_TAB) == GLFW_RELEASE)
        tabPressed = false;
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}

void mouse_callback(GLFWwindow* window, double xposIn, double yposIn)
{
    float xpos = static_cast<float>(xposIn);
    float ypos = static_cast<float>(yposIn);

    if (firstMouse)
    {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos;

    lastX = xpos;
    lastY = ypos;

    camera.ProcessMouseMovement(xoffset, yoffset);
}

void scroll_callback(GLFWwindow* window, double xoffset, double yoffset)
{
    camera.ProcessMouseScroll(static_cast<float>(yoffset));
}

void setupShadowMap(unsigned int& depthMapFBO, unsigned int& depthMap)
{
    const unsigned int SHADOW_WIDTH = 1024, SHADOW_HEIGHT = 1024;
    
    glGenFramebuffers(1, &depthMapFBO);
    
    glGenTextures(1, &depthMap);
    glBindTexture(GL_TEXTURE_2D, depthMap);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, SHADOW_WIDTH, SHADOW_HEIGHT, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    float borderColor[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);
    
    glBindFramebuffer(GL_FRAMEBUFFER, depthMapFBO);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthMap, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glReadBuffer(GL_NONE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

// Helper to resize image data (Nearest Neighbor)
unsigned char* resizeImage(unsigned char* src, int w, int h, int channels, int newW, int newH) {
    unsigned char* dst = (unsigned char*)malloc(newW * newH * channels);
    for (int y = 0; y < newH; y++) {
        for (int x = 0; x < newW; x++) {
            int srcX = (x * w) / newW;
            int srcY = (y * h) / newH;
            
            int srcIdx = (srcY * w + srcX) * channels;
            int dstIdx = (y * newW + x) * channels;
            
            for (int c = 0; c < channels; c++) {
                dst[dstIdx + c] = src[srcIdx + c];
            }
        }
    }
    return dst;
}

// Loads a cubemap texture from 6 individual texture faces
// Order:
// +X (right)
// -X (left)
// +Y (top)
// -Y (bottom)
// +Z (front) 
// -Z (back)
unsigned int loadCubemap(std::vector<std::string> faces)
{
    unsigned int textureID;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_CUBE_MAP, textureID);

    int width, height, nrChannels;
    int targetSize = 512; // Force all faces to this size

    for (unsigned int i = 0; i < faces.size(); i++)
    {
        unsigned char* data = stbi_load(faces[i].c_str(), &width, &height, &nrChannels, 0);
        if (data)
        {
            GLenum format = GL_RGB;
            if (nrChannels == 4) format = GL_RGBA;

            if (width != targetSize || height != targetSize) {
                // Resize needed
                unsigned char* newData = resizeImage(data, width, height, nrChannels, targetSize, targetSize);
                stbi_image_free(data); // Free original
                data = newData;        // Point to new buffer
                
                glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, format, targetSize, targetSize, 0, format, GL_UNSIGNED_BYTE, data);
                free(data); // Free manually allocated buffer
                std::cout << "Loaded face[" << i << "]: " << faces[i] << " (RESIZED " << width << "x" << height << " -> " << targetSize << "x" << targetSize << ")" << std::endl;
            } else {
                // No resize needed
                glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
                stbi_image_free(data); // Free stbi buffer
                std::cout << "Loaded face[" << i << "]: " << faces[i] << " (" << width << "x" << height << ")" << std::endl;
            }
        }
        else
        {
            std::cout << "ERROR::CUBEMAP::TEXTURE_FAILED_TO_LOAD Path: " << faces[i] << std::endl;
            stbi_image_free(data);
        }
    }
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

    return textureID;
}

void setupSkybox(unsigned int& skyboxVAO, unsigned int& skyboxVBO)
{
    float skyboxVertices[] = {
        // positions          
        -1.0f,  1.0f, -1.0f,
        -1.0f, -1.0f, -1.0f,
         1.0f, -1.0f, -1.0f,
         1.0f, -1.0f, -1.0f,
         1.0f,  1.0f, -1.0f,
        -1.0f,  1.0f, -1.0f,

        -1.0f, -1.0f,  1.0f,
        -1.0f, -1.0f, -1.0f,
        -1.0f,  1.0f, -1.0f,
        -1.0f,  1.0f, -1.0f,
        -1.0f,  1.0f,  1.0f,
        -1.0f, -1.0f,  1.0f,

         1.0f, -1.0f, -1.0f,
         1.0f, -1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,
         1.0f,  1.0f, -1.0f,
         1.0f, -1.0f, -1.0f,

        -1.0f, -1.0f,  1.0f,
        -1.0f,  1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,
         1.0f, -1.0f,  1.0f,
        -1.0f, -1.0f,  1.0f,

        -1.0f,  1.0f, -1.0f,
         1.0f,  1.0f, -1.0f,
         1.0f,  1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,
        -1.0f,  1.0f,  1.0f,
        -1.0f,  1.0f, -1.0f,

        -1.0f, -1.0f, -1.0f,
        -1.0f, -1.0f,  1.0f,
         1.0f, -1.0f, -1.0f,
         1.0f, -1.0f, -1.0f,
        -1.0f, -1.0f,  1.0f,
         1.0f, -1.0f,  1.0f
    };

    glGenVertexArrays(1, &skyboxVAO);
    glGenBuffers(1, &skyboxVBO);
    glBindVertexArray(skyboxVAO);
    glBindBuffer(GL_ARRAY_BUFFER, skyboxVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(skyboxVertices), &skyboxVertices, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
}