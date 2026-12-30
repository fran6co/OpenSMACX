#include <windows.h>

#include <string>

// Windows hands the program its parameters as one line.
int main(int count, char **words) {
    std::string line;
    for (int i = 1; i < count; ++i) line += (i > 1 ? " " : "") + std::string(words[i]);
    return WinMain((HINSTANCE)0x400000, NULL, &line[0], SW_SHOWNORMAL);
}
