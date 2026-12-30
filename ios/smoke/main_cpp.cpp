#include <cstdio>
#include <string>
#include <vector>

extern "C" int add(int a, int b);

int main() {
    std::vector<std::string> v{"ios", "smoke"};
    std::string joined;
    for (auto& s : v) joined += s + " ";
    std::printf("%sC++20: %d\n", joined.c_str(), add(40, 2));
    return 0;
}
