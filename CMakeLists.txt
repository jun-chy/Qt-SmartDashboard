cmake_minimum_required(VERSION 3.14)

project(Qt-SmartDashboard VERSION 1.0.0 LANGUAGES CXX)

# C++ 标准
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Qt5 查找模块
find_package(Qt5 REQUIRED COMPONENTS
    Core
    Widgets
    SerialPort
)

# 自动处理 MOC、UIC、RCC
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# 源文件定义
set(SOURCES
    src/main.cpp
    src/mainwindow.cpp
    src/serial_port_manager.cpp
    src/data_parser.cpp
    src/gauge_widget.cpp
    src/wave_chart_widget.cpp
    src/status_panel.cpp
    src/data_logger.cpp
)

set(HEADERS
    include/mainwindow.h
    include/serial_port_manager.h
    include/data_parser.h
    include/gauge_widget.h
    include/wave_chart_widget.h
    include/status_panel.h
    include/data_logger.h
)

set(RESOURCES
    resources/icons.qrc
)

# 创建可执行文件
add_executable(${PROJECT_NAME}
    ${SOURCES}
    ${HEADERS}
    ${RESOURCES}
)

# 头文件搜索路径
target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_SOURCE_DIR}/include
)

# 链接 Qt5 库
target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt5::Core
    Qt5::Widgets
    Qt5::SerialPort
)

# Windows 特定设置：隐藏控制台窗口
if(WIN32)
    set_target_properties(${PROJECT_NAME} PROPERTIES
        WIN32_EXECUTABLE ON
    )
endif()

# 安装规则
install(TARGETS ${PROJECT_NAME} RUNTIME DESTINATION bin)

# 复制 QSS 样式表到构建目录（开发调试用）
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_SOURCE_DIR}/resources/style.qss
        $<TARGET_FILE_DIR:${PROJECT_NAME}>/style.qss
    COMMENT "复制 QSS 样式表到构建目录"
)
