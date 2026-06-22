#ifndef APP_NAPI_H_
#define APP_NAPI_H_

#include <js_native_api.h>
#include <js_native_api_types.h>
#include <cstdint>

#include <string>
#include <unordered_map>

#include <ace/xcomponent/native_interface_xcomponent.h>
#include <napi/native_api.h>
#include <rawfile/raw_file.h>
#include <rawfile/raw_file_manager.h>

#define CIRCUMFERENCE_DEGREE   360

class AppNapi {
public:
    explicit AppNapi(std::string& id);
    static AppNapi* GetInstance(std::string& id);
    static OH_NativeXComponent_Callback* GetNXComponentCallback();
    void SetNativeXComponent(OH_NativeXComponent* component);
    
    // Exposed to JS developers by NAPI
    static napi_value Start_2D(napi_env env, napi_callback_info info);
    static napi_value Start_3D(napi_env env, napi_callback_info info);
    static napi_value Stop(napi_env env, napi_callback_info info);
    static napi_value Quit(napi_env env, napi_callback_info info);
    static napi_value TimeUp(napi_env env, napi_callback_info info);
    static napi_value RegisterMgr(napi_env env, napi_callback_info info);
    static napi_value GetSum(napi_env env, napi_callback_info info);
    static napi_value GetFps(napi_env env, napi_callback_info info);

    // Callback, called by ACE XComponent
    void OnSurfaceCreated(OH_NativeXComponent *component, void *window, std::string id);
    void OnSurfaceChanged(OH_NativeXComponent* component, void* window, std::string id);
    void OnSurfaceDestroyed(std::string id);
    
    static std::unordered_map<std::string, AppNapi*> instance_;
    static OH_NativeXComponent_Callback callback_;
    static uint32_t isCreated_;
    static uint32_t xcHeight_;
    static uint32_t xcWidth_;
    OH_NativeXComponent_ExpectedRateRange *range;

    OH_NativeXComponent* component_;
    std::string id;
    uint64_t width_;
    uint64_t height_;
};

#endif // APP_NAPI_H_
