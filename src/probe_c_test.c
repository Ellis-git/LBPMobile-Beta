#include <SDL.h>
#include <stdio.h>
#include "runtime_lowalloc.h"
#include "runtime_android_args.h"

void runtime_low_arena(void);
void android_args_bootstrap(void);

int SDL_main(int argc, char* argv[])
{
    (void)argc;
    (void)argv;
    printf("LBPPC SDL_main entered
");
    runtime_low_arena();
    android_args_bootstrap();
    printf("LBPPC initialized
");
    return 0;
}
