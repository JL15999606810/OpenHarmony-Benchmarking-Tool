/*
 * Copyright (c) 2023 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "app_napi.h"
#include "test.h"
#include "util/log.h"
#include "util/native_common.h"
#include "util/napi_manager.h"

std::unordered_map<std::string, AppNapi*> AppNapi::instance_;
OH_NativeXComponent_Callback AppNapi::callback_;
OH_NativeXComponent *component_3d;
OH_NativeXComponent *component_2d;

uint32_t AppNapi::isCreated_ = 0;
uint32_t AppNapi::xcHeight_ = 0;
uint32_t AppNapi::xcWidth_ = 0;

int sum = 0;
int last_sum = 0;

static void TestCallback(OH_NativeXComponent *component, uint64_t timestamp, uint64_t targetTimestamp)
{
    sum += 1;
}

napi_value AppNapi::Start_2D(napi_env env, napi_callback_info info) 
{
    LOGI("App_Napi Test_2D Start.");

    OH_NativeXComponent_RegisterOnFrameCallback(component_2d, TestCallback);
    Test::GetInstance()->Start_2D();
    return nullptr; 
}

napi_value AppNapi::Start_3D(napi_env env, napi_callback_info info)
{
    LOGI("App_Napi Test_3D Start.");
    sum = 0;
    OH_NativeXComponent_RegisterOnFrameCallback(component_3d, TestCallback);
    OH_NativeXComponent_ExpectedRateRange range = {0, 10000, 10000};
    if(OH_NativeXComponent_SetExpectedFrameRateRange(component_3d, &range) == OH_NATIVEXCOMPONENT_RESULT_SUCCESS)
        LOGI("asdasdasd");
    Test::GetInstance()->Start_3D();
    return nullptr;
}

napi_value AppNapi::Stop(napi_env env, napi_callback_info info)
{
    OH_NativeXComponent_UnregisterOnFrameCallback(component_3d);
    Test::GetInstance()->EndLoop();
    return nullptr;
}

napi_value AppNapi::RegisterMgr(napi_env env, napi_callback_info info)
{
    size_t argc = 1;
    napi_value argv[1] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    
    NativeResourceManager *mNativeResMgr = OH_ResourceManager_InitNativeResourceManager(env, argv[0]);
    if (mNativeResMgr == nullptr){
        LOGE("resMgr empty appnapi");
        return nullptr;
    }
    
    Test::GetInstance()->SetMgr(mNativeResMgr);
    return nullptr;
}

napi_value AppNapi::GetSum(napi_env env, napi_callback_info info)
{
    napi_value result;
    napi_create_int32(env, sum, &result);
    
    return result;
}

napi_value AppNapi::TimeUp(napi_env env, napi_callback_info info) {
    Test::GetInstance()->TimeUp();

    return nullptr;
}

napi_value AppNapi::GetFps(napi_env env, napi_callback_info info)
{
    int fps = sum - last_sum;
    last_sum = sum;
    napi_value result;
    napi_create_int32(env, fps, &result);
    if (fps < 0) {
        LOGE("fps wrong");
        return 0;
    }

    return result;
}

static void OnSurfaceCreatedCB(OH_NativeXComponent *component, void *window)
{
    LOGE("OnSurfaceCreatedCB");
    int32_t ret;
    char idStr[OH_XCOMPONENT_ID_LEN_MAX + 1] = {};
    uint64_t idSize = OH_XCOMPONENT_ID_LEN_MAX + 1;
    ret = OH_NativeXComponent_GetXComponentId(component, idStr, &idSize);
    if (ret != OH_NATIVEXCOMPONENT_RESULT_SUCCESS) {
        return;
    }

    std::string id(idStr);
    auto instance = AppNapi::GetInstance(id);
    instance->OnSurfaceCreated(component, window, id);
}

static void OnSurfaceChangedCB(OH_NativeXComponent* component, void* window)
{
    int32_t ret;
    char idStr[OH_XCOMPONENT_ID_LEN_MAX + 1] = {};
    uint64_t idSize = OH_XCOMPONENT_ID_LEN_MAX + 1;
    ret = OH_NativeXComponent_GetXComponentId(component, idStr, &idSize);
    if (ret != OH_NATIVEXCOMPONENT_RESULT_SUCCESS) {
        return;
    }

    std::string id(idStr);
    auto instance = AppNapi::GetInstance(id);
    instance->OnSurfaceChanged(component, window, id);
}

static void OnSurfaceDestroyedCB(OH_NativeXComponent* component, void* window)
{
    int32_t ret;
    char idStr[OH_XCOMPONENT_ID_LEN_MAX + 1] = {};
    uint64_t idSize = OH_XCOMPONENT_ID_LEN_MAX + 1;
    ret = OH_NativeXComponent_GetXComponentId(component, idStr, &idSize);
    if (ret != OH_NATIVEXCOMPONENT_RESULT_SUCCESS) {
        return;
    }

    std::string id(idStr);
    auto instance = AppNapi::GetInstance(id);
    instance->OnSurfaceDestroyed(id);
}

AppNapi::AppNapi(std::string& id)
{
    this->id = id;
    component_ = nullptr;
    auto appCallback = AppNapi::GetNXComponentCallback();
    appCallback->OnSurfaceCreated = OnSurfaceCreatedCB;
    appCallback->OnSurfaceChanged = OnSurfaceChangedCB;
    appCallback->OnSurfaceDestroyed = OnSurfaceDestroyedCB;
}

AppNapi* AppNapi::GetInstance(std::string& id)
{
    if (instance_.find(id) == instance_.end()) {
        AppNapi*  instance = new AppNapi(id);
        instance_[id] = instance;
        return instance;
    } else {
        return instance_[id];
    }
}

OH_NativeXComponent_Callback* AppNapi::GetNXComponentCallback()
{
    return &AppNapi::callback_;
}

void AppNapi::SetNativeXComponent(OH_NativeXComponent* component)
{
    component_ = component;
    OH_NativeXComponent_RegisterCallback(component_, &AppNapi::callback_);
}

void AppNapi::OnSurfaceCreated(OH_NativeXComponent* component, void* window, std::string id)
{
    LOGE("AppNapi::OnSurfaceCreated");

    int32_t ret = OH_NativeXComponent_GetXComponentSize(component, window, &width_, &height_);
    
    if (ret == OH_NATIVEXCOMPONENT_RESULT_SUCCESS) {
        isCreated_++;
        xcHeight_ = height_;
        xcWidth_ = width_;

        Test::GetInstance()->Init(window, width_, height_);
        if(id == "test_3d"){
            component_3d = component;
        }
        else{
            component_2d = component;
        }
    } else { 
        LOGE("AppNapi::OnSurfaceCreated failed");
    }
}

void AppNapi::OnSurfaceChanged(OH_NativeXComponent* component, void* window, std::string id)
{
    LOGE("AppNapi::OnSurfaceChanged");
    int32_t ret = OH_NativeXComponent_GetXComponentSize(component, window, &width_, &height_);
    if (ret == OH_NATIVEXCOMPONENT_RESULT_SUCCESS) {
        xcHeight_ = height_;
        xcWidth_ = width_;
        LOGE("after width = %{public}d, height = %{public}d", xcWidth_, xcHeight_);
    }
}

void AppNapi::OnSurfaceDestroyed(std::string id)
{
    LOGE("AppNapi::OnSurfaceDestroyed");
    isCreated_--;
    LOGE("AppNapi::OnSurfaceDestroyed iscreated %{public}d", isCreated_);
    
    Test::GetInstance()->Quit();
    LOGE("AppNapi::OnSurfaceDestroyed success ");
}

napi_value AppNapi::Quit(napi_env env, napi_callback_info info)
{
    LOGE("AppNapi -> Quit");
    napi_value exportInstance;
    napi_value thisArg;
    napi_status status;
    OH_NativeXComponent *nativeXComponent = nullptr;

    int32_t ret;
    char idStr[OH_XCOMPONENT_ID_LEN_MAX + 1] = {};
    uint64_t idSize = OH_XCOMPONENT_ID_LEN_MAX + 1;

    NAPI_CALL(env, napi_get_cb_info(env, info, NULL, NULL, &thisArg, NULL));

    status = napi_get_named_property(env, thisArg, OH_NATIVE_XCOMPONENT_OBJ, &exportInstance);
    if (status != napi_ok) {
        return nullptr;
    }

    status = napi_unwrap(env, exportInstance, reinterpret_cast<void**>(&nativeXComponent));
    if (status != napi_ok) {
        return nullptr;
    }

    ret = OH_NativeXComponent_GetXComponentId(nativeXComponent, idStr, &idSize);
    if (ret != OH_NATIVEXCOMPONENT_RESULT_SUCCESS) {
        return nullptr;
    }

    return 0;
}
