#pragma once
#include "compiler/tkc_diagnostics/diagnostic_types.hxx"
#include "compiler/tkc_frontend/common/sourcepos.hxx"
#include "gor.hxx"
#include <string>
#include <vector>

class diagnostic_code_gen {
    public:
    static std::string generate_code();
};

static std::vector<std::string> diagnostic_codes;

struct diagnostic_info {
subsystem subsystem;
level level;
object object;
};

using diagnostic = diagnostic_info;
static diagnostic_code_gen diagcode;

struct diagnostics {
    void throw_diagnostic(diagnostic diagnostic, std::string mess);
};

