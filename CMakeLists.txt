cmake_minimum_required(VERSION 3.10)
project(OpenGLVideoStream)

# 设置C++标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 添加可执行文件
add_executable(${PROJECT_NAME} main.cpp third_party/glad/src/glad.c)

# 包含路径
target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_SOURCE_DIR}/third_party/glad/include
    ${CMAKE_SOURCE_DIR}/third_party/glfw/include
    ${CMAKE_SOURCE_DIR}/third_party/nvenc/include
)
# Windows特定设置
if(WIN32)
    # 链接系统库
    target_link_libraries(${PROJECT_NAME} PRIVATE
        opengl32
        Ws2_32
    )

    # 从源码编译GLFW
    set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
    add_subdirectory(third_party/glfw)
    target_link_libraries(${PROJECT_NAME} PRIVATE glfw)

    # 额外编译选项
    target_compile_definitions(${PROJECT_NAME} PRIVATE
        WIN32_LEAN_AND_MEAN
        _WINSOCK_DEPRECATED_NO_WARNINGS
    )
endif()

# macOS/Linux设置（保留扩展性）
if(APPLE)
    find_package(OpenGL REQUIRED)
    target_link_libraries(${PROJECT_NAME} PRIVATE OpenGL::GL)
    # ...
elseif(UNIX AND NOT APPLE)
    find_package(OpenGL REQUIRED)
    target_link_libraries(${PROJECT_NAME} PRIVATE OpenGL::GL)
    # ...
endif()

# NVIDIA Video Codec SDK 集成
if(WIN32)
    # 添加NVENC头文件路径
    include_directories(
        ${PROJECT_SOURCE_DIR}/third_party/nvenc/include
    )

    # 链接NVENC库
    if(EXISTS ${PROJECT_SOURCE_DIR}/third_party/nvenc/lib/x64/nvEncodeAPI.lib)
        target_link_libraries(${PROJECT_NAME} PRIVATE
            ${PROJECT_SOURCE_DIR}/third_party/nvenc/lib/x64/nvEncodeAPI.lib
        )
    else()
        message(WARNING "NVIDIA Video Codec SDK未找到，将使用模拟UDP推流")
    endif()
endif()