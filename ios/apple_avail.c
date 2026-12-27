/* Availability builtins normally supplied by Apple's compiler-rt (libclang_rt.ios.a),
 * which ships with Xcode and does not exist on this Windows toolchain.
 *
 * clang lowers @available()/__builtin_available() in SDK headers and ObjC sources
 * (e.g. SDL's UIKit files) to calls of these two functions. This build's
 * deployment target is iOS 16.0, so "is the runtime at least X" is answered from
 * that target: anything up to and including 16.0 is available, later versions are
 * not (conservative: the older API path is taken rather than a 16.1+ call on a
 * 16.0 device).
 */

int __isPlatformVersionAtLeast(int platform, int major, int minor, int subminor);
int __isOSVersionAtLeast(int major, int minor, int subminor);

int __isPlatformVersionAtLeast(int platform, int major, int minor, int subminor) {
    (void)platform;
    if (major < 16) return 1;
    if (major > 16) return 0;
    if (minor > 0) return 0;
    if (subminor > 0) return 0;
    return 1;
}

int __isOSVersionAtLeast(int major, int minor, int subminor) {
    if (major < 16) return 1;
    if (major > 16) return 0;
    if (minor > 0) return 0;
    if (subminor > 0) return 0;
    return 1;
}
