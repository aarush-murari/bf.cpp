#ifndef LEXER_H
#define LEXER_H

#include "../input_buff/input_buff.h"
#include <charconv>
#include <cstddef>
#include <deque>
#include <vector>
#include <string>
#include <format>

enum class TokenKind {Inc, Dec, L, R, In, Out, LoopStart, LoopEnd, Comment, Eof};

struct Token {
    TokenKind kind;
    std::size_t offset;
    unsigned line;
    unsigned col; 
    std::string toString() const {
        std::string tokenKindStr;
        switch (kind) {
           	case (TokenKind::Inc):
                tokenKindStr = "TokenKind::Inc";
                break;
           	case (TokenKind::Dec):
                tokenKindStr = "TokenKind::Dec";
                break;
           	case (TokenKind::L):
                tokenKindStr = "TokenKind::L";
                break;
           	case (TokenKind::R):
                tokenKindStr = "TokenKind::R";
                break;
           	case (TokenKind::In):
                tokenKindStr = "TokenKind::In";
                break;
           	case (TokenKind::Out):
                tokenKindStr = "TokenKind::Out";
                break;
            case (TokenKind::LoopStart):
          		tokenKindStr = "TokenKind::LoopStart";
          		break;
           	case (TokenKind::LoopEnd):
          		tokenKindStr = "TokenKind::LoopEnd";
          		break;
           	case (TokenKind::Comment):
          		tokenKindStr = "TokenKind::Comment";
          		break;
           	case (TokenKind::Eof):
          		tokenKindStr = "TokenKind::Eof";
          		break;
         }
         return std::format("<kind: {}, offset: {}, line: {}, col: {}>", tokenKindStr, offset, line, col);  
    }
};

class Lexer {
    public:
        explicit Lexer(InputBuff &in) : in_(in) {}
        Token getToken(); // returns Eof forever once input is exhausted
        std::vector<Token> peek(std::size_t n); // returns Eof forever once input is exhausted
    private:
        InputBuff &in_;
        std::deque<Token> peekDeque_;
        std::size_t offset_ = 0;
        unsigned line_ = 1, col_ = 1;
        Token next(); // returns Eof forever once input is exhausted
};

#endif