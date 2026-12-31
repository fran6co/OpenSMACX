// The translated game. CMakeLists.txt sets GAME_CODE to the name of the file.
asm(".text\n"
    ".balign 16\n"
    ".globl game_code\n"
    "game_code:\n"
    ".incbin \"" GAME_CODE "\"\n"
    ".globl game_code_end\n"
    "game_code_end:\n");
