from pathlib import Path

path = Path(__file__).resolve().parent.parent / "gpu" / "CMakeLists.txt"
text = path.read_text(encoding="utf-8")
target_marker = "target_link_libraries(bb-gpu-capabilities PRIVATE Vulkan::Vulkan d3d12 dxgi)\nendif()"
android_marker = "# lbppc (Android): SDLActivity"
kind_marker = "if (WIN32)\n    set(BBGPU_KIND STATIC)"
if android_marker not in text:
    if text.count(target_marker) != 1:
        raise SystemExit("Windows runtime target anchor count: %d" % text.count(target_marker))
    block = """target_link_libraries(bb-gpu-capabilities PRIVATE Vulkan::Vulkan d3d12 dxgi)
elseif (ANDROID)
    # lbppc (Android): SDLActivity dlopens libmain.so and calls its SDL_main, so the runtime,
    # the GPU library and every dependency are linked into one shared object (bbgpu is STATIC
    # above). CMake resolves bbgpu's transitive static dependencies here, which a hand-written
    # clang command line would have to repeat.
    file(GLOB BB_RUNTIME CONFIGURE_DEPENDS ../src/runtime*.c)
    file(GLOB BB_ATRAC9 CONFIGURE_DEPENDS ../third_party/LibAtrac9/C/src/*.c)
    add_library(atrac9 STATIC ${BB_ATRAC9})
    target_compile_options(atrac9 PRIVATE -w)
    set_target_properties(atrac9 PROPERTIES C_STANDARD 99 INTERPROCEDURAL_OPTIMIZATION OFF)
    add_library(main SHARED ../src/probe.c ${BB_RUNTIME} ../src/vulkan_smoke.c)
    target_compile_definitions(main PRIVATE main=SDL_main)
    set_target_properties(main PROPERTIES C_STANDARD 11 C_EXTENSIONS OFF OUTPUT_NAME main)
    target_include_directories(main PRIVATE .. ../src)
    target_link_libraries(main PRIVATE bbgpu atrac9)
    # Clang's set-but-unused global warning on the runtime's diagnostic counters.
    target_compile_options(main PRIVATE -Wno-unused-but-set-global)
endif()
"""
    text = text.replace(target_marker, block, 1)

if kind_marker in text:
    text = text.replace(kind_marker, kind_marker.replace("if (WIN32)", "if (WIN32 OR ANDROID)"), 1)
elif ("if (WIN32 OR ANDROID)\n    set(BBGPU_KIND STATIC)" not in text and
      "if (WIN32 OR ANDROID OR IOS)\n    set(BBGPU_KIND STATIC)" not in text):
    raise SystemExit("bbgpu library-kind anchor not found")

x11_find = "if (NOT WIN32)\n    pkg_check_modules(X11 REQUIRED IMPORTED_TARGET x11)\nendif()"
x11_find_android = "if (NOT WIN32 AND NOT ANDROID AND NOT IOS)\n    pkg_check_modules(X11 REQUIRED IMPORTED_TARGET x11)\nendif()"
if x11_find in text:
    text = text.replace(x11_find, x11_find_android, 1)
elif (x11_find_android not in text and
      "if (NOT WIN32 AND NOT ANDROID)\n    pkg_check_modules(X11 REQUIRED IMPORTED_TARGET x11)\nendif()" not in text):
    raise SystemExit("X11 package anchor not found")

x11_link = "else()\n    target_link_libraries(bbgpu PUBLIC PkgConfig::X11)\nendif()"
x11_link_android = "elseif (NOT ANDROID AND NOT IOS)\n    target_link_libraries(bbgpu PUBLIC PkgConfig::X11)\nendif()"
if x11_link in text:
    text = text.replace(x11_link, x11_link_android, 1)
elif (x11_link_android not in text and
      "elseif (NOT ANDROID)\n    target_link_libraries(bbgpu PUBLIC PkgConfig::X11)\nendif()" not in text):
    raise SystemExit("X11 link anchor not found")

protoc_anchor = 'add_custom_command(\n    OUTPUT "${SHADNET_PROTO_OUT}/shadnet.pb.cc" "${SHADNET_PROTO_OUT}/shadnet.pb.h"'
protoc_android = """if (ANDROID)
    if (NOT BB_HOST_PROTOC OR NOT EXISTS "${BB_HOST_PROTOC}")
        message(FATAL_ERROR "BB_HOST_PROTOC must name the host protoc executable")
    endif()
    set(BB_PROTOC_COMMAND "${BB_HOST_PROTOC}")
else()
    set(BB_PROTOC_COMMAND protobuf::protoc)
endif()

"""
protoc_command = "    COMMAND protobuf::protoc"
if protoc_command in text:
    if text.count(protoc_anchor) != 1:
        raise SystemExit("protobuf custom command anchor count: %d" % text.count(protoc_anchor))
    text = text.replace(protoc_anchor, protoc_android + protoc_anchor, 1)
    text = text.replace(protoc_command, "    COMMAND ${BB_PROTOC_COMMAND}", 1)
elif "    COMMAND ${BB_PROTOC_COMMAND}" not in text:
    raise SystemExit("protobuf command anchor not found")

path.write_text(text, encoding="utf-8")
print("Android CMake target configured (static bbgpu, no X11 dependency, host protoc)")
