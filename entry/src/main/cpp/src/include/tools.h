//
// Created on 2025/3/5.
//
// Node APIs are not fully supported. To solve the compilation error of the interface cannot be found,
// please include "napi/native_api.h".

#ifndef RENDERTESTING_TOOLS_H
#define RENDERTESTING_TOOLS_H

#include <GLES3/gl3.h>
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <string>
#include <vector>
#include <sstream>
#include <map>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <rawfile/raw_file.h>
#include <rawfile/raw_file_manager.h>

#include "util/log.h"
#include "stb_image.h"

std::string ReadFileToString(const std::string &filePath, NativeResourceManager *resMgr) {
    
    RawFile *rawFile = OH_ResourceManager_OpenRawFile(resMgr, filePath.c_str());
    if(resMgr == nullptr)   LOGE("resMgr empty");
    if (rawFile == nullptr) {
        LOGE("Failed to open raw file: %{public}s", filePath.c_str());
        return "";
    }
    

    long fileSize = OH_ResourceManager_GetRawFileSize(rawFile);
    if (fileSize <= 0) {
        LOGE("Failed to get file size for: %s", filePath.c_str());
        OH_ResourceManager_CloseRawFile(rawFile);
        return "";
    }

    std::unique_ptr<uint8_t[]> data = std::make_unique<uint8_t[]>(fileSize);
    int bytesRead = OH_ResourceManager_ReadRawFile(rawFile, data.get(), fileSize);
    if (bytesRead < 0) {
        LOGE("Failed to read raw file: %s", filePath.c_str());
        OH_ResourceManager_CloseRawFile(rawFile);
        return "";
    }

    OH_ResourceManager_CloseRawFile(rawFile);

    std::string result(reinterpret_cast<char *>(data.get()), bytesRead);
    return result;
}

GLuint LoadShader(GLenum type, const char *shaderSrc) {
    GLuint shader;
    GLint compiled;

    shader = glCreateShader(type);
    if (shader == 0) {
        LOGE("LoadShader shader error");
        return 0;
    }

    glShaderSource(shader, 1, &shaderSrc, nullptr);
    glCompileShader(shader);

    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);

    if (!compiled) {
        GLint infoLen = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &infoLen);
        
        LOGE("compiling error");
        
        if (infoLen > 1) {
            std::string infoLog(infoLen, '\0');
            glGetShaderInfoLog(shader, infoLen, nullptr, (GLchar *)&infoLog);
            LOGE("Error compiling shader:%{public}s\n", infoLog.c_str());
        }
        if(type == GL_VERTEX_SHADER)    LOGI("vshader error");
        else LOGI("fshader error");

        glDeleteShader(shader);
        return 0;
    }

    return shader;
}

GLuint CreateProgram(const char *vertexShader, const char *fragShader) {
    GLuint vertex;
    GLuint fragment;
    GLuint program;
    GLint linked;

    vertex = LoadShader(GL_VERTEX_SHADER, vertexShader);
    if (vertex == 0) {
        LOGE("LoadShader: vertexShader error");
        return 0;
    }

    fragment = LoadShader(GL_FRAGMENT_SHADER, fragShader);
    if (fragment == 0) {
        LOGE("LoadShader: fragShader error");
        glDeleteShader(vertex);
        return 0;
    }
    

    program = glCreateProgram();
    if (program == 0) {
        LOGE("CreateProgram program error");
        glDeleteShader(vertex);
        glDeleteShader(fragment);
        return 0;
    }

    glAttachShader(program, vertex);
    glAttachShader(program, fragment);
    
    glLinkProgram(program);
    glGetProgramiv(program, GL_LINK_STATUS, &linked);

    if (!linked) {
        LOGE("CreateProgram linked error");
        GLint infoLen = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &infoLen);
        if (infoLen > 1) {
            std::string infoLog(infoLen, '\0');
            glGetProgramInfoLog(program, infoLen, nullptr, (GLchar *)&infoLog);
            LOGE("Error linking program:%{public}s\n", infoLog.c_str());
        }
        else LOGE("no info");
        glDeleteShader(vertex);
        glDeleteShader(fragment);
        glDeleteProgram(program);
        return 0;
    }
    glDeleteShader(vertex);
    glDeleteShader(fragment);

    return program;
}

GLuint LoadTexture(const std::string &filePath, NativeResourceManager *resMgr) {
    // 打开 rawfile 文件
    RawFile *rawFile = OH_ResourceManager_OpenRawFile(resMgr, filePath.c_str());
    if (rawFile == nullptr) {
        LOGE("Failed to open raw file: %{public}s", filePath.c_str());
        return 0;
    }

    // 获取文件大小
    long fileSize = OH_ResourceManager_GetRawFileSize(rawFile);
    if (fileSize <= 0) {
        LOGE("Failed to get file size for: %{public}s", filePath.c_str());
        OH_ResourceManager_CloseRawFile(rawFile);
        return 0;
    }

    // 分配内存并读取文件内容
    std::unique_ptr<uint8_t[]> fileData = std::make_unique<uint8_t[]>(fileSize);
    int bytesRead = OH_ResourceManager_ReadRawFile(rawFile, fileData.get(), fileSize);
    if (bytesRead < 0) {
        LOGE("Failed to read raw file: %s", filePath.c_str());
        OH_ResourceManager_CloseRawFile(rawFile);
        return 0;
    }

    // 关闭文件
    OH_ResourceManager_CloseRawFile(rawFile);

    // 使用 stb_image 解码图片
    int width, height, channels;
    unsigned char *imageData = stbi_load_from_memory(fileData.get(), fileSize, &width, &height, &channels, 0);
    if (!imageData) {
        LOGE("Failed to decode image data");
        return 0;
    }

    // 创建纹理
    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    
    if (width <= 0 || height <= 0) {
        LOGE("Invalid texture dimensions: %d x %d", width, height);
        stbi_image_free(imageData);
        return 0;
    }
    
    //根据图片实际通道数加载纹理
    switch(channels){
        case 1:
            glTexImage2D(GL_TEXTURE_2D, 0, GL_LUMINANCE, width, height, 0, GL_LUMINANCE, GL_UNSIGNED_BYTE, imageData);
            break;
        case 3:
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, imageData);
            break;
        case 4:
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, imageData);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            break;
    }
    
    // 释放图片数据
    stbi_image_free(imageData);

    LOGI("Sucess to create texture");
    return texture;
}

GLuint ParseObj(const std::string &fileContent, std::vector<GLfloat> &data, std::vector<GLuint> &indices) {
    
    std::istringstream fileStream(fileContent);
    std::string line;
    std::vector<glm::vec3> vertexData;
    std::vector<glm::vec2> texCoordData;
    std::vector<glm::vec3> normalData;
    while (std::getline(fileStream, line)) {
            std::istringstream lineStream(line);
            std::string prefix;
            lineStream >> prefix;

            if (prefix == "v") {
                glm::vec3 v;
                lineStream >> v.x >> v.y >> v.z;
                vertexData.push_back(v);
            } 
            else if (prefix == "vt") {
                glm::vec2 vt;
                lineStream >> vt.x >> vt.y;
                texCoordData.push_back(vt);
            }
            else if (prefix == "vn") {
                glm::vec3 vn;
                lineStream >> vn.x >> vn.y >> vn.z;
                normalData.push_back(vn);
            }
            else if (prefix == "f") {
                std::string vertexIndex;
                std::vector<std::string> faceIndices;
                while (lineStream >> vertexIndex) {
                    faceIndices.push_back(vertexIndex);
                }
                int i = 0;
                int v[3];
                int t[3];
                int n[3];
                for (const auto &faceIndex : faceIndices) {
                    std::istringstream indexStream(faceIndex);
                    std::string vertexIndex, texCoordIndex, normalIndex;

                    std::getline(indexStream, vertexIndex, '/');
                    GLuint vIdx = std::stoi(vertexIndex) - 1;
                    v[i] = vIdx;

                    std::getline(indexStream, texCoordIndex, '/');
                    if (!texCoordIndex.empty()) {
                        GLuint vtIdx = std::stoi(texCoordIndex) - 1;
                        t[i] = vtIdx;
                    }
                    else{
                        t[i] = 0;
                    }
                    std::getline(indexStream, normalIndex);
                    if(!normalIndex.empty()){
                        GLuint vnIdx = std::stoi(normalIndex) - 1;
                        n[i] = vnIdx;
                    }
                    else{
                        n[i] = 0;
                    }
                    i += 1;
                    indices.push_back(indices.size());
            }

            //获取并推入实际数据
            {
                    glm::vec3 point1 = glm::vec3(vertexData[v[0]].x, vertexData[v[0]].y, vertexData[v[0]].z);
                    glm::vec3 point2 = glm::vec3(vertexData[v[1]].x, vertexData[v[1]].y, vertexData[v[1]].z);
                    glm::vec3 point3 = glm::vec3(vertexData[v[2]].x, vertexData[v[2]].y, vertexData[v[2]].z);
                    glm::vec2 tex1 = glm::vec3(0.0f);
                    glm::vec2 tex2 = glm::vec3(0.0f);
                    glm::vec2 tex3 = glm::vec3(0.0f);
                    if(!texCoordData.empty()){
                        tex1 = glm::vec2(texCoordData[t[0]].x, texCoordData[t[0]].y);
                        tex2 = glm::vec2(texCoordData[t[1]].x, texCoordData[t[1]].y);
                        tex3 = glm::vec2(texCoordData[t[2]].x, texCoordData[t[2]].y);
                    }
                    glm::vec3 norm1 = glm::vec3(0.0f);
                    glm::vec3 norm2 = glm::vec3(0.0f);
                    glm::vec3 norm3 = glm::vec3(0.0f);
                    if (!normalData.empty()) {
                        norm1 = glm::vec3(normalData[n[0]].x, normalData[n[0]].y, normalData[n[0]].z);
                        norm2 = glm::vec3(normalData[n[1]].x, normalData[n[1]].y, normalData[n[1]].z);
                        norm3 = glm::vec3(normalData[n[2]].x, normalData[n[2]].y, normalData[n[2]].z);
                    }
//                     glm::vec3 edge1 = glm::vec3(point3 - point1);
//                     glm::vec3 edge2 = glm::vec3(point2 - point1);
//                     glm::vec2 deltaUV1 = glm::vec2(tex2 - tex1);
//                     glm::vec2 deltaUV2 = glm::vec2(tex3 - tex1);
//
//                     GLfloat f = 1.0f;
//                     if ((deltaUV1.x * deltaUV2.y - deltaUV2.x * deltaUV1.y) != 0)
//                         f = 1.0f / (deltaUV1.x * deltaUV2.y - deltaUV2.x * deltaUV1.y);
//
//                     glm::vec3 tangent;
//                     tangent.x = f * (deltaUV2.y * edge1.x - deltaUV1.y * edge2.x);
//                     tangent.y = f * (deltaUV2.y * edge1.y - deltaUV1.y * edge2.y);
//                     tangent.z = f * (deltaUV2.y * edge1.z - deltaUV1.y * edge2.z);
//                     tangent = glm::normalize(tangent);

                    data.push_back(point1.x);
                    data.push_back(point1.y);
                    data.push_back(point1.z);
                    data.push_back(tex1.x);
                    data.push_back(tex1.y);
                    data.push_back(norm1.x);
                    data.push_back(norm1.y);
                    data.push_back(norm1.z);
//                     data.push_back(tangent.x);
//                     data.push_back(tangent.y);
//                     data.push_back(tangent.z);

                    data.push_back(point2.x);
                    data.push_back(point2.y);
                    data.push_back(point2.z);
                    data.push_back(tex2.x);
                    data.push_back(tex2.y);
                    data.push_back(norm2.x);
                    data.push_back(norm2.y);
                    data.push_back(norm2.z);
//                     data.push_back(tangent.x);
//                     data.push_back(tangent.y);
//                     data.push_back(tangent.z);

                    data.push_back(point3.x);
                    data.push_back(point3.y);
                    data.push_back(point3.z);
                    data.push_back(tex3.x);
                    data.push_back(tex3.y);
                    data.push_back(norm3.x);
                    data.push_back(norm3.y);
                    data.push_back(norm3.z);
//                     data.push_back(tangent.x);
//                     data.push_back(tangent.y);
//                     data.push_back(tangent.z);
            }
        }
    }

    return 1; // 返回成功状态
}

GLuint LoadObj(const std::string &filePath, NativeResourceManager *resMgr, std::vector<GLfloat> &v_data, std::vector<GLuint> &indices) {
    // 打开 rawfile 文件
    RawFile *rawFile = OH_ResourceManager_OpenRawFile(resMgr, filePath.c_str());
    if (rawFile == nullptr) {
            LOGE("Failed to open raw file: %s", filePath.c_str());
            return 0;
    }
    // 获取文件大小
    long fileSize = OH_ResourceManager_GetRawFileSize(rawFile);
    if (fileSize <= 0) {
            LOGE("Failed to get file size for: %s", filePath.c_str());
            OH_ResourceManager_CloseRawFile(rawFile);
            return 0;
    }

    // 分配内存并读取文件内容
    std::unique_ptr<char[]> fileData = std::make_unique<char[]>(fileSize);
    int bytesRead = OH_ResourceManager_ReadRawFile(rawFile, fileData.get(), fileSize);
    if (bytesRead < 0) {
            LOGE("Failed to read raw file: %s", filePath.c_str());
            OH_ResourceManager_CloseRawFile(rawFile);
            return 0;
    }
    char *data = fileData.get();
    ParseObj(data, v_data, indices);
    // 关闭文件
    OH_ResourceManager_CloseRawFile(rawFile);
    return 1;
}

#endif //RENDERTESTING_TOOLS_H
