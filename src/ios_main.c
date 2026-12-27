/* iOS entry point: calls SDL_RunApp with SDL_main. */
#if defined(__APPLE__)
#include <TargetConditionals.h>
#if TARGET_OS_IPHONE
#include <stddef.h>
extern int SDL_main(int argc, char *argv[]);
int SDL_RunApp(int argc, char *argv[], int (*mainFunction)(int, char *[]), void *reserved);

int main(int argc, char *argv[]) {
    return SDL_RunApp(argc, argv, SDL_main, NULL);
}
#endif
#endif
