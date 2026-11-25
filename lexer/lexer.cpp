#include "lexer.h"
#include <optional>
#include <stdexcept>
#include <vector>

// lexer.cpp
static std::optional<TokenKind> kindOf(char c) {
    switch (c) {
        case '+': return TokenKind::Inc;
        case '-': return TokenKind::Dec;
        case '<': return TokenKind::L;
        case '>': return TokenKind::R;
        case ',': return TokenKind::In;
        case '.': return TokenKind::Out;
        case '[': return TokenKind::LoopStart;
        case ']': return TokenKind::LoopEnd;
        default:  return std::nullopt;          // comment char (including '\n')
    }
}

Token Lexer::next() {
    char c;
    for (;;) {                                  // loop, not recursion, to skip comments
        if (!in_.getChar(c)) {
            if (in_.isEOF()) return Token{TokenKind::Eof, offset_, line_, col_};
            throw std::runtime_error("I/O error while reading input");
        }
        const std::size_t o = offset_;                // location of THIS char, captured first
        const unsigned l = line_, k = col_;
        ++offset_;
        if (c == '\n') { ++line_; col_ = 1; } else { ++col_; }
        if (auto kind = kindOf(c)) return Token{*kind, o, l, k};
    }
}

Token Lexer::getToken() {
    if (!peekVector_.isEmpty()) {
        return peekVector_.pop();
    }
    else {
        return next();
    }
}

std::vector<Token> Lexer::peak(std::size_t n) {
    if (std::size_t size = peekVector_.size() < n) {
        n -= size;
    }
    for (std::size_t i = 0; i < n; i++) {
        peekVector_.push_back(next());
    }
    
}