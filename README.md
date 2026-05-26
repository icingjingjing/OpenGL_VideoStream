1、基于c++和OpenGL语言
2、third_party中有glfw和glad第三方库
3、实现一个示例OpenGL，绘制个一直动的场景就行
4、实现绘制功能时先绘制到framebufferobject，再通过着色器绘制到viewport对应区域，再swap到屏幕
5、实现在个视频推流功能，显卡是NVIDIA 5070 Ti，尽量避免CPU、GPU的来回拷贝，尽量用上GPU的硬件视频编码功能
6、UDP形式推流到对应的端口上就行，H265编码的。