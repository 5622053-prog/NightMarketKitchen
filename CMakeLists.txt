#/****************************************************************************
# Copyright (c) 2013-2014 cocos2d-x.org
# Copyright (c) 2015-2017 Chukong Technologies Inc.
#
# http://www.cocos2d-x.org
#
# Permission is hereby granted, free of charge, to any person obtaining a copy
# of this software and associated documentation files (the "Software"), to deal
# in the Software without restriction, including without limitation the rights
# to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
# copies of the Software, and to permit persons to whom the Software is
# furnished to do so, subject to the following conditions:

# The above copyright notice and this permission notice shall be included in
# all copies or substantial portions of the Software.

# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
# THE SOFTWARE.
# ****************************************************************************/

cmake_minimum_required(VERSION 3.6)

set(APP_NAME NightMarketKitchen)

project(${APP_NAME})

# Share the real compiler flags and include paths with code editors.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(XCODE)
    if(NOT DEFINED CMAKE_XCODE_ATTRIBUTE_IPHONEOS_DEPLOYMENT_TARGET)
        SET (CMAKE_XCODE_ATTRIBUTE_IPHONEOS_DEPLOYMENT_TARGET 8.0)
    endif()
endif()

if(NOT DEFINED BUILD_ENGINE_DONE) # to test HelloCpp into root project
    set(COCOS2DX_ROOT_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../cocos2d-x-4.0" CACHE PATH "External Cocos2d-x SDK")
    set(CMAKE_MODULE_PATH ${COCOS2DX_ROOT_PATH}/cmake/Modules/)

    include(CocosBuildSet)
    add_subdirectory(${COCOS2DX_ROOT_PATH}/cocos ${ENGINE_BINARY_PATH}/cocos/core)
endif()

# record sources, headers, resources...
set(GAME_SOURCE)
set(GAME_HEADER)

set(GAME_RES_FOLDER
    "${CMAKE_CURRENT_SOURCE_DIR}/Resources"
    )
if(APPLE OR WINDOWS)
    cocos_mark_multi_resources(common_res_files RES_TO "Resources" FOLDERS ${GAME_RES_FOLDER})
endif()

# add cross-platforms source files and header files 
list(APPEND GAME_SOURCE
     third_party/cocos-template/Classes/AppDelegate.cpp
     third_party/cocos-template/Classes/HelloWorldScene.cpp
     Classes/World/GameScene.cpp
     Classes/World/GameHud.cpp
     Classes/World/RoundState.cpp
     Classes/Plates/RecipeBook.cpp
     Classes/Plates/RecipeSelfCheck.cpp
     Classes/World/KitchenLayout.cpp
     Classes/Gameplay/FoodRules.cpp
     Classes/Gameplay/FoodSelfCheck.cpp
     Classes/Gameplay/EggCrate.cpp
     Classes/Gameplay/EmptyTable.cpp
     Classes/Gameplay/PickupSelfCheck.cpp
     Classes/Gameplay/FryingPan.cpp
     Classes/Gameplay/TrashBin.cpp
     Classes/Gameplay/FriedEggDish.cpp
     Classes/Gameplay/PlatingStation.cpp
     Classes/Gameplay/FriedEggSelfCheck.cpp
     Classes/Gameplay/RiceBin.cpp
     Classes/Gameplay/BeefBox.cpp
     Classes/Gameplay/CuttingBoard.cpp
     Classes/Gameplay/DishRules.cpp
     Classes/Gameplay/Stage4SelfCheck.cpp
     Classes/Gameplay/PepperBox.cpp
     Classes/Gameplay/MushroomBox.cpp
     Classes/Gameplay/GrillStation.cpp
     Classes/Gameplay/Stage5SelfCheck.cpp
     Classes/Plates/PlateSystem.cpp
     Classes/Plates/PlateSelfCheck.cpp
     Classes/Plates/OrderBook.cpp
     Classes/Plates/ScoreRules.cpp
     Classes/Plates/OrderSelfCheck.cpp
     )
list(APPEND GAME_HEADER
     third_party/cocos-template/Classes/AppDelegate.h
     third_party/cocos-template/Classes/HelloWorldScene.h
     Classes/World/GameScene.h
     Classes/World/KitchenText.h
     Classes/World/RoundState.h
     Classes/Plates/RecipeBook.h
     Classes/Plates/RecipeSelfCheck.h
     Classes/World/KitchenLayout.h
     Classes/Gameplay/FoodTypes.h
     Classes/Gameplay/FoodRules.h
     Classes/Gameplay/FoodSlot.h
     Classes/Gameplay/FoodSelfCheck.h
     Classes/Gameplay/EggCrate.h
     Classes/Gameplay/EmptyTable.h
     Classes/Gameplay/PickupSelfCheck.h
     Classes/Gameplay/FryingPan.h
     Classes/Gameplay/WokStation.h
     Classes/Gameplay/TrashBin.h
     Classes/Gameplay/FriedEggDish.h
     Classes/Gameplay/PlatingStation.h
     Classes/Gameplay/FriedEggSelfCheck.h
     Classes/Gameplay/RiceBin.h
     Classes/Gameplay/BeefBox.h
     Classes/Gameplay/CuttingBoard.h
     Classes/Gameplay/DishRules.h
     Classes/Gameplay/Stage4SelfCheck.h
     Classes/Gameplay/PepperBox.h
     Classes/Gameplay/MushroomBox.h
     Classes/Gameplay/GrillStation.h
     Classes/Gameplay/Stage5SelfCheck.h
     Classes/Plates/PlateSystem.h
     Classes/Plates/PlateSelfCheck.h
     Classes/Plates/OrderBook.h
     Classes/Plates/ScoreRules.h
     Classes/Plates/OrderSelfCheck.h
     )
# === [本步新增：阶段4 Windows 增量构建] begin ===
# 部分 MSVC / Ninja 缓存不能识别本机中文头文件提示。
# 显式依赖本组头文件，防止模板入口用旧的 GameScene 大小创建新场景。
# 只影响游戏源文件，不会触发引擎重编译。
if(MSVC AND CMAKE_GENERATOR MATCHES "Ninja")
    foreach(header IN LISTS GAME_HEADER)
        set_property(SOURCE ${GAME_SOURCE} APPEND PROPERTY OBJECT_DEPENDS
                     "${CMAKE_CURRENT_SOURCE_DIR}/${header}")
    endforeach()
endif()
# === [本步新增：阶段4 Windows 增量构建] end ===
if(ANDROID)
    # change APP_NAME to the share library name for Android, it's value depend on AndroidManifest.xml
    set(APP_NAME MyGame)
    list(APPEND GAME_SOURCE
         proj.android/app/jni/hellocpp/main.cpp
         )
elseif(LINUX)
    list(APPEND GAME_SOURCE
         proj.linux/main.cpp
         )
elseif(WINDOWS)
    list(APPEND GAME_HEADER
         third_party/cocos-template/proj.win32/main.h
         third_party/cocos-template/proj.win32/resource.h
         )
    list(APPEND GAME_SOURCE
         third_party/cocos-template/proj.win32/main.cpp
         third_party/cocos-template/proj.win32/game.rc
         ${common_res_files}
         )
elseif(APPLE)
    if(IOS)
        list(APPEND GAME_HEADER
             proj.ios_mac/ios/AppController.h
             proj.ios_mac/ios/RootViewController.h
             )
        set(APP_UI_RES
            proj.ios_mac/ios/LaunchScreen.storyboard
            proj.ios_mac/ios/LaunchScreenBackground.png
            proj.ios_mac/ios/Images.xcassets
            )
        list(APPEND GAME_SOURCE
             proj.ios_mac/ios/main.m
             proj.ios_mac/ios/AppController.mm
             proj.ios_mac/ios/RootViewController.mm
             proj.ios_mac/ios/Prefix.pch
             ${APP_UI_RES}
             )
    elseif(MACOSX)
        set(APP_UI_RES
            proj.ios_mac/mac/Icon.icns
            proj.ios_mac/mac/Info.plist
            )
        list(APPEND GAME_SOURCE
             proj.ios_mac/mac/main.cpp
             proj.ios_mac/mac/Prefix.pch
             ${APP_UI_RES}
             )
    endif()
    list(APPEND GAME_SOURCE ${common_res_files})
endif()

# mark app complie info and libs info
set(all_code_files
    ${GAME_HEADER}
    ${GAME_SOURCE}
    )
if(NOT ANDROID)
    add_executable(${APP_NAME} ${all_code_files})
else()
    add_library(${APP_NAME} SHARED ${all_code_files})
    add_subdirectory(${COCOS2DX_ROOT_PATH}/cocos/platform/android ${ENGINE_BINARY_PATH}/cocos/platform)
    target_link_libraries(${APP_NAME} -Wl,--whole-archive cpp_android_spec -Wl,--no-whole-archive)
endif()

target_link_libraries(${APP_NAME} cocos2d)
target_include_directories(${APP_NAME}
        PRIVATE Classes
        PRIVATE third_party/cocos-template/Classes
        PRIVATE ${COCOS2DX_ROOT_PATH}/cocos/audio/include/
)

if(MSVC)
    target_compile_options(${APP_NAME} PRIVATE /utf-8)
endif()

# mark app resources
setup_cocos_app_config(${APP_NAME})
if(APPLE)
    set_target_properties(${APP_NAME} PROPERTIES RESOURCE "${APP_UI_RES}")

    if(MACOSX)
        set_xcode_property(${APP_NAME} INFOPLIST_FILE "${CMAKE_CURRENT_SOURCE_DIR}/proj.ios_mac/mac/Info.plist")
    elseif(IOS)
        set_xcode_property(${APP_NAME} INFOPLIST_FILE "${CMAKE_CURRENT_SOURCE_DIR}/proj.ios_mac/ios/Info.plist")
        set_xcode_property(${APP_NAME} ASSETCATALOG_COMPILER_APPICON_NAME "AppIcon")
    endif()

    # For code-signing, set the DEVELOPMENT_TEAM:
    #set_xcode_property(${APP_NAME} DEVELOPMENT_TEAM "GRLXXXX2K9")
elseif(WINDOWS)
    cocos_copy_target_dll(${APP_NAME})
endif()

if(LINUX OR WINDOWS)
    cocos_get_resource_path(APP_RES_DIR ${APP_NAME})
    cocos_copy_target_res(${APP_NAME} LINK_TO ${APP_RES_DIR} FOLDERS ${GAME_RES_FOLDER})
endif()
