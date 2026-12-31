cmake_minimum_required(VERSION 3.21)
project(LBPPCLauncher VERSION 0.2.1 LANGUAGES C CXX)

find_package(Qt6 6.8 REQUIRED COMPONENTS Quick QuickControls2)
qt_standard_project_setup(REQUIRES 6.8)

# The lbppc.com sign-in and the shadNet friends list, shared with the game (src/runtime_signin.c:
# the browser OAuth flow; src/runtime_friends.cpp: shadNet's protocol). Their HTTPS/TLS half is
# Android-only below, where the static OpenSSL of the ABI is linked.
set(lbppc_signin_dir "${CMAKE_CURRENT_SOURCE_DIR}/../../src")
set(lbppc_runtime_sources
    "${lbppc_signin_dir}/runtime_signin.c"
    "${lbppc_signin_dir}/runtime_friends.cpp")
qt_add_executable(LBPPCLauncher main.cpp LauncherSettings.cpp LauncherSettings.h CrashDiagnostics.cpp CrashDiagnostics.h ShaderListManager.cpp ShaderListManager.h VoiceAudio.cpp VoiceAudio.h
    ${lbppc_runtime_sources})
target_include_directories(LBPPCLauncher PRIVATE "${lbppc_signin_dir}")
# runtime_friends.cpp: shadNet's sockets, and TLS for the official server's tls:// address.
if(WIN32 AND NOT ANDROID)
    target_link_libraries(LBPPCLauncher PRIVATE ws2_32)
endif()
if(NOT ANDROID)
    find_package(OpenSSL QUIET)
    if(OpenSSL_FOUND)
        target_compile_definitions(LBPPCLauncher PRIVATE LBPPC_HAVE_OPENSSL)
        target_link_libraries(LBPPCLauncher PRIVATE OpenSSL::SSL OpenSSL::Crypto)
    endif()
endif()
qt_add_qml_module(LBPPCLauncher
    URI LBPPC.Launcher
    VERSION 1.0
    QML_FILES Main.qml Panel.qml SettingField.qml BindingDialog.qml LauncherButton.qml TouchEditor.qml
    RESOURCES LauncherModel.js
)
set(launcher_logo "${CMAKE_CURRENT_SOURCE_DIR}/../assets/logo-256.png")
set_source_files_properties("${launcher_logo}" PROPERTIES QT_RESOURCE_ALIAS "logo.png")
# The LBPMobile wordmark that replaces the header text (top-left of the window).
set(launcher_wordmark "${CMAKE_CURRENT_SOURCE_DIR}/../assets/lbpm.png")
set_source_files_properties("${launcher_wordmark}" PROPERTIES QT_RESOURCE_ALIAS "lbpm.png")
set(launcher_font "${CMAKE_CURRENT_SOURCE_DIR}/../fonts/Fredoka.ttf")
set_source_files_properties("${launcher_font}" PROPERTIES QT_RESOURCE_ALIAS "Fredoka.ttf")
# The Friends tab's Join-Discord artwork (replaces the old text button).
set(launcher_discord "${CMAKE_CURRENT_SOURCE_DIR}/../assets/joindiscord_nobg.png")
set_source_files_properties("${launcher_discord}" PROPERTIES QT_RESOURCE_ALIAS "joindiscord_nobg.png")
file(GLOB touch_art CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/touch-assets/*.png")
foreach(asset IN LISTS touch_art)
    get_filename_component(asset_name "${asset}" NAME)
    set_source_files_properties("${asset}" PROPERTIES QT_RESOURCE_ALIAS "${asset_name}")
endforeach()
qt_add_resources(LBPPCLauncher launcher_images PREFIX "/" FILES "${launcher_logo}" "${launcher_wordmark}" "${launcher_font}" "${launcher_discord}")
qt_add_resources(LBPPCLauncher touch_controller_art PREFIX "/touch-assets" FILES ${touch_art})
target_link_libraries(LBPPCLauncher PRIVATE Qt6::Quick Qt6::QuickControls2)
target_compile_features(LBPPCLauncher PRIVATE cxx_std_17)

if(ANDROID)
    get_filename_component(repo_root "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)
    if(DEFINED ANDROID_ABI AND NOT ANDROID_ABI STREQUAL "")
        set(game_abi "${ANDROID_ABI}")
    else()
        set(game_abi "${CMAKE_ANDROID_ARCH_ABI}")
    endif()
    if(game_abi STREQUAL "x86_64")
        set(default_game "${repo_root}/out/android/gpu/libmain.so")
        set(default_sdl "${repo_root}/android/prefix/lib/libSDL3.so")
        set(signin_ssl "${repo_root}/android/prefix/lib")
        set(signin_ssl_include "${repo_root}/android/prefix/include")
    elseif(game_abi STREQUAL "arm64-v8a")
        set(default_game "${repo_root}/androidarm64/out/gpu/libmain.so")
        set(default_sdl "${repo_root}/androidarm64/prefix/lib/libSDL3.so")
        set(signin_ssl "${repo_root}/androidarm64/prefix/lib")
        set(signin_ssl_include "${repo_root}/androidarm64/prefix/include")
    else()
        message(FATAL_ERROR "The game supports Android x86_64 and arm64-v8a builds only.")
    endif()
    # The sign-in's HTTPS and the friends list's TLS (cpp-httplib + OpenSSL): Qt's TLS plugins
    # ship without a libssl to dlopen, so the static OpenSSL of this ABI is linked in, exactly as
    # bbnet does in the game.
    target_sources(LBPPCLauncher PRIVATE "${repo_root}/src/runtime_signin_https.cpp")
    target_compile_definitions(LBPPCLauncher PRIVATE LBPPC_HAVE_OPENSSL)
    target_include_directories(LBPPCLauncher PRIVATE "${repo_root}/gpu/third_party/httplib" "${signin_ssl_include}")
    target_compile_definitions(LBPPCLauncher PRIVATE CPPHTTPLIB_OPENSSL_SUPPORT
        CPPHTTPLIB_ZLIB_SUPPORT CPPHTTPLIB_DISABLE_WINDOWS_AUTOMATIC_ROOT_CERTIFICATES_UPDATE
        CPPHTTPLIB_DISABLE_MACOSX_AUTOMATIC_ROOT_CERTIFICATES)
    target_link_libraries(LBPPCLauncher PRIVATE
        "${signin_ssl}/libssl.a" "${signin_ssl}/libcrypto.a" "${signin_ssl}/libz.a" dl m)
    set(LBPPC_ANDROID_GAME_LIBRARY "${default_game}" CACHE FILEPATH "Built libmain.so for this ABI")
    set(LBPPC_ANDROID_SDL_LIBRARY "${default_sdl}" CACHE FILEPATH "Built libSDL3.so for this ABI")
    set(default_prepared "${repo_root}/android/prepared/out")
    set(LBPPC_ANDROID_PREPARED_DIR "${default_prepared}" CACHE PATH "Windows-prepared Android game entry and content profile")
    foreach(library IN ITEMS LBPPC_ANDROID_GAME_LIBRARY LBPPC_ANDROID_SDL_LIBRARY)
        if(NOT EXISTS "${${library}}")
            message(FATAL_ERROR "${library} is missing. Build the Android game libraries or set ${library} in CMake.")
        endif()
    endforeach()
    foreach(name IN ITEMS boot-linked.bin content.bin)
        if(NOT EXISTS "${LBPPC_ANDROID_PREPARED_DIR}/${name}")
            message(FATAL_ERROR "${name} is missing from LBPPC_ANDROID_PREPARED_DIR: ${LBPPC_ANDROID_PREPARED_DIR}")
        endif()
    endforeach()
    set(package_dir "${CMAKE_CURRENT_BINARY_DIR}/android-package")
    file(MAKE_DIRECTORY "${package_dir}/src" "${package_dir}/libs/${game_abi}")
    file(GLOB_RECURSE android_sources CONFIGURE_DEPENDS LIST_DIRECTORIES false
        "${CMAKE_CURRENT_SOURCE_DIR}/android/*"
        "${repo_root}/android/src/sdl3/android-project/app/src/main/java/org/*")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${android_sources})
    file(COPY "${CMAKE_CURRENT_SOURCE_DIR}/android/" DESTINATION "${package_dir}")
    file(MAKE_DIRECTORY "${package_dir}/assets/lbppc-prepared")
    foreach(name IN ITEMS boot-linked.bin content.bin file_edits.bin voice_fallback.txt)
        if(EXISTS "${LBPPC_ANDROID_PREPARED_DIR}/${name}")
            configure_file("${LBPPC_ANDROID_PREPARED_DIR}/${name}"
                           "${package_dir}/assets/lbppc-prepared/${name}" COPYONLY)
        endif()
    endforeach()
    file(MAKE_DIRECTORY "${package_dir}/assets/lbppc-touch")
    foreach(asset IN LISTS touch_art)
        get_filename_component(asset_name "${asset}" NAME)
        configure_file("${asset}" "${package_dir}/assets/lbppc-touch/${asset_name}" COPYONLY)
    endforeach()
    file(MAKE_DIRECTORY "${package_dir}/res/drawable-nodpi")
    configure_file("${launcher_logo}" "${package_dir}/res/drawable-nodpi/lbpmobile_icon.png" COPYONLY)
    file(COPY "${repo_root}/android/src/sdl3/android-project/app/src/main/java/org" DESTINATION "${package_dir}/src")
    # SDL loads the game libraries in its own activity.
    set(game_copy "${package_dir}/libs/${game_abi}/libmain.so")
    set(sdl_copy "${package_dir}/libs/${game_abi}/libSDL3.so")
    add_custom_command(OUTPUT "${game_copy}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${package_dir}/libs/${game_abi}"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${LBPPC_ANDROID_GAME_LIBRARY}" "${game_copy}"
        COMMAND "${CMAKE_COMMAND}" -E touch "${game_copy}"
        DEPENDS "${LBPPC_ANDROID_GAME_LIBRARY}" VERBATIM)
    add_custom_command(OUTPUT "${sdl_copy}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${package_dir}/libs/${game_abi}"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${LBPPC_ANDROID_SDL_LIBRARY}" "${sdl_copy}"
        COMMAND "${CMAKE_COMMAND}" -E touch "${sdl_copy}"
        DEPENDS "${LBPPC_ANDROID_SDL_LIBRARY}" VERBATIM)
    add_custom_target(copy_game_libraries ALL DEPENDS "${game_copy}" "${sdl_copy}")
    add_dependencies(LBPPCLauncher copy_game_libraries)
    # Rebuild the APK when native libraries or Android sources change.
    set_property(TARGET LBPPCLauncher APPEND PROPERTY LINK_DEPENDS
        "${LBPPC_ANDROID_GAME_LIBRARY}" "${LBPPC_ANDROID_SDL_LIBRARY}" ${android_sources} ${touch_art})
    set_target_properties(LBPPCLauncher PROPERTIES
        QT_ANDROID_PACKAGE_NAME "com.lbpmobile.lbp3"
        QT_ANDROID_PACKAGE_SOURCE_DIR "${package_dir}"
        QT_ANDROID_MIN_SDK_VERSION 26)
    add_custom_command(TARGET LBPPCLauncher POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "$<TARGET_FILE:LBPPCLauncher>"
            "${package_dir}/libs/${game_abi}/$<TARGET_FILE_NAME:LBPPCLauncher>"
        VERBATIM)
endif()

option(LBPPC_LAUNCHER_TESTS "Build launcher tests on the desktop" OFF)
if(LBPPC_LAUNCHER_TESTS AND NOT ANDROID)
    find_package(Qt6 6.8 REQUIRED COMPONENTS Test QuickTest)
    enable_testing()
    qt_add_executable(launcher_settings_test tests/SettingsTest.cpp LauncherSettings.cpp LauncherSettings.h CrashDiagnostics.cpp CrashDiagnostics.h
        ${lbppc_runtime_sources})
    target_link_libraries(launcher_settings_test PRIVATE Qt6::Test Qt6::Gui)
    target_include_directories(launcher_settings_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}" "${lbppc_signin_dir}")
    add_test(NAME launcher_settings COMMAND launcher_settings_test)
    qt_add_executable(launcher_quick_test tests/QuickTest.cpp LauncherSettings.cpp LauncherSettings.h
        ${lbppc_runtime_sources})
    target_link_libraries(launcher_quick_test PRIVATE Qt6::QuickTest Qt6::Quick Qt6::QuickControls2)
    target_include_directories(launcher_quick_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}" "${lbppc_signin_dir}")
    target_compile_definitions(launcher_quick_test PRIVATE QUICK_TEST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests")
    qt_add_resources(launcher_quick_test test_images PREFIX "/" FILES "${launcher_logo}" "${launcher_font}")
    add_test(NAME launcher_quick COMMAND launcher_quick_test)
    foreach(target IN ITEMS launcher_settings_test launcher_quick_test)
        if(WIN32)
            target_link_libraries(${target} PRIVATE ws2_32)
        endif()
        if(OpenSSL_FOUND)
            target_compile_definitions(${target} PRIVATE LBPPC_HAVE_OPENSSL)
            target_link_libraries(${target} PRIVATE OpenSSL::SSL OpenSSL::Crypto)
        endif()
    endforeach()
endif()
