#include <iostream>

#include <string>
#include <string_view>

#include "lexer.hpp"

using std::endl;
using std::cout;
using std::cerr;

using std::string;
using std::string_view;

int main(int argc, char** argv) {
    string code = {
R"(
    int a = 5;
)"
    };
    
    string_view command = argv[1];
    if (command == "run") {
        Lexer lexer(code);
        lexer.tokenize();
        
        return 0;
    }

    cerr << "Wrong command!" << endl;
    return 1;
}