/* Manual launcher-only builds (quick probe APKs): the SDL entry shim.
   The full game build (android/build-android.sh) gets SDL_main from probe.c
   instead, with the game entry as lbppc_game_main in the same libmain.so. */
int lbpmobile_launcher_main(int argc, char *argv[]);

int SDL_main(int argc, char *argv[]) {
    return lbpmobile_launcher_main(argc, argv);
}
