cmake_minimum_required(VERSION 3.21)
project(CloudLive LANGUAGES CXX)
find_package(Qt5 5.15 REQUIRED COMPONENTS Widgets Network Concurrent)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(SDK "${CMAKE_SOURCE_DIR}/build/compat/sdk/build/native")

add_executable(CloudLive WIN32
    CloudLive.rc main.cpp Fullscreen.cpp FullscreenControls.cpp Stage.cpp RoomChat.cpp EmojiPicker.cpp EmojiCache.cpp ChatCheck.cpp Account.cpp Identity.cpp PlaybackBar.cpp Gifts.cpp GiftPopup.cpp Checkout.cpp Room.cpp Platform.cpp PlaybackCheck.cpp Smoke.cpp Catalog.cpp Following.cpp
    Tile.cpp Categories.cpp SessionStore.cpp SessionCheck.cpp AccountCheck.cpp
    Browser.cpp LoginQr.cpp LoginPopup.cpp LoginCheck.cpp Http.cpp WatchHistory.cpp HistoryPage.cpp OperationLog.cpp Update.cpp Release.cpp assets.qrc
)
# Localized MSVC /showIncludes can be misread by Ninja. Keep project headers
# explicit so a layout change never leaves callers allocating an older type.
file(GLOB cloud_headers CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.h")
get_target_property(cloud_sources CloudLive SOURCES)
foreach(source IN LISTS cloud_sources)
    if(source MATCHES "[.]cpp$")
        set_property(SOURCE "${source}" APPEND PROPERTY OBJECT_DEPENDS "${cloud_headers}")
    endif()
endforeach()
target_compile_features(CloudLive PRIVATE cxx_std_17)
target_compile_options(CloudLive PRIVATE /utf-8)
target_compile_definitions(CloudLive PRIVATE WINVER=0x0601 _WIN32_WINNT=0x0601 NOMINMAX)
target_include_directories(CloudLive PRIVATE "${SDK}/include")
target_link_libraries(CloudLive PRIVATE Qt5::Widgets Qt5::Network Qt5::Concurrent
    "${SDK}/x64/WebView2Loader.dll.lib" ole32 wininet Advapi32)
target_link_options(CloudLive PRIVATE /SUBSYSTEM:WINDOWS,6.01)



