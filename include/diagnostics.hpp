#ifndef DIAGNOSTICS_HPP
#define DIAGNOSTICS_HPP

#include <iostream>
#include <string>
#include <string_view>
#include <vector>

#include "tokens.hpp"

namespace lang {

enum class Severity { Error, Warning, Note };
enum class Stage { Lexer, Parser, Semantic, Codegen };

struct Diagnostic {
    Severity severity;
    Stage stage;
    SourceLocation location;
    std::string message;
};

class DiagnosticEngine {
private:
    std::vector<Diagnostic> diagnostics;

    // --- Helpers ---
    static std::string_view to_string(Severity severity) {
        switch(severity) {
            case Severity::Error:   return "Error";
            case Severity::Warning: return "Warning";
            case Severity::Note:    return "Note";
            default:                return "Unknown";
        }
    }
public:
    void report(Stage stage, SourceLocation location, std::string message, Severity severity = Severity::Error) {
        diagnostics.push_back(Diagnostic{
            .severity = severity,
            .stage = stage,
            .location = location,
            .message = std::move(message)
        });
    }

    bool has_diagnostics() {
        return !diagnostics.empty();
    }

    const std::vector<Diagnostic>& get_diagnostics() const {
        return diagnostics;
    }

    void print_all() const {
        for (const auto& diag : diagnostics) {
            std::cerr << "[" << to_string(diag.severity) << "] [Line " << diag.location.line << "] " << diag.message << '\n';
        }
    }
};

}
#endif