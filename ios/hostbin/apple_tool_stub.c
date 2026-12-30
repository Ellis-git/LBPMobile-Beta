/* No-op stand-in for Apple's install_name_tool on the Windows cross build.
 * CMake's Darwin rules invoke it when enabling OBJC/creating dylibs; nothing in
 * this toolchain relies on it rewriting Mach-O load commands (install names are
 * set at link time with -Wl,-install_name). Always succeeds, ignores args. */
int main(int argc, char** argv) { (void)argc; (void)argv; return 0; }
