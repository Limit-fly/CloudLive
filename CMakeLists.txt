cmake_minimum_required(VERSION 3.21)
project(CloudLive LANGUAGES CXX)
find_package(Qt5 5.15 REQUIRED COMPONENTS Widgets Network Concurrent)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(SDK "${CMAKE_SOURCE_DIR}/build/compat/sdk/build/native")

add_executable(CloudLive WIN32
    resources/CloudLive.rc resources/assets.qrc
    src/account/Account.cpp src/account/Identity.cpp src/account/LoginPopup.cpp src/account/LoginQr.cpp
    src/app/main.cpp src/app/RuntimeDialog.cpp src/app/WindowScreen.cpp src/app/Tray.cpp src/app/Preferences.cpp src/ui/Language.cpp src/ui/Theme.cpp
    src/browser/Browser.cpp src/browser/Scripts.cpp src/browser/SessionStore.cpp
    src/catalog/Catalog.cpp src/catalog/Categories.cpp src/catalog/Following.cpp src/catalog/Tile.cpp
    src/chat/EmojiCache.cpp src/chat/EmojiPicker.cpp src/chat/RoomChat.cpp
    src/core/Http.cpp src/core/OperationLog.cpp
    src/gifts/Checkout.cpp src/gifts/GiftPopup.cpp src/gifts/Gifts.cpp
    src/history/HistoryPage.cpp src/history/WatchHistory.cpp
    src/platforms/Platform.cpp
    src/platforms/bilibili/catalog/Directory.cpp
    src/platforms/douyin/catalog/Directory.cpp
    src/platforms/douyu/catalog/Directory.cpp
    src/playback/Fullscreen.cpp src/playback/FullscreenControls.cpp src/playback/PlaybackBar.cpp src/playback/Room.cpp src/playback/Stage.cpp
    src/update/Release.cpp src/update/Update.cpp
    tests/native/AccountCheck.cpp tests/native/ChatCheck.cpp tests/native/LoginCheck.cpp tests/native/PlaybackCheck.cpp tests/native/SessionCheck.cpp tests/native/Smoke.cpp
    tests/native/WindowScreenCheck.cpp tests/native/TrayCheck.cpp
)
# Localized MSVC /showIncludes can be misread by Ninja. Keep project headers
# explicit so a layout change never leaves callers allocating an older type.
file(GLOB_RECURSE cloud_headers CONFIGURE_DEPENDS "src/*.h" "tests/native/*.h")
get_target_property(cloud_sources CloudLive SOURCES)
foreach(source IN LISTS cloud_sources)
    if(source MATCHES "[.]cpp$")
        set_property(SOURCE "${source}" APPEND PROPERTY OBJECT_DEPENDS "${cloud_headers}")
    endif()
endforeach()
target_compile_features(CloudLive PRIVATE cxx_std_17)
target_compile_options(CloudLive PRIVATE /utf-8)
target_compile_definitions(CloudLive PRIVATE WINVER=0x0601 _WIN32_WINNT=0x0601 NOMINMAX)
target_include_directories(CloudLive PRIVATE src tests/native resources "${SDK}/include")
target_link_libraries(CloudLive PRIVATE Qt5::Widgets Qt5::Network Qt5::Concurrent
    "${SDK}/x64/WebView2Loader.dll.lib" ole32 wininet Advapi32)
target_link_options(CloudLive PRIVATE /SUBSYSTEM:WINDOWS,6.01)
