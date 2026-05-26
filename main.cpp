#include <iostream>
#include <glad/glad.h>
#include <glfw/glfw3.h>
#include <chrono>
#include <thread>
#include <cstring>
#include <winsock2.h>

// 前向声明
void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void processInput(GLFWwindow *window);

// 设置
const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 600;

// 顶点着色器
const char *vertexShaderSource = "#version 330 core\n"
    "layout (location = 0) in vec3 aPos;\n"
    "layout (location = 1) in vec3 aColor;\n"
    "out vec3 ourColor;\n"
    "uniform float uTime;\n"
    "void main()\n"
    "{\n"
    "    float angle = uTime * 0.5;\n"
    "    float x = aPos.x * cos(angle) - aPos.y * sin(angle);\n"
    "    float y = aPos.x * sin(angle) + aPos.y * cos(angle);\n"
    "    gl_Position = vec4(x, y, aPos.z, 1.0);\n"
    "    ourColor = aColor;\n"
    "}";

// 片段着色器
const char *fragmentShaderSource = "#version 330 core\n"
    "out vec4 FragColor;\n"
    "in vec3 ourColor;\n"
    "void main()\n"
    "{\n"
    "    FragColor = vec4(ourColor, 1.0f);\n"
    "}";

// 后处理着色器
const char *postVertexShaderSource = "#version 330 core\n"
    "layout (location = 0) in vec3 aPos;\n"
    "layout (location = 1) in vec2 aTexCoord;\n"
    "out vec2 TexCoord;\n"
    "void main()\n"
    "{\n"
    "    gl_Position = vec4(aPos, 1.0);\n"
    "    TexCoord = aTexCoord;\n"
    "}";

const char *postFragmentShaderSource = "#version 330 core\n"
    "out vec4 FragColor;\n"
    "in vec2 TexCoord;\n"
    "uniform sampler2D screenTexture;\n"
    "void main()\n"
    "{\n"
    "    FragColor = texture(screenTexture, TexCoord);\n"
    "}";

int main()
{
    // 初始化 GLFW
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    // 创建窗口
    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "OpenGL Video Stream", NULL, NULL);
    if (window == NULL)
    {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    // 初始化 GLAD
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    // 编译着色器
    unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);

    unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);

    unsigned int shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    // 后处理着色器
    unsigned int postVertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(postVertexShader, 1, &postVertexShaderSource, NULL);
    glCompileShader(postVertexShader);

    unsigned int postFragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(postFragmentShader, 1, &postFragmentShaderSource, NULL);
    glCompileShader(postFragmentShader);

    unsigned int postShaderProgram = glCreateProgram();
    glAttachShader(postShaderProgram, postVertexShader);
    glAttachShader(postShaderProgram, postFragmentShader);
    glLinkProgram(postShaderProgram);

    glDeleteShader(postVertexShader);
    glDeleteShader(postFragmentShader);

    // 顶点数据
    float vertices[] = {
        // 位置         // 颜色
         0.5f, -0.5f, 0.0f,  1.0f, 0.0f, 0.0f,
        -0.5f, -0.5f, 0.0f,  0.0f, 1.0f, 0.0f,
         0.0f,  0.5f, 0.0f,  0.0f, 0.0f, 1.0f
    };

    // 后处理顶点数据
    float postVertices[] = {
        // 位置            // 纹理坐标
        1.0f,  1.0f, 0.0f,  1.0f, 1.0f,
        1.0f, -1.0f, 0.0f,  1.0f, 0.0f,
       -1.0f, -1.0f, 0.0f,  0.0f, 0.0f,
       -1.0f,  1.0f, 0.0f,  0.0f, 1.0f
    };
    unsigned int postIndices[] = {
        0, 1, 3,
        1, 2, 3
    };

    // 顶点数组对象
    GLuint VAO, VBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    // 位置属性
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    // 颜色属性
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // 后处理对象
    GLuint postVAO, postVBO, postEBO;
    glGenVertexArrays(1, &postVAO);
    glGenBuffers(1, &postVBO);
    glGenBuffers(1, &postEBO);

    glBindVertexArray(postVAO);
    glBindBuffer(GL_ARRAY_BUFFER, postVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(postVertices), postVertices, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, postEBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(postIndices), postIndices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // 解绑 VAO
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    // 创建帧缓冲对象
    GLuint FBO;
    glGenFramebuffers(1, &FBO);
    glBindFramebuffer(GL_FRAMEBUFFER, FBO);

    // 创建纹理附件
    GLuint textureColorbuffer;
    glGenTextures(1, &textureColorbuffer);
    glBindTexture(GL_TEXTURE_2D, textureColorbuffer);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, SCR_WIDTH, SCR_HEIGHT, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, textureColorbuffer, 0);

    // 创建渲染缓冲对象
    GLuint RBO;
    glGenRenderbuffers(1, &RBO);
    glBindRenderbuffer(GL_RENDERBUFFER, RBO);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, SCR_WIDTH, SCR_HEIGHT);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, RBO);

    // 检查帧缓冲是否完整
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        std::cout << "ERROR::FRAMEBUFFER:: Framebuffer is not complete!" << std::endl;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    // 初始化 Winsock
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "WSAStartup failed" << std::endl;
        return -1;
    }

    // 创建 UDP 套接字
    SOCKET udpSocket = socket(AF_INET, SOCK_DGRAM, 0);
    if (udpSocket == INVALID_SOCKET) {
        std::cerr << "socket creation failed" << std::endl;
        WSACleanup();
        return -1;
    }

    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(5000); // 推流端口
    serverAddr.sin_addr.s_addr = inet_addr("127.0.0.1"); // 本地测试

    // 渲染循环
    float lastTime = glfwGetTime();
    while (!glfwWindowShouldClose(window))
    {
        // 处理输入
        processInput(window);

        // 计算时间差
        float currentTime = glfwGetTime();
        float deltaTime = currentTime - lastTime;
        lastTime = currentTime;

        // 第一阶段：渲染到帧缓冲
        glBindFramebuffer(GL_FRAMEBUFFER, FBO);
        glViewport(0, 0, SCR_WIDTH, SCR_HEIGHT);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glUseProgram(shaderProgram);

        // 传递时间到着色器
        glUniform1f(glGetUniformLocation(shaderProgram, "uTime"), currentTime);

        glBindVertexArray(VAO);
        glDrawArrays(GL_TRIANGLES, 0, 3);

        // 第二阶段：渲染帧缓冲到屏幕
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(0, 0, SCR_WIDTH, SCR_HEIGHT);
        glClear(GL_COLOR_BUFFER_BIT);

        glUseProgram(postShaderProgram);
        glBindVertexArray(postVAO);
        glBindTexture(GL_TEXTURE_2D, textureColorbuffer);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

        // 第三阶段：视频流处理（简化版，实际应用中需要集成NVENC）
        // 注意：实际应用中应使用NVIDIA NVENC API进行GPU硬件编码
        // 以下为简化示例，仅发送固定数据包
        if (currentTime - lastTime >= 0.033f) { // 约30fps
            char packet[1024];
            memset(packet, 0, sizeof(packet));
            // 实际应用中应填充H.265编码数据
            // 这里仅发送测试数据
            snprintf(packet, sizeof(packet), "H.265 frame at time: %.2f", currentTime);

            sendto(udpSocket, packet, strlen(packet), 0,
                   (sockaddr*)&serverAddr, sizeof(serverAddr));
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // 清理
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteVertexArrays(1, &postVAO);
    glDeleteBuffers(1, &postVBO);
    glDeleteBuffers(1, &postEBO);
    glDeleteFramebuffers(1, &FBO);

    closesocket(udpSocket);
    WSACleanup();
    glfwTerminate();
    return 0;
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}

void processInput(GLFWwindow *window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
}

// 注意：实际应用中需要集成NVIDIA NVENC SDK进行硬件编码
// 以下是简要说明：
// 1. 使用CUDA-OpenGL互操作将FBO纹理注册到CUDA
// 2. 将纹理数据传递给NVENC进行H.265编码
// 3. 获取编码后的bitstream并通过UDP发送
// 4. 避免CPU-GPU数据拷贝，尽量在GPU内存中处理