# 未完成任务清单

## 【高优先级】NVENC硬件编码集成
- [ ] 通过`wglDXOpenDeviceNV`注册OpenGL纹理到CUDA
- [ ] 集成NVIDIA Video Codec SDK实现H.265编码
- [ ] 使用`cuvidMapVideoFrame`获取编码bitstream替代当前模拟数据
- [ ] 验证GPU内存零拷贝路径（避免`glReadPixels`）

## 【中优先级】流媒体功能增强
- [ ] 将UDP推流升级为RTSP服务器实现
- [ ] 添加H.265 SPS/PPS参数集封装
- [ ] 实现动态码率控制（基于帧率反馈）

## 【低优先级】基础功能优化
- [ ] 添加窗口大小动态调整的FBO重置逻辑
- [ ] 实现FPS计数器显示
- [ ] 增加错误处理机制（NVENC初始化失败等）

## 【验证项】
- [ ] 在NVIDIA 5070 Ti上验证GPU编码路径
- [ ] 使用Wireshark验证H.265流格式
- [ ] 测试连续运行24小时稳定性