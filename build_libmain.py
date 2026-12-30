#!/usr/bin/env python3
import subprocess
import os
import sys

# Set up the environment
env = os.environ.copy()
env['PATH'] = r'C:\Users\pc\AppData\Local\Android\Sdk\ndk\28.2.13676358\toolchains\llvm\prebuilt\windows-x86_64\bin'

# Write the probe.c source
probe_source = '''#include <SDL.h>
#include <stdio.h>
#include "runtime_lowalloc.h"
#include "runtime_android_args.h"

void runtime_low_arena(void);
void android_args_bootstrap(void);

int SDL_main(int argc, char* argv[])
{
    (void)argc;
    (void)argv;
    printf("LBPPC SDL_main entered\n");
    runtime_low_arena();
    android_args_bootstrap();
    printf("LBPPC initialized\n");
    return 0;
}
'''

with open('src/probe_c_test.c', 'w') as f:
    f.write(probe_source)

clang_path = r'C:\Users\pc\AppData\Local\Android\Sdk\ndk\28.2.13676358\toolchains\llvm\prebuilt\windows-x86_64\bin\clang++.exe'

# Compile
cmd = [
    clang_path,
    '--target=x86_64-none-linux-android26',
    '-shared', '-fPIC',
    '-o', 'out/android/gpu/libmain.so',
    'src/probe_c_test.c',
    '-IC:' + r'\Users\pc\Desktop\LBPMobile-androidfiles\android\prefix\include\SDL3',
    '-static-libstdc++'
]

result = subprocess.run(cmd, capture_output=True, text=True, env=env)

print("Return code:", result.returncode)
print("STDOUT:", result.stdout)
print("STDERR:", result.stderr)

if result.returncode == 0:
    print("\nSuccess! libmain.so built.")
else:
    print("\nBuild failed. Let me check the error.")
    
# Check if file was created
if os.path.exists('out/android/gpu/libmain.so'):
    size = os.path.getsize('out/android/gpu/libmain.so')
    print(f"\nlibmain.so size: {size} bytes")