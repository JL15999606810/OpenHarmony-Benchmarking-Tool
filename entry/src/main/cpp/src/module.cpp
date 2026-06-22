#include "util/log.h"
#include "util/napi_manager.h"
#include "app_napi.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * function for module exports
 */
EXTERN_C_START
static napi_value Init(napi_env env, napi_value exports) {
    LOGE("Init module");
    napi_property_descriptor desc[] = {
        DECLARE_NAPI_FUNCTION("getContext", NapiManager::GetContext),
        DECLARE_NAPI_FUNCTION("start_2d", AppNapi::Start_2D),
        DECLARE_NAPI_FUNCTION("start_3d", AppNapi::Start_3D),
        DECLARE_NAPI_FUNCTION("stop", AppNapi::Stop),
        DECLARE_NAPI_FUNCTION("Quit", AppNapi::Quit),
        DECLARE_NAPI_FUNCTION("time_up", AppNapi::TimeUp),
        DECLARE_NAPI_FUNCTION("registerMgr", AppNapi::RegisterMgr),
        DECLARE_NAPI_FUNCTION("getSum", AppNapi::GetSum),
        DECLARE_NAPI_FUNCTION("getFps", AppNapi::GetFps),
    };

    NAPI_CALL(env, napi_define_properties(env, exports, sizeof(desc) / sizeof(desc[0]), desc));

    bool ret = NapiManager::GetInstance()->Export(env, exports);
    if (!ret) {
        LOGE("Init module failed");
    }

    return exports;
}
EXTERN_C_END

/*
 * Napi Module define
 */
static napi_module appNapiModule = {
    .nm_version = 1,
    .nm_flags = 0,
    .nm_filename = nullptr,
    .nm_register_func = Init,
    .nm_modname = "render_testing",
    .nm_priv = ((void *)0),
    .reserved = {0},
};

/*
 * Module register function
 */
extern "C" __attribute__((constructor)) void RegisterModule(void) { napi_module_register(&appNapiModule); }

#ifdef __cplusplus
}
#endif