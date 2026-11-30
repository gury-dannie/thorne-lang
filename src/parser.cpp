#include "parser.hpp"

namespace lang {

ast::Program Parser::parse() {
    ast::Program program;
    while(!is_at_end()) {
        switch(peek().type) {
            case TokenType::Let:
                //program.globals.push_back(parse_var_decl());
                break;
                    
            default:
                diagnostics.report(Stage::Parser, peek().location, "Expected declaration");
                next();
                break;
        }
    }

    return program;
}

}