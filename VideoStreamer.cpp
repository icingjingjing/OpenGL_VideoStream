#include "VideoStreamer.h"
#include <glad/glad.h>
#include <iostream>

// NVENC函数指针
typedef NVENCSTATUS (NVENCAPI* PFN_NVENC_OPEN_ENCODE_SESSION_EX)(NV_ENC_OPEN_ENCODE_SESSION_EX_PARAMS*);
PFN_NVENC_OPEN_ENCODE_SESSION_EX nvEncOpenSessionEx = nullptr;

VideoStreamer::VideoStreamer() {
    // 加载NVENC库
    HMODULE nvEncModule = LoadLibraryA("nvEncodeAPI.dll");
    if (nvEncModule) {
        nvEncOpenSessionEx = (PFN_NVENC_OPEN_ENCODE_SESSION_EX)
            GetProcAddress(nvEncModule, "NvEncOpenEncodeSessionEx");
    }
}

VideoStreamer::~VideoStreamer() {
    cleanup();
}

bool VideoStreamer::initialize(unsigned int width, unsigned int height,
                              int bitrateMbps, const std::string& destIp, int destPort) {
    cleanup();

    m_initParams.encodeWidth = width;
    m_initParams.encodeHeight = height;
    m_initParams.rcParams.averageBitRate = bitrateMbps * 1000000;

    if (!initNvenc() || !initUdp()) {
        cleanup();
        return false;
    }

    m_initialized = true;
    return true;
}

bool VideoStreamer::registerTexture(GLuint textureId) {
    if (!m_initialized) return false;

    m_textureId = textureId;

    // 注册OpenGL纹理到CUDA
    if (wglDXRegisterObjectNV(m_nvDevice, textureId, 0,
        GL_TEXTURE_2D, WGL_ACCESS_READ_ONLY_NV, &m_resourceHandle) != ERROR_SUCCESS) {
        std::cerr << "[VideoStreamer] Failed to register texture with CUDA" << std::endl;
        return false;
    }
    return true;
}

bool VideoStreamer::encodeAndSendFrame() {
    if (!m_initialized || !m_textureId || m_resourceHandle == nullptr) {
        return false;
    }

    // 锁定资源进行编码
    if (wglDXLockObjectsNV(m_nvDevice, 1, &m_resourceHandle) != ERROR_SUCCESS) {
        return false;
    }

    try {
        // 传递纹理到NVENC
        NV_ENC_MAP_INPUT_RESOURCE mapInput = {};
        mapInput.resourceType = NV_ENC_INPUT_RESOURCE_TYPE_OPENGL_TEX;
        mapInput.hInputSurface = (void*)(uintptr_t)m_textureId;

        NVENCSTATUS nvStatus = ((NV_ENC_API_FUNCTION_TABLE*)m_encoder)->nvEncMapInputResource(
            m_encoder, &mapInput);
        if (nvStatus != NV_ENC_SUCCESS) {
            throw std::runtime_error("nvEncMapInputResource failed");
        }

        // 执行编码
        NV_ENC_PIC_PARAMS picParams = {};
        nvStatus = ((NV_ENC_API_FUNCTION_TABLE*)m_encoder)->nvEncEncodePicture(
            m_encoder, &picParams);
        if (nvStatus != NV_ENC_SUCCESS) {
            throw std::runtime_error("nvEncEncodePicture failed");
        }

        // 获取编码数据
        NV_ENC_LOCK_BITSTREAM lockBitstream = {};
        lockBitstream.doNotWait = false;
        lockBitstream.outputBitstream = mapInput.mappedResource.mappedBitstream;

        nvStatus = ((NV_ENC_API_FUNCTION_TABLE*)m_encoder)->nvEncLockBitstream(
            m_encoder, &lockBitstream);
        if (nvStatus != NV_ENC_SUCCESS) {
            throw std::runtime_error("nvEncLockBitstream failed");
        }

        // 发送H.265流
        int sent = sendto(m_udpSocket, (char*)lockBitstream.bitstreamBufferPtr,
            lockBitstream.bitstreamSizeInBytes, 0,
            (sockaddr*)&m_serverAddr, sizeof(m_serverAddr));

        ((NV_ENC_API_FUNCTION_TABLE*)m_encoder)->nvEncUnlockBitstream(
            m_encoder, lockBitstream.outputBitstream);

        wglDXUnlockObjectsNV(m_nvDevice, 1, &m_resourceHandle);

        return (sent == lockBitstream.bitstreamSizeInBytes);
    } catch (const std::exception& e) {
        std::cerr << "[VideoStreamer] Encoding error: " << e.what() << std::endl;
        wglDXUnlockObjectsNV(m_nvDevice, 1, &m_resourceHandle);
        return false;
    }
}

bool VideoStreamer::initNvenc() {
    // 初始化CUDA-OpenGL互操作
    m_nvDevice = wglDXOpenDeviceNV(wglGetCurrentDC());
    if (!m_nvDevice) {
        std::cerr << "[VideoStreamer] Failed to open CUDA device" << std::endl;
        return false;
    }

    // 创建编码会话
    m_sessionParams.apiVersion = NVENCAPI_VERSION;
    m_sessionParams.device = wglGetCurrentContext();
    m_sessionParams.deviceType = NV_ENC_DEVICE_TYPE_OPENGL;

    if (!nvEncOpenSessionEx ||
        nvEncOpenSessionEx(&m_sessionParams) != NV_ENC_SUCCESS) {
        std::cerr << "[VideoStreamer] Failed to open encode session" << std::endl;
        return false;
    }

    m_encoder = m_sessionParams.encoder;

    // 配置编码参数
    m_initParams.encodeGUID = NV_ENC_CODEC_HEVC_GUID;
    m_initParams.presetGUID = NV_ENC_PRESET_P4_GUID;
    m_initParams.darWidth = m_initParams.encodeWidth;
    m_initParams.darHeight = m_initParams.encodeHeight;
    m_initParams.frameRateNum = 30;
    m_initParams.frameRateDen = 1;
    m_initParams.enablePTD = 1;
    m_initParams.reportSliceOffsets = 0;
    m_initParams.enableIntraRefresh = 0;
    m_initParams.maxWidth = m_initParams.encodeWidth;
    m_initParams.maxHeight = m_initParams.encodeHeight;
    m_initParams.gopLength = 30;
    m_initParams.rcParams.rateControlMode = NV_ENC_PARAMS_RC_CBR;
    m_initParams.rcParams.enableLookahead = 0;

    NVENCSTATUS nvStatus = ((NV_ENC_API_FUNCTION_TABLE*)m_encoder)->nvEncInitializeEncoder(
        m_encoder, &m_initParams);
    if (nvStatus != NV_ENC_SUCCESS) {
        std::cerr << "[VideoStreamer] Failed to initialize encoder" << std::endl;
        return false;
    }

    return true;
}

bool VideoStreamer::initUdp() {
    m_udpSocket = socket(AF_INET, SOCK_DGRAM, 0);
    if (m_udpSocket == INVALID_SOCKET) {
        std::cerr << "[VideoStreamer] UDP socket creation failed" << std::endl;
        return false;
    }

    m_serverAddr.sin_family = AF_INET;
    m_serverAddr.sin_port = htons(destPort);
    m_serverAddr.sin_addr.s_addr = inet_addr(destIp.c_str());

    return true;
}

void VideoStreamer::cleanup() {
    if (m_resourceHandle && m_nvDevice) {
        wglDXUnregisterObjectNV(m_nvDevice, m_resourceHandle);
    }
    m_resourceHandle = nullptr;

    if (m_nvDevice) {
        wglDXCloseDeviceNV(m_nvDevice);
        m_nvDevice = nullptr;
    }

    if (m_encoder) {
        ((NV_ENC_API_FUNCTION_TABLE*)m_encoder)->nvEncDestroyEncoder(m_encoder);
        m_encoder = nullptr;
    }

    if (m_udpSocket != INVALID_SOCKET) {
        closesocket(m_udpSocket);
        m_udpSocket = INVALID_SOCKET;
    }

    m_initialized = false;
}