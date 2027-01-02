cmake_minimum_required(VERSION 3.24)
project(ZLPlayNativePrototype VERSION 0.2.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
option(ZLPLAY_RELEASE "Build the distributed ZLPlay application (public version number and product name)" OFF)
if(ZLPLAY_RELEASE)
  set(ZLPLAY_GUI_VERSION 0.2.20)
  set(ZLPLAY_PRODUCT_NAME "ZLPlay")
else()
  set(ZLPLAY_GUI_VERSION 0.2.0)
  set(ZLPLAY_PRODUCT_NAME "ZLPlay Nativo Teste")
endif()
include(FetchContent)
set(JUCE_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(JUCE_BUILD_EXTRAS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(JUCE
  URL https://codeload.github.com/juce-framework/JUCE/tar.gz/ae9ad0d7bc5f7a96d11c69b23c1560132aadb99a
  URL_HASH SHA256=2bb7095497a7bb7269dbdf841a7c6aa0939eaeb2a2bc9724ac4758d3ae3565a7
  DOWNLOAD_EXTRACT_TIMESTAMP FALSE)
FetchContent_MakeAvailable(JUCE)
juce_add_console_app(zlplay-native-worker PRODUCT_NAME "zlplay-audio" COMPANY_NAME "1Byte Labs" BUNDLE_ID "com.1bytelabs.zlplay.nativeworker")
set_target_properties(zlplay-native-worker PROPERTIES OUTPUT_NAME "zlplay-audio")
target_sources(zlplay-native-worker PRIVATE ../native/engine.cpp ../native/vendor/libebur128/ebur128.c)
target_include_directories(zlplay-native-worker PRIVATE ../native/vendor/libebur128 ../native/vendor/signalsmith-stretch-main ../native/vendor/linear-main/include)
target_compile_definitions(zlplay-native-worker PRIVATE JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1 JUCE_STANDALONE_APPLICATION=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_USE_WINDOWS_MEDIA_FORMAT=0 JUCE_USE_MP3AUDIOFORMAT=1)
target_link_libraries(zlplay-native-worker PRIVATE juce::juce_audio_devices juce::juce_audio_formats juce::juce_recommended_config_flags)
if(MSVC)
  target_compile_options(zlplay-native-worker PRIVATE /utf-8)
endif()
if(WIN32)
  target_compile_definitions(zlplay-native-worker PRIVATE JUCE_ASIO=1 _USE_MATH_DEFINES)
  target_link_libraries(zlplay-native-worker PRIVATE psapi winmm mf mfplat mfreadwrite mfuuid ole32)
endif()
if(APPLE)
  enable_language(OBJCXX)
  target_sources(zlplay-native-worker PRIVATE ../native/platform-macos.mm)
  target_link_libraries(zlplay-native-worker PRIVATE "-framework AppKit")
endif()
juce_add_gui_app(zlplay-native-prototype
  VERSION ${ZLPLAY_GUI_VERSION} COMPANY_NAME "1Byte Labs"
  BUNDLE_ID "com.1bytelabs.zlplay.nativeprototype"
  PRODUCT_NAME "${ZLPLAY_PRODUCT_NAME}"
  ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/icon.png")
juce_add_binary_data(zlplay-native-brand SOURCES brand/zlplay-logo.png ../app/brand/1byte-labs.svg)
target_sources(zlplay-native-prototype PRIVATE Main.cpp ../native/vendor/libebur128/ebur128.c)
add_dependencies(zlplay-native-prototype zlplay-native-worker)
target_include_directories(zlplay-native-prototype PRIVATE
  ../native/vendor/libebur128 ../native/vendor/signalsmith-stretch-main ../native/vendor/linear-main/include)
target_compile_definitions(zlplay-native-prototype PRIVATE
  ZLPLAY_RELEASE=$<BOOL:${ZLPLAY_RELEASE}>
  JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1 JUCE_STANDALONE_APPLICATION=1
  JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_USE_WINDOWS_MEDIA_FORMAT=0 JUCE_USE_MP3AUDIOFORMAT=1)
target_link_libraries(zlplay-native-prototype PRIVATE
  zlplay-native-brand juce::juce_gui_basics juce::juce_audio_devices juce::juce_audio_formats juce::juce_cryptography
  juce::juce_recommended_config_flags)
if(MSVC)
  target_compile_options(zlplay-native-prototype PRIVATE /utf-8)
endif()
if(WIN32)
  target_compile_definitions(zlplay-native-prototype PRIVATE JUCE_ASIO=1 _USE_MATH_DEFINES)
  target_link_libraries(zlplay-native-prototype PRIVATE psapi winmm mf mfplat mfreadwrite mfuuid ole32 winhttp crypt32 bcrypt advapi32)
endif()
add_custom_command(TARGET zlplay-native-prototype POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/../app/shaker" "$<TARGET_FILE_DIR:zlplay-native-prototype>/shaker")
add_custom_command(TARGET zlplay-native-prototype POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:zlplay-native-prototype>/runtime"
  COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:zlplay-native-worker>" "$<TARGET_FILE_DIR:zlplay-native-prototype>/runtime/$<TARGET_FILE_NAME:zlplay-native-worker>"
  COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/../app/Meuclick.wav" "$<TARGET_FILE_DIR:zlplay-native-prototype>/runtime/Meuclick.wav"
  COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/../app/Meuclick.wav" "$<TARGET_FILE_DIR:zlplay-native-prototype>/Meuclick.wav"
  COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/../app/guide-banks" "$<TARGET_FILE_DIR:zlplay-native-prototype>/guide-banks"
  COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:zlplay-native-prototype>/runtime"
  COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/remote-helper.cjs" "$<TARGET_FILE_DIR:zlplay-native-prototype>/runtime/remote-helper.cjs"
  COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/../desktop/remote-host.cjs" "$<TARGET_FILE_DIR:zlplay-native-prototype>/runtime/remote-host.cjs"
  COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/../desktop/remote-tls.cjs" "$<TARGET_FILE_DIR:zlplay-native-prototype>/runtime/remote-tls.cjs")

add_custom_command(TARGET zlplay-native-prototype POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:zlplay-native-prototype>/runtime/app"
  COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/speech-helper.cjs" "$<TARGET_FILE_DIR:zlplay-native-prototype>/runtime/speech-helper.cjs")
foreach(source speech.cjs native-audio.cjs guide-segments.cjs guide-cue-consensus.cjs runtime-paths.cjs pad-folder.cjs)
  add_custom_command(TARGET zlplay-native-prototype POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/../desktop/${source}" "$<TARGET_FILE_DIR:zlplay-native-prototype>/runtime/${source}")
endforeach()
foreach(source queue-model.mjs beat-grid.mjs performance-model.mjs)
  add_custom_command(TARGET zlplay-native-prototype POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/../app/${source}" "$<TARGET_FILE_DIR:zlplay-native-prototype>/runtime/app/${source}")
endforeach()

if(APPLE)
  target_sources(zlplay-native-prototype PRIVATE ../native/platform-macos.mm)
  target_link_libraries(zlplay-native-prototype PRIVATE "-framework AppKit")
endif()

# JUCE's RC command only depends on the icon. Include the generated version
# metadata so an incremental version bump also updates Windows file properties.
if(WIN32)
  foreach(target zlplay-native-prototype zlplay-native-worker)
    get_target_property(info_file ${target} JUCE_INFO_FILE)
    get_target_property(code_dir ${target} JUCE_GENERATED_SOURCES_DIRECTORY)
    set_property(SOURCE "${code_dir}/${target}_resources.rc" APPEND PROPERTY OBJECT_DEPENDS "${info_file}")
  endforeach()
endif()
