// SPDX-License-Identifier: Apache-2.0

#include "diagnostic.hxx"
#include <string>
#include <iostream>

void diagnostics::throw_diagnostic(diagnostic Diagnostic, std::string mess) {
std::string Level;
std::string Subsystem;

switch(Diagnostic.level)
{
    case level::error: {
        Level = "Error";
        break;
    }

    case level::fatal: {
        Level = "Fatal";
        break;
    }

    case level::internal: {
        Level = "Internal";
        break;
    }

    case level::warning: {
        Level = "Warning";
        break;
    }

    case level::help: {
        Level = "Help";
        break;
    }

}

switch(Diagnostic.subsystem)
{
case subsystem::lexer: {
    Subsystem = "Lexer";
    break;
}

case subsystem::limits: {
    Subsystem = "Limits";
    break;
}

case subsystem::linker: {
    Subsystem = "Linker";
    break;
}

case subsystem::parser: {
    Subsystem = "Parser";
    break;
}

case subsystem::safetifier: {
    Subsystem = "Safetifier";
    break;
}

case subsystem::semantic: {
    Subsystem = "Semantic analysis";
    break;
}

case subsystem::source_loader: {
    Subsystem = "Source loader";
    break;
}

default: {
    Subsystem = "None";
    break;
}

}

std::string error_code = diagcode.generate_code();


std::cout << '[' << Subsystem << ']: '
     << Level << ": " << mess << '\n';

if(Level != "Internal") {
std::cout << "Line: " << Diagnostic.object.location.getLine() << '\n';
std::cout << "Column: " << Diagnostic.object.location.getColumn() << '\n';
std::cout << "Error code: " << error_code << '\n';
}

}

