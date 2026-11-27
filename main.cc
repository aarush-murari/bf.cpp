#include "input_buff/input_buff.h"
#include "lexer/lexer.h"
#include "parser/ast.h"
#include "parser/parser.h"
#include <iostream>
#include <variant>
int main(int argc, char** argv) {
    if (argc <= 0) {
        throw std::errc::invalid_argument;
    }
    InputBuff in(argv[1]);
    Lexer lexer(in);
    Parser parser(lexer);
    Program p = parser.parseProgram();
    Parser::printStmtList(p.stmtList);
    return 0;
}