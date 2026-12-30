#include <stdio.h>
/* C caller against the C++ static library: proves cross-language linking for iOS. */
int add(int a, int b);
int main(void) {
    printf("ios smoke C->C++ link: %d\n", add(40, 2));
    return 0;
}
