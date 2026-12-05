#include <iostream>

#include <string>
#include <string_view>

#include "lexer.hpp"
#include "parser.hpp"
#include "semantic/type_checker.hpp"
#include "codegen.hpp"

using std::endl;
using std::cout;
using std::cerr;

using std::string;
using std::string_view;

int main(int argc, char** argv) {
    string code = {
R"(
    let float a = 5.25;
    
    func add(int a, int b) int {
        return a + b;
    }

    // Hello!
    func main() {
        a = 5;
        add(a, 5);
        return;
    }
)"
    };
    
    lang::DiagnosticEngine diagnostics;
    
    lang::Lexer lexer(code, diagnostics);
    auto tokens = lexer.tokenize();

    lang::Parser parser(tokens, diagnostics);
    auto parsed = parser.parse();

    lang::TypeChecker typechecker(diagnostics);
    typechecker.check(parsed);

    lang::Codegen codegen;
    codegen.generate(parsed);
    codegen.print_ir(); 
    
    if (diagnostics.has_diagnostics()) {
        diagnostics.print_all();
    }

    /*string_view command = argv[1];
    if (command == "run") {
        return 0;
    }*/
    return 0;
}