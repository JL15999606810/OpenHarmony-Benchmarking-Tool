//
// Created on 2025/1/17.
//
// Node APIs are not fully supported. To solve the compilation error of the interface cannot be found,
// please include "napi/native_api.h".

#ifndef RENDERTESTING_TEST_H
#define RENDERTESTING_TEST_H

#include <GLES3/gl3.h>
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <thread>
#include <vector>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <rawfile/raw_file.h>
#include <rawfile/raw_file_manager.h>

class Test {
public:
    explicit Test() {
        this->is_rendering = false;
        this->time_up = false;
    }
    int Init(void *window, int width, int height);
    int Quit();
    void SetMgr(NativeResourceManager *mgr);
    void Start_2D();
    void Start_3D();
    void EndLoop();
    void TimeUp();
    static Test *GetInstance();
    
    float height;
    float width;
    
    bool is_rendering;
    bool time_up;
    static Test *instance_;
    std::thread renderThread;
    NativeResourceManager *resMgr;

    void Render_2D();
    void Render_3D();
    void Test_shadow();
    void Test_alpha();
    void Test_texture();

    EGLNativeWindowType mEglWindow;
    EGLDisplay mEGLDisplay = EGL_NO_DISPLAY;
    EGLConfig mEGLConfig = nullptr;
    EGLContext mEGLContext = EGL_NO_CONTEXT;
    EGLContext mSharedEGLContext = EGL_NO_CONTEXT;
    EGLSurface mEGLSurface = nullptr;
    GLuint mProgramHandle1;
    GLuint mProgramHandle2;
    GLuint mProgramHandle3;
};
#endif //RENDERTESTING_TEST_H
