cmake_minimum_required(VERSION 3.16)

project(work2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 自动处理 Qt 的 MOC、UIC、RCC
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC OFF)
set(CMAKE_AUTORCC ON)

# 查找需要的 Qt6 模块
find_package(Qt6 REQUIRED COMPONENTS Widgets Network Sql)

# 添加可执行文件
add_executable(work2
    main.cpp
    widget.cpp
    widget.h
    chatserver.cpp
    chatserver.h
    config.ini
)

# 链接 Qt6 库
target_link_libraries(work2 PRIVATE
    Qt6::Widgets
    Qt6::Network
    Qt6::Sql
)
