#ifndef DIAGNOSTICS_HPP
#define DIAGNOSTICS_HPP

#include <iostream>
#include <string>
#include <vector>

#include "tokens.hpp"

namespace lang {

enum class ErrorStage {
    Lexer
};

struct Diagnostic {
    ErrorStage stage;
    SourceLocation location;
    std::string message;
};

class DiagnosticEngine {
private:
    std::vector<Diagnostic> errors;
public:
    void report(ErrorStage stage, SourceLocation location, std::string message) {
        errors.push_back(Diagnostic{
            .stage = stage,
            .location = location,
            .message = std::move(message)
        });
    }

    bool has_errors() {
        return !errors.empty();
    }

    const std::vector<Diagnostic>& get_errors() const {
        return errors;
    }

    void print_all() const {
        for (const auto& err : errors) {
            std::cerr << "[Error] [Line " << err.location.line << "] " << err.message << '\n';
        }
    }
};

}
#endif