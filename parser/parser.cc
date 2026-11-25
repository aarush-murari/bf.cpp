#include "parser.h"
#include <stdexcept>

Program Parser::parseProgram() {
    Token t = lexer_.getToken();
    Program program;
    if (t.kind <= TokenKind::LoopStart) {
        program = parseStmtList();
    }
    if (lexer_.getToken().kind == TokenKind::Eof) {
        return program;
    }
    lexer_.ungetToken()
    throw std::runtime_error("Invalid parsing of program token");
}