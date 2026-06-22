# the minimum version of CMake.
cmake_minimum_required(VERSION 3.4.1)
project(RenderTesting)

set(NATIVERENDER_ROOT_PATH ${CMAKE_CURRENT_SOURCE_DIR})

include_directories(${NATIVERENDER_ROOT_PATH}
                    ${NATIVERENDER_ROOT_PATH}/include
                    ${NATIVE_ROOT_PATH}/include/util)

add_library(render_testing SHARED
            module.cpp
            stbi_image.cpp
            app_napi.cpp
            test.cpp
            napi_manager.cpp
            napi_util.cpp)

target_link_libraries(render_testing PUBLIC EGL)
target_link_libraries(render_testing PUBLIC GLESv3)
target_link_libraries(render_testing PUBLIC hilog_ndk.z)
target_link_libraries(render_testing PUBLIC ace_ndk.z)
target_link_libraries(render_testing PUBLIC ace_napi.z)
target_link_libraries(render_testing PUBLIC libc++.a)
target_link_libraries(render_testing PUBLIC z)
target_link_libraries(render_testing PUBLIC uv)
target_link_libraries(render_testing PUBLIC libace_napi.z.so)
target_link_libraries(render_testing PUBLIC librawfile.z.so)