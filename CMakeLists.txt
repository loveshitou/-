cmake_minimum_required(VERSION 3.16)
project(C6Billing LANGUAGES C CXX)

set(CMAKE_C_STANDARD 99)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

if(NOT CMAKE_PREFIX_PATH)
    set(CMAKE_PREFIX_PATH "${CMAKE_CURRENT_SOURCE_DIR}/Qt/6.8.3/mingw_64")
endif()
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/build/bin")

find_package(Qt6 REQUIRED COMPONENTS Widgets Charts PrintSupport Svg)

# 业务核心（C 实现零改动，头文件已加 extern "C" 保护）
add_library(c6core STATIC
    src/model.c src/auth.c src/profile.c src/record.c
    src/billing.c src/report.c src/store.c src/ui_util.c)
target_include_directories(c6core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
if(MINGW)
    target_link_libraries(c6core PUBLIC mingw32)
endif()

# 控制台版（原样保留）
add_executable(C6Billing_CLI src/main.c src/menu.c)
target_link_libraries(C6Billing_CLI PRIVATE c6core)

# GUI 版（Qt 6 Widgets + Charts）
file(GLOB C6_UI_SRCS ui/*.cpp ui/*.h)
file(GLOB C6_UI_UIS  ui/*.ui)
file(GLOB C6_UI_QRC  ui/*.qrc)
add_executable(C6Billing_GUI WIN32 ${C6_UI_SRCS} ${C6_UI_UIS} ${C6_UI_QRC})
target_include_directories(C6Billing_GUI PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/ui" "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(C6Billing_GUI PRIVATE c6core Qt6::Widgets Qt6::Charts Qt6::PrintSupport Qt6::Svg)

# 将 Qt 运行库目录写入 VS Code 调试环境
add_custom_command(TARGET C6Billing_GUI POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "$<TARGET_FILE:Qt6::Core>" "$<TARGET_FILE_DIR:C6Billing_GUI>"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "$<TARGET_FILE:Qt6::Gui>" "$<TARGET_FILE_DIR:C6Billing_GUI>"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "$<TARGET_FILE:Qt6::Widgets>" "$<TARGET_FILE_DIR:C6Billing_GUI>"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "$<TARGET_FILE:Qt6::Charts>" "$<TARGET_FILE_DIR:C6Billing_GUI>"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "$<TARGET_FILE:Qt6::Svg>" "$<TARGET_FILE_DIR:C6Billing_GUI>"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/ui/dark.qss"
        "${CMAKE_CURRENT_SOURCE_DIR}/build/bin/dark.qss"
    COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_CURRENT_SOURCE_DIR}/build/bin/imageformats"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${Qt6Core_LIBRARY_DIR}/../plugins/imageformats/qsvg.dll"
        "${CMAKE_CURRENT_SOURCE_DIR}/build/bin/imageformats/qsvg.dll"
    ERROR_QUIET)
