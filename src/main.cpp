#include <iostream>
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <sstream>
#include <fstream>
#include <string>
#include <iostream>
#include "OpenGLUtil.h"
#include <chrono>




int screenWidth = 800, screenHeight = 600;
double lastX, lastY;
bool dragging = false;
double centerX = 0.0, centerY = 0.0;
double scale = 3.0;         // initial vertical span
const double defaultCenterX = 0.0, defaultCenterY = 0.0;
const double defaultScale = 3.0;
int maxIter = 1500;

bool infiniteZoom = false;
bool backwardZoom = false;
float zoomSpeed = 0.5f; // zoom per second

void scroll_cb(GLFWwindow* window, double xoff, double yoff) {
    // zoom about mouse position
    double mouseX, mouseY;
    glfwGetCursorPos(window, &mouseX, &mouseY);
    int width, height;
    glfwGetWindowSize(window, &width, &height);
    // Convert to normalized device coordinates (-1 to 1)
    double nx = 2.0 * mouseX / width - 1.0;
    double ny = 1.0 - 2.0 * mouseY / height;
    // Map to world coordinates before zoom
    double worldX = centerX + nx * scale * ((double)width / (double)height);
    double worldY = centerY + ny * scale;
    double zoomFactor = (yoff > 0) ? 0.8 : 1.25;
    scale *= zoomFactor;
    // Recompute center so the world coordinate under the mouse stays fixed
    centerX = worldX - nx * scale * ((double)width / (double)height);
    centerY = worldY - ny * scale;
}


//Call back function to resize openGL whenever the window changes
void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}

void processInput(GLFWwindow *window) {
    if(glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, true);
    }
    static bool zWasPressed = false;
    if (glfwGetKey(window, GLFW_KEY_Z) == GLFW_PRESS) {
        if (!zWasPressed) {
            infiniteZoom = !infiniteZoom;
            zWasPressed = true;
            backwardZoom = false;
        }
    } else {
        zWasPressed = false;
    }

    static bool xWasPressed = false;
    if (glfwGetKey(window, GLFW_KEY_X) == GLFW_PRESS) {
        if (!xWasPressed) {
            backwardZoom = !backwardZoom;
            xWasPressed = true;
            infiniteZoom = false;
        }
    } else {
        xWasPressed = false;
    }
    
    // Reset view with 'R' key
    static bool rWasPressed = false;
    if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS) {
        if (!rWasPressed) {
            centerX = defaultCenterX;
            centerY = defaultCenterY;
            scale = defaultScale;
            rWasPressed = true;
            infiniteZoom = false;
            backwardZoom = false;
        }
    } else {
        rWasPressed = false;
    }
}


void mouse_btn_cb(GLFWwindow* window, int button, int action, int mods) {
    if (button == GLFW_MOUSE_BUTTON_LEFT) {
        if (action == GLFW_PRESS) {
            dragging = true;
            glfwGetCursorPos(window, &lastX, &lastY);
        } else {
            dragging = false;
        }
    }
}

void cursor_pos_cb(GLFWwindow* window, double xpos, double ypos) {
    if (!dragging) return;
    double dx = xpos - lastX;
    double dy = ypos - lastY;
    lastX = xpos; lastY = ypos;
    // convert pixel deltas to world-space movement
    centerX -= dx / screenWidth * scale * (double)screenWidth / screenHeight;
    centerY += dy / screenHeight * scale; // y flips
}

//Triangle
float vertices[] = {
        -1.0f, -1.0f, // bottom left
         1.0f, -1.0f, // bottom right
        -1.0f,  1.0f, // top left
         1.0f,  1.0f // top right
    };
unsigned int indices[] = {
    1, 2, 0,
    1, 2, 3
    
};
int main() {

    // Initialize libraries
    glfwInit();
    
    //Set hints for OpenGL version and core profile
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    // Create window
    GLFWwindow* window = glfwCreateWindow(screenWidth, screenHeight, "OpenGLExperimentation", NULL, NULL);

    if (window == NULL) {
        std::cout << "Failed to create GLFW window" << std::endl;
        // Destroys library
        glfwTerminate();
        return -1;
    }

    //
    glfwMakeContextCurrent(window);

    // Load OpenGL functions through glad 
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
	    std::cout << "Failed to initialize GLAD" << std::endl;
    }

    // calls a the function when the window is resized
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetScrollCallback(window, scroll_cb);
    glfwSetMouseButtonCallback(window, mouse_btn_cb);
    glfwSetCursorPosCallback(window, cursor_pos_cb);

    GLuint vertexShader = createShader("assets/shaders/triangle.vert", GL_VERTEX_SHADER);
    GLuint fragmentShader = createShader("assets/shaders/triangle.frag", GL_FRAGMENT_SHADER);

    GLuint shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);
    
    // Check success
    {
        int success;
        char infoLog[512];
        glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
        if(!success) {
            glGetProgramInfoLog(shaderProgram, 512, NULL, infoLog);
            
        }
    }


    glDetachShader(shaderProgram, vertexShader);
    glDetachShader(shaderProgram, fragmentShader);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
    

    // Create VAO
    GLuint VAO;
    glGenVertexArrays(1, &VAO);
    glBindVertexArray(VAO);



    // Creating and binding the VBO
    GLuint VBO;
    glGenBuffers(1, &VBO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    // Copy data to the GPU
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);


    GLuint EBO;
    glGenBuffers(1, &EBO);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

    // Tell OpenGL how to interpet the vec3 through layout 0 (aka handle mapping of vbo to shader vertex attributes)
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2*sizeof(float), (void *)0);
    glEnableVertexAttribArray(0);


    // glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);

    glUseProgram(shaderProgram);

    auto start = std::chrono::high_resolution_clock::now();
    auto prev = start;

    while(!glfwWindowShouldClose(window)) {
        //Handle input
        processInput(window);

        // Time management
        auto now = std::chrono::high_resolution_clock::now();
        float t = std::chrono::duration<float>(now - start).count();
        float deltaTime = std::chrono::duration<float>(now - prev).count();
        prev = now;

        // Infinite zoom logic
        if (infiniteZoom) {
            scale *= exp(-zoomSpeed * deltaTime);
        }

        if (backwardZoom) {
            scale *= exp(zoomSpeed * deltaTime);
        }

        //Render
        glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        int w, h; 
        glfwGetFramebufferSize(window, &w, &h);
        
        glUniform2d(glGetUniformLocation(shaderProgram, "u_center"), centerX, centerY);
        glUniform1d(glGetUniformLocation(shaderProgram, "u_scale"), scale);
        glUniform1i(glGetUniformLocation(shaderProgram, "u_maxIter"), maxIter);
        glUniform2d(glGetUniformLocation(shaderProgram, "u_resolution"), (double)w, (double)h);
        glUniform1f(glGetUniformLocation(shaderProgram, "u_time"), t);
        
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT,  0);
        
        // Check call events and swap buffers
        glfwPollEvents();
        glfwSwapBuffers(window);
    }

    glfwTerminate();
    return 0;
}