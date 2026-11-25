#ifndef LEXER_H
#define LEXER_H

#include "../input_buff/input_buff.h"
#include <cstddef>
#include <deque>
#include <vector>
#include <string>

enum class TokenKind {Inc, Dec, L, R, In, Out, LoopStart, LoopEnd, Comment, Eof};

struct Token {
    TokenKind kind;
    std::size_t offset;
    unsigned line;
    unsigned col; 
};

class Lexer {
    public:
        explicit Lexer(InputBuff &in) : in_(in) {}
        Token getToken(); // returns Eof forever once input is exhausted
        std::vector<Token> peak(std::size_t n); // returns Eof forever once input is exhausted
    private:
        InputBuff &in_;
        std::deque<Token> peekVector_;
        std::size_t offset_ = 0;
        unsigned line_ = 1, col_ = 1;
        Token next(); // returns Eof forever once input is exhausted
};

#endif