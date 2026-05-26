#pragma once

#include <winsock2.h>
#include <Windows.h>
#include <nvEncodeAPI.h>
#include <string>

class VideoStreamer {
public:
    VideoStreamer();
    ~VideoStreamer();

    // 初始化编码器
    bool initialize(
        unsigned int width,
        unsigned int height,
        int bitrateMbps = 5,
        const std::string& destIp = "127.0.0.1",
        int destPort = 5000
    );

    // 注册OpenGL纹理
    bool registerTexture(GLuint textureId);

    // 编码并发送当前帧
    bool encodeAndSendFrame();

    // 检查是否准备好编码
    bool isReady() const { return m_initialized; }

private:
    // NVENC相关资源
    HGPUNV m_nvDevice = nullptr;
    HANDLE m_resourceHandle = nullptr;
    NV_ENC_OPEN_ENCODE_SESSION_EX_PARAMS m_sessionParams = {};
    NV_ENC_INITIALIZE_PARAMS m_initParams = {};
    void* m_encoder = nullptr;

    // UDP相关
    SOCKET m_udpSocket = INVALID_SOCKET;
    sockaddr_in m_serverAddr = {};

    bool m_initialized = false;
    GLuint m_textureId = 0;

    // 内部辅助方法
    bool initNvenc();
    bool initUdp();
    void cleanup();
};