//
// Created on 2025/1/17.
//
// Node APIs are not fully supported. To solve the compilation error of the interface cannot be found,
// please include "napi/native_api.h".

#include "test.h"
//#include "glm/gtc/matrix_inverse.inl"
#include "tools.h"
#include <GLES3/gl31.h>

Test *Test::instance_ = nullptr;

const std::string vertex_shader_path_2d = "shaders/2d_vshader";
const std::string fragment_shader_path_2d = "shaders/2d_fshader";
const std::string texture_path_2d = "textures/texture_2d.png";

const std::string shadow_v = "shaders/shadow_v";
const std::string shadow_f = "shaders/shadow_f";
const std::string simple_v = "shaders/simple_v";
const std::string simple_f = "shaders/simple_f";
const std::string quad_v = "shaders/quad_v";
const std::string quad_f = "shaders/quad_f";
const std::string alpha_v = "shaders/alpha_v";
const std::string alpha_f = "shaders/alpha_f";
const std::string texture_v = "shaders/texture_v";
const std::string texture_f = "shaders/texture_f";

const std::string texture_window = "textures/blending_transparent_window.png";
const std::string texture_metal = "textures/metal.png";

const std::string texture_color = "textures/rustediron2_basecolor.png";
const std::string texture_normal = "textures/rustediron2_normal.png";
const std::string texture_roughness = "textures/rustediron2_roughness.png";
const std::string texture_metallic = "textures/rustediron2_metallic.png";

const std::string teapot = "models/teapot.obj";
const std::string bolts = "models/rusty_bolts_(OBJ).obj";

GLfloat vertices_2d[] = {
        // positions          // colors           // texture coords
        1.0f,  1.0f,  0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, // top right
        1.0f,  -1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, // bottom right
        -1.0f, -1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, // bottom left
        -1.0f, 1.0f,  0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f  // top left
};
GLuint indices_2d[] = {
        0, 1, 3, // first triangle
        1, 2, 3  // second triangle
};

std::vector<GLfloat> vertices_3d;
std::vector<GLuint> indices_3d;

Test *Test::GetInstance() {
    if (Test::instance_ == nullptr){
        Test::instance_ = new Test();
    }
    return Test::instance_;
}

int Test::Init(void *window, int32_t width, int32_t height) {
    LOGI("Init window = %{public}p, w = %{public}d, h = %{public}d.", window, width, height);
    this->mEglWindow = reinterpret_cast<EGLNativeWindowType>(window);
    this->height = height;
    this->width = width;

    this->mEGLDisplay = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (this->mEGLDisplay == EGL_NO_DISPLAY) {
        LOGE("unable to get EGL display.");
        return -1;
    }

    EGLint eglMajVers, eglMinVers;
    if (!eglInitialize(this->mEGLDisplay, &eglMajVers, &eglMinVers)) {
        this->mEGLDisplay = EGL_NO_DISPLAY;
        LOGE("unable to initialize display");
        return -1;
    }

    int attribList[] = {EGL_SURFACE_TYPE,
                        EGL_WINDOW_BIT,
                        EGL_RED_SIZE,
                        8,
                        EGL_GREEN_SIZE,
                        8,
                        EGL_BLUE_SIZE,
                        8,
                        EGL_ALPHA_SIZE,
                        8,
                        EGL_DEPTH_SIZE,
                        24,
                        EGL_RENDERABLE_TYPE,
                        EGL_OPENGL_ES2_BIT,
                        EGL_NONE};
    int configsNum;
    if (eglChooseConfig(this->mEGLDisplay, attribList, &this->mEGLConfig, 1, &configsNum) != EGL_TRUE) {
        LOGE("eglChooseConfig ERROR");
        return NULL;
    }
    if (this->mEGLConfig == EGL_NO_CONFIG_KHR) {
        LOGE("GLContextInit config ERROR");
        return -1;
    }
    
    EGLint winAttribs[] = {EGL_RENDER_BUFFER, EGL_BACK_BUFFER, EGL_NONE};
    if (this->mEglWindow) {
        this->mEGLSurface = eglCreateWindowSurface(this->mEGLDisplay, this->mEGLConfig, this->mEglWindow, winAttribs);
        if (this->mEGLSurface == EGL_NO_SURFACE) {
            LOGE("eglCreateContext eglSurface is null");
            return -1;
        }
    }

    /* Create EGLContext from */
    int attrib3_list[] = {EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE};

    this->mEGLContext = eglCreateContext(this->mEGLDisplay, this->mEGLConfig, this->mSharedEGLContext, attrib3_list);

    LOGI("Init success.");
    return 0;
}

int32_t Test::Quit(void) {
    EGLBoolean ret = eglDestroySurface(this->mEGLDisplay, this->mEGLSurface);
    if (!ret) {
        LOGW("eglDestroySurface failure.");
    }

    ret = eglDestroyContext(this->mEGLDisplay, this->mEGLContext);
    if (!ret) {
        LOGW("eglDestroyContext failure.");
    }

    ret = eglTerminate(this->mEGLDisplay);
    if (!ret) {
        LOGW("eglTerminate failure.");
    }

    OH_ResourceManager_ReleaseNativeResourceManager(this->resMgr);

    this->mEGLSurface = NULL;
    this->mEGLContext = NULL;
    this->mEGLDisplay = NULL;

    LOGE("Quit success.");
    return 0;
}

void Test::SetMgr(NativeResourceManager *mgr){
    Test::GetInstance()->resMgr = mgr;
}

void Test::TimeUp() { this->time_up = true; }

void Test::Start_2D() {
    if (!this->renderThread.joinable()) { // 确保没有正在运行的线程
        this->is_rendering = true;
        this->renderThread = std::thread(&Test::Render_2D, this);
    }
}

void Test::Start_3D() {
    if (!this->renderThread.joinable()) { // 确保没有正在运行的线程
        this->is_rendering = true;
        this->renderThread = std::thread(&Test::Render_3D, this);
    }
}

void Test::EndLoop() {
    this->is_rendering = false;
    if (this->renderThread.joinable()) { // 确保线程存在且可以 join
        this->renderThread.join();       // 等待线程结束
    }
    LOGI("Render Stopped.");
}

void Test::Render_2D() {
    if (eglMakeCurrent(this->mEGLDisplay, this->mEGLSurface, this->mEGLSurface, this->mEGLContext) == EGL_FALSE) {
        LOGE("eglMakeCurrent error = %{public}d", eglGetError());
    }

    std::string vertexShaderCode = ReadFileToString(vertex_shader_path_2d, this->resMgr);
    std::string fragmentShaderCode = ReadFileToString(fragment_shader_path_2d, this->resMgr);
    if (vertexShaderCode.empty() || fragmentShaderCode.empty()) {
        LOGE("Failed to load shader files.");
        return;
    }

    this->mProgramHandle1 = CreateProgram(vertexShaderCode.c_str(), fragmentShaderCode.c_str());
    if (!this->mProgramHandle1) {
        LOGE("Could not CreateProgram");
        return;
    }
    
    GLfloat scrollOffset = 0.0f;

    GLuint texture = LoadTexture(texture_path_2d.c_str(), this->resMgr);
    if (!texture) {
        LOGE("Could not LoadTexture");
        return;
    }

    GLuint VBO, VAO, EBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices_2d), vertices_2d, GL_DYNAMIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices_2d), indices_2d, GL_DYNAMIC_DRAW);
    
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(GLfloat), (void *)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(GLfloat), (void *)(3 * sizeof(GLfloat)));
    glEnableVertexAttribArray(1);

    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(GLfloat), (void *)(6 * sizeof(GLfloat)));
    glEnableVertexAttribArray(2);

    glActiveTexture(GL_TEXTURE0); // 纹理
    glBindTexture(GL_TEXTURE_2D, texture);
    
    glUseProgram(this->mProgramHandle1);
    while (this->is_rendering == true) {
        glClearColor(0.0f, 1.0f, 1.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        scrollOffset += 0.01f;
        if (scrollOffset > 1.0f)
            scrollOffset -= 1.0f; // 循环滚动
        glUniform1f(glGetUniformLocation(this->mProgramHandle1, "scrollOffset"), scrollOffset);

        glBindTexture(GL_TEXTURE_2D, texture);

        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

        if (eglSwapBuffers(this->mEGLDisplay, this->mEGLSurface) == EGL_FALSE) {
            LOGE("eglSwapBuffers failed");
        }
    }
    
    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    if (eglSwapBuffers(this->mEGLDisplay, this->mEGLSurface) == EGL_FALSE) {
        LOGE("eglSwapBuffers failed");
    }
    glBindVertexArray(0);

    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteBuffers(1, &EBO);
}

void Test::Render_3D() {
    if (eglMakeCurrent(this->mEGLDisplay, this->mEGLSurface, this->mEGLSurface, this->mEGLContext) == EGL_FALSE) {
        LOGE("eglMakeCurrent error = %{public}d", eglGetError());
    }
    eglSwapInterval(this->mEGLDisplay, 0);
    
    Test_shadow();
    Test_alpha();
    Test_texture();

    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    if (eglSwapBuffers(this->mEGLDisplay, this->mEGLSurface) == EGL_FALSE) {
        LOGE("eglSwapBuffers failed");
    }
}

void Test::Test_shadow(){
    this->time_up = false;
    
    // 阴影纹理获取准备
    std::string vertexShaderCode = ReadFileToString(simple_v, this->resMgr);
    std::string fragmentShaderCode = ReadFileToString(simple_f, this->resMgr);
    if (vertexShaderCode.empty() || fragmentShaderCode.empty()) {
        LOGE("Failed to load shader files.");
        return;
    }
    this->mProgramHandle1 = CreateProgram(vertexShaderCode.c_str(), fragmentShaderCode.c_str());
    if (!this->mProgramHandle1) {
        LOGE("Could not CreateProgram");
        return;
    }
    const GLuint SHADOW_WIDTH = 1024, SHADOW_HEIGHT = 1024;
    GLuint depthMapFBO;
    glGenFramebuffers(1, &depthMapFBO);
    GLuint depthMap;
    glGenTextures(1, &depthMap);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, depthMap);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT16, SHADOW_WIDTH, SHADOW_HEIGHT, 0, GL_DEPTH_COMPONENT,
                 GL_UNSIGNED_SHORT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindFramebuffer(GL_FRAMEBUFFER, depthMapFBO);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthMap, 0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        LOGE("Framebuffer is not complete.");
        return;
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glm::mat4 lightProjection, lightView, lightSpaceMatrix;
    GLfloat near_plane = 1.0f, far_plane = 50.0f;
    lightProjection = glm::ortho(-20.0f, 20.0f, -20.0f, 20.0f, near_plane, far_plane);

    //水壶本体准备
    vertexShaderCode = ReadFileToString(shadow_v, this->resMgr);
    fragmentShaderCode = ReadFileToString(shadow_f, this->resMgr);
    if (vertexShaderCode.empty() || fragmentShaderCode.empty()) {
        LOGE("Failed to load shader files.");
        return;
    }
    this->mProgramHandle2 = CreateProgram(vertexShaderCode.c_str(), fragmentShaderCode.c_str());
    if (!this->mProgramHandle2) {
        LOGE("Could not CreateProgram");
        return;
    }
    LoadObj(teapot, this->resMgr, vertices_3d, indices_3d);

    GLuint VAO, VBO, NBO, EBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &NBO);
    glGenBuffers(1, &EBO);
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices_3d.size() * sizeof(GLfloat), vertices_3d.data(), GL_DYNAMIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(GLfloat), (void *)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(GLfloat), (void *)(5 * sizeof(GLfloat)));
    glEnableVertexAttribArray(1);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices_3d.size() * sizeof(GLuint), indices_3d.data(), GL_DYNAMIC_DRAW);

    glm::mat4 model = glm::rotate(glm::mat4(1.0f), glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    model = glm::rotate(model, glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
    glm::mat4 normalMatrix = glm::transpose(glm::inverse(model));
    glm::vec3 viewPos = glm::vec3(0.0f, 25.0f, -40.0f);
    glm::mat4 view = glm::lookAt(viewPos, glm::vec3(0.0f, 10.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    glm::mat4 projection = glm::perspective(glm::radians(45.0f), this->width / this->height, 0.1f, 100.0f);
    glm::vec3 lightPos = glm::vec3(10.0f, 17.0f, 10.0f);
    glBindVertexArray(0);
    
    //阴影投射平面相关准备
    vertexShaderCode = ReadFileToString(quad_v, this->resMgr);
    fragmentShaderCode = ReadFileToString(quad_f, this->resMgr);
    if (vertexShaderCode.empty() || fragmentShaderCode.empty()) {
        LOGE("Failed to load shader files.");
        return;
    }
    this->mProgramHandle3 = CreateProgram(vertexShaderCode.c_str(), fragmentShaderCode.c_str());
    if (!this->mProgramHandle3) {
        LOGE("Could not CreateProgram");
        return;
    }

    GLfloat planeVertices[] = {
        // positions
        100.0f, 100.0f, -0.0f, -100.0f, 100.0f,  -0.0f, -100.0f, -100.0f, -0.0f,

        100.0f, 100.0f, -0.0f, -100.0f, -100.0f, -0.0f, 100.0f,  -100.0f, -0.0f,
    };
    GLuint planeVAO, planeVBO;
    glGenVertexArrays(1, &planeVAO);
    glGenBuffers(1, &planeVBO);
    glBindVertexArray(planeVAO);
    glBindBuffer(GL_ARRAY_BUFFER, planeVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(planeVertices), planeVertices, GL_DYNAMIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(GLfloat), (void *)0);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);
    
    //绘制
    glEnable(GL_DEPTH_TEST);
    while (this->is_rendering == true) {
        glm::mat4 rotationMatrix = glm::rotate(glm::mat4(1.0f), glm::radians(1.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        lightPos = glm::vec3(rotationMatrix * glm::vec4(lightPos, 1.0f));

        glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
        // 获取阴影
        glViewport(0, 0, SHADOW_WIDTH, SHADOW_HEIGHT);
        glUseProgram(this->mProgramHandle1);
        glBindVertexArray(VAO);
        glBindFramebuffer(GL_FRAMEBUFFER, depthMapFBO);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        lightView = glm::lookAt(lightPos, glm::vec3(0.0f, 5.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        lightSpaceMatrix = lightProjection * lightView;
        glUniformMatrix4fv(glGetUniformLocation(this->mProgramHandle1, "model"), 1, GL_FALSE,
                           &model[0][0]);
        glUniformMatrix4fv(glGetUniformLocation(this->mProgramHandle1, "lightSpaceMatrix"), 1, GL_FALSE,
                           &lightSpaceMatrix[0][0]);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
        glDrawElements(GL_TRIANGLES, indices_3d.size(), GL_UNSIGNED_INT, 0);
        glBindVertexArray(planeVAO);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // 绘制花水壶本体
        glViewport(0, 0, this->width, this->height);
        glUseProgram(this->mProgramHandle2);
        glBindVertexArray(VAO);
        glUniformMatrix4fv(glGetUniformLocation(this->mProgramHandle2, "model"), 1, GL_FALSE, &model[0][0]);
        glUniformMatrix4fv(glGetUniformLocation(this->mProgramHandle2, "view"), 1, GL_FALSE, &view[0][0]);
        glUniformMatrix4fv(glGetUniformLocation(this->mProgramHandle2, "projection"), 1, GL_FALSE, &projection[0][0]);
        glUniformMatrix4fv(glGetUniformLocation(this->mProgramHandle2, "normalMatrix"), 1, GL_FALSE, &normalMatrix[0][0]);
        glUniform3fv(glGetUniformLocation(this->mProgramHandle2, "lightPos"), 1, &lightPos[0]);
        glUniform3fv(glGetUniformLocation(this->mProgramHandle2, "viewPos"), 1, &viewPos[0]);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
        glDrawElements(GL_TRIANGLES, indices_3d.size(), GL_UNSIGNED_INT, 0);

        //绘制阴影投射平面
        glUseProgram(this->mProgramHandle3);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, depthMap);
        glUniformMatrix4fv(glGetUniformLocation(this->mProgramHandle3, "model"), 1, GL_FALSE, &model[0][0]);
        glUniformMatrix4fv(glGetUniformLocation(this->mProgramHandle3, "view"), 1, GL_FALSE, &view[0][0]);
        glUniformMatrix4fv(glGetUniformLocation(this->mProgramHandle3, "projection"), 1, GL_FALSE, &projection[0][0]);
        glUniformMatrix4fv(glGetUniformLocation(this->mProgramHandle3, "lightSpaceMatrix"), 1, GL_FALSE,
                           &lightSpaceMatrix[0][0]);
        glBindVertexArray(planeVAO);
        glBindBuffer(GL_ARRAY_BUFFER, planeVBO);
        glDrawArrays(GL_TRIANGLES, 0, 6);

        if (eglSwapBuffers(this->mEGLDisplay, this->mEGLSurface) == EGL_FALSE) {
            LOGE("eglSwapBuffers failed");
        }
        if(this->time_up == true)   break;
    }
    
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteBuffers(1, &NBO);
    glDeleteBuffers(1, &EBO);
    glDeleteBuffers(1, &planeVAO);
    glDeleteBuffers(1, &planeVBO);
    glDeleteProgram(this->mProgramHandle1);
    glDeleteProgram(this->mProgramHandle2);
    glDeleteProgram(this->mProgramHandle3);
    vertices_3d.clear();
    indices_3d.clear();
}

void Test::Test_alpha(){
    this->time_up = false;

    // 阴影纹理获取准备
    std::string vertexShaderCode = ReadFileToString(alpha_v, this->resMgr);
    std::string fragmentShaderCode = ReadFileToString(alpha_f, this->resMgr);
    if (vertexShaderCode.empty() || fragmentShaderCode.empty()) {
        LOGE("Failed to load shader files.");
        return;
    }
    this->mProgramHandle1 = CreateProgram(vertexShaderCode.c_str(), fragmentShaderCode.c_str());
    if (!this->mProgramHandle1) {
        LOGE("Could not CreateProgram");
        return;
    }
    
    GLuint floorTexture = LoadTexture(texture_metal.c_str(), this->resMgr);
    GLuint transparentTexture = LoadTexture(texture_window.c_str(), this->resMgr);
    
    GLfloat transparentVertices[] = {
        0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f,
        0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f};
    
    // plane VAO
    GLuint planeVAO, planeVBO;
    glGenVertexArrays(1, &planeVAO);
    glGenBuffers(1, &planeVBO);
    glBindVertexArray(planeVAO);
    glBindBuffer(GL_ARRAY_BUFFER, planeVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(transparentVertices), &transparentVertices, GL_DYNAMIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(GLfloat), (void *)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(GLfloat), (void *)(3 * sizeof(GLfloat)));
    
    // transparent VAO
    GLuint transparentVAO, transparentVBO;
    glGenVertexArrays(1, &transparentVAO);
    glGenBuffers(1, &transparentVBO);
    glBindVertexArray(transparentVAO);
    glBindBuffer(GL_ARRAY_BUFFER, transparentVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(transparentVertices), transparentVertices, GL_DYNAMIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(GLfloat), (void *)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(GLfloat), (void *)(3 * sizeof(GLfloat)));
    glBindVertexArray(0);

    std::vector<glm::vec3> windows{
        glm::vec3(-1.5f, 0.0f, 0.0f), 
        glm::vec3(1.5f, 0.0f, 0.5f), 
        glm::vec3(0.0f, 0.0f, 0.7f),
        glm::vec3(-0.3f, 0.0f, -2.3f), 
        glm::vec3(0.5f, 0.0f, -0.6f),
        
    };
    
    glm::vec3 viewPos = glm::vec3(0.0f, 1.0f, 5.0f);

    // 绘制
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    while (this->is_rendering == true) {
        glm::mat4 rotationMatrix = glm::rotate(glm::mat4(1.0f), glm::radians(1.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        viewPos = glm::vec3(rotationMatrix * glm::vec4(viewPos, 1.0f));

        std::map<GLfloat, glm::vec3> sorted;
        for (GLuint i = 0; i < windows.size(); i++) {
            GLfloat distance = glm::length(viewPos - windows[i]);
            sorted[distance] = windows[i];
        }
        glm::mat4 projection = glm::perspective(glm::radians(45.0f), this->width / this->height, 0.1f, 100.0f);
        glm::mat4 view = glm::lookAt(viewPos, glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        glm::mat4 model = glm::mat4(1.0f);

        glClearColor(0.2f, 0.2f, 0.2f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glUseProgram(this->mProgramHandle1);
        glUniformMatrix4fv(glGetUniformLocation(this->mProgramHandle1, "view"), 1, GL_FALSE, &view[0][0]);
        glUniformMatrix4fv(glGetUniformLocation(this->mProgramHandle1, "projection"), 1, GL_FALSE, &projection[0][0]);
        
        // floor
        glBindVertexArray(planeVAO);
        glBindTexture(GL_TEXTURE_2D, floorTexture);
        model = glm::rotate(model, glm::radians(90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
        glm::mat4 scaleMatrix = glm::scale(glm::mat4(1.0f), glm::vec3(10.0f, 10.0f, 10.0f));
        model = model * scaleMatrix;
        glm::mat4 translationMatrix = glm::translate(glm::mat4(1.0f), glm::vec3(-0.5f, -0.5f, 0.01f));
        model = model * translationMatrix;
        glUniformMatrix4fv(glGetUniformLocation(this->mProgramHandle1, "model"), 1, GL_FALSE, &model[0][0]);
        glDrawArrays(GL_TRIANGLES, 0, 6);

        // windows
        glBindVertexArray(transparentVAO);
        glBindTexture(GL_TEXTURE_2D, transparentTexture);
        for (std::map<float, glm::vec3>::reverse_iterator it = sorted.rbegin(); it != sorted.rend(); ++it) {
            model = glm::mat4(1.0f);
            model = glm::translate(model, it->second);
            glUniformMatrix4fv(glGetUniformLocation(this->mProgramHandle1, "model"), 1, GL_FALSE, &model[0][0]);
            glDrawArrays(GL_TRIANGLES, 0, 6);
        }

        if (eglSwapBuffers(this->mEGLDisplay, this->mEGLSurface) == EGL_FALSE) {
            LOGE("eglSwapBuffers failed");
        }
        if (this->time_up == true)  break;
    }
    
    glDeleteBuffers(1, &planeVAO);
    glDeleteBuffers(1, &planeVBO);
    glDeleteBuffers(1, &transparentVAO);
    glDeleteBuffers(1, &transparentVBO);
    glDeleteProgram(this->mProgramHandle1);
}

void Test::Test_texture(){
    this->time_up = false;

    std::string vertexShaderCode = ReadFileToString(texture_v, this->resMgr);
    std::string fragmentShaderCode = ReadFileToString(texture_f, this->resMgr);
    if (vertexShaderCode.empty() || fragmentShaderCode.empty()) {
        LOGE("Failed to load shader files.");
        return;
    }
    this->mProgramHandle1 = CreateProgram(vertexShaderCode.c_str(), fragmentShaderCode.c_str());
    if (!this->mProgramHandle1) {
        LOGE("Could not CreateProgram");
        return;
    }
    glUseProgram(this->mProgramHandle1);

    GLuint color = LoadTexture(texture_color.c_str(), this->resMgr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

    GLuint normal = LoadTexture(texture_normal.c_str(), this->resMgr);

    GLuint metallic = LoadTexture(texture_metallic.c_str(), this->resMgr);

    GLuint roughness = LoadTexture(texture_roughness.c_str(), this->resMgr);
    
    glUniform1i(glGetUniformLocation(this->mProgramHandle1, "albedoMap"), 0);
    glUniform1i(glGetUniformLocation(this->mProgramHandle1, "normalMap"), 1);
    glUniform1i(glGetUniformLocation(this->mProgramHandle1, "metallicMap"), 2);
    glUniform1i(glGetUniformLocation(this->mProgramHandle1, "roughnessMap"), 3);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, color);

    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, normal);
    
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, metallic);
    
    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_2D, roughness);

    glm::mat4 model = glm::mat4(1.0f);
    glm::mat3 normalMatrix = glm::transpose(glm::inverse(glm::mat3(model)));
    glm::vec3 viewPos = glm::vec3(0.0f, 0.0f, 3.0f);
    glm::mat4 view = glm::lookAt(viewPos, glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    glm::mat4 projection = glm::perspective(glm::radians(45.0f), this->width / this->height, 0.1f, 100.0f);
    glm::vec3 lightPos = glm::vec3(0.0f, 0.0f, 10.0f);

    GLuint sphereVAO, vbo, ebo;
    int indexCount;
    GLuint nrRows = 7;
    GLuint nrColumns = 7;
    GLfloat spacing = 2.5;
    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ebo);
    glGenVertexArrays(1, &sphereVAO);

    std::vector<glm::vec3> positions;
    std::vector<glm::vec2> uv;
    std::vector<glm::vec3> normals;
    std::vector<GLuint> indices;

    const int X_SEGMENTS = 64;
    const int Y_SEGMENTS = 64;
    const float PI = 3.14159265359f;
    for (GLuint x = 0; x <= X_SEGMENTS; ++x) {
        for (GLuint y = 0; y <= Y_SEGMENTS; ++y) {
            float xSegment = (float)x / (float)X_SEGMENTS;
            float ySegment = (float)y / (float)Y_SEGMENTS;
            GLfloat xPos = std::cos(xSegment * 2.0f * PI) * std::sin(ySegment * PI);
            GLfloat yPos = std::cos(ySegment * PI);
            GLfloat zPos = std::sin(xSegment * 2.0f * PI) * std::sin(ySegment * PI);
            
            positions.push_back(glm::vec3(xPos, yPos, zPos));
            uv.push_back(glm::vec2(xSegment, 1-ySegment));
            normals.push_back(glm::vec3(xPos, yPos, zPos));
        }
    }

    bool oddRow = false;
    for (int y = 0; y < Y_SEGMENTS; ++y) {
        if (!oddRow) // even rows: y == 0, y == 2; and so on
        {
            for (int x = 0; x <= X_SEGMENTS; ++x) {
                indices.push_back(y * (X_SEGMENTS + 1) + x);
                indices.push_back((y + 1) * (X_SEGMENTS + 1) + x);
            }
        } else {
            for (int x = X_SEGMENTS; x >= 0; --x) {
                indices.push_back((y + 1) * (X_SEGMENTS + 1) + x);
                indices.push_back(y * (X_SEGMENTS + 1) + x);
            }
        }
        oddRow = !oddRow;
    }
    indexCount = static_cast<int>(indices.size());
    std::vector<GLfloat> data;
    for (int i = 0; i < positions.size(); ++i) {
        data.push_back(positions[i].x);
        data.push_back(positions[i].y);
        data.push_back(positions[i].z);
        if (normals.size() > 0) {
            data.push_back(normals[i].x);
            data.push_back(normals[i].y);
            data.push_back(normals[i].z);
        }
        if (uv.size() > 0) {
            data.push_back(uv[i].x); 
            data.push_back(uv[i].y);
        }
    }
    glBindVertexArray(sphereVAO);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, data.size() * sizeof(GLfloat), &data[0], GL_DYNAMIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(GLuint), &indices[0], GL_DYNAMIC_DRAW);
    GLuint stride = 8 * sizeof(GLfloat);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (void *)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, (void *)(3 * sizeof(GLfloat)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, (void *)(6 * sizeof(GLfloat)));

    // 绘制
    glEnable(GL_DEPTH_TEST);
    int i = 0;
    while (this->is_rendering == true) {
        ++i;
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glUseProgram(this->mProgramHandle1);

        glm::mat4 rotationMatrix = glm::rotate(glm::mat4(1.0f), glm::radians(1.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        lightPos = glm::vec3(rotationMatrix * glm::vec4(lightPos, 1.0f));
        glUniform3fv(glGetUniformLocation(this->mProgramHandle1, "lightPos"), 1, &lightPos[0]);
        glUniform3fv(glGetUniformLocation(this->mProgramHandle1, "viewPos"), 1, &viewPos[0]);

        model = glm::mat4(1.0f);
        normalMatrix = glm::transpose(glm::inverse(model));
        glUniformMatrix4fv(glGetUniformLocation(this->mProgramHandle1, "model"), 1, GL_FALSE, &model[0][0]);
        glUniformMatrix4fv(glGetUniformLocation(this->mProgramHandle1, "view"), 1, GL_FALSE, &view[0][0]);
        glUniformMatrix4fv(glGetUniformLocation(this->mProgramHandle1, "projection"), 1, GL_FALSE, &projection[0][0]);
        glUniformMatrix3fv(glGetUniformLocation(this->mProgramHandle1, "normalMatrix"), 1, GL_FALSE,
                           &normalMatrix[0][0]);
        glBindVertexArray(sphereVAO);
        glDrawElements(GL_TRIANGLE_STRIP, indexCount, GL_UNSIGNED_INT, 0);

        if (eglSwapBuffers(this->mEGLDisplay, this->mEGLSurface) == EGL_FALSE) {
            LOGE("eglSwapBuffers failed");
        }
        if (this->time_up == true)  break;
    }
    LOGI("%{public}d", i);

    glDeleteVertexArrays(1, &sphereVAO);
    glDeleteProgram(this->mProgramHandle1);
    vertices_3d.clear();
    indices_3d.clear();
}