#pragma once


enum class subsystem {
    lexer,
    parser,
    semantic,
    safetifier,
    limits, // limits a planned feature for TK-language
    source_loader,
    linker,
    none // for internal errors
};

enum class level {
    error,
    warning,
    help,
    internal,
    fatal
};

