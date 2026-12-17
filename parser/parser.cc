#include "parser.h"
#include "lexer/lexer.h"
#include "parser/ast.h"
#include <cstddef>
#include <format>
#include <iostream>
#include <stdexcept>

Program Parser::parseProgram() {
    Token t = lexer_.peek(1)[0];
    Program program;
    // FIRST TESTS 
    if (t.kind <= TokenKind::LoopStart) {
        program.stmtList = parseStmtList();
    } else if (t.kind == TokenKind::Eof) {
        return program;
    }
    
    // FOLLOW TEST
    Token followToken = lexer_.peek(1)[0];
    if (followToken.kind == TokenKind::Eof) {
        return program;
    }
    if(followToken.kind == TokenKind::LoopEnd) {
        throw std::runtime_error(std::format("Unmatched LoopEnd\n\tLine: {}\n\tChar: {}", followToken.line, followToken.col));
    }
    throw std::runtime_error("Invalid parsing of program token");
}

StmtList Parser::parseStmtList() {
    StmtList stmtList;
    Token t = lexer_.peek(1)[0];
    // FIRST TESTS 
    while (t.kind <= TokenKind::LoopStart) {
        Stmt stmt = parseStmt();
        CmdStmt *cmdStmt = std::get_if<CmdStmt>(&stmt);
        if (cmdStmt && cmdStmt->getCount() == 0) {
            t = lexer_.peek(1)[0];
            continue;
        }
        stmtList.stmtList.push_back(stmt);
        t = lexer_.peek(1)[0];
    }
    if (t.kind == TokenKind::Eof) {
        return stmtList;
    }
    
    // FOLLOW TEST
    Token follow_token = lexer_.peek(1)[0]; 
    if (follow_token.kind == TokenKind::LoopEnd || follow_token.kind == TokenKind::Eof) {
        return stmtList;
    }
    throw std::runtime_error("Invalid parsing of statement list token");
}

Stmt Parser::parseStmt() {
    Stmt stmt;
    Token t = lexer_.peek(1)[0];
    if (t.kind < TokenKind::LoopStart) {
        stmt = parseCmdStmt();
    } 
    else if (t.kind == TokenKind::LoopStart) {
       stmt = parseLoopStmt();
    }

    // FOLLOW TEST
    Token follow_token = lexer_.peek(1)[0]; 
    if (follow_token.kind <= TokenKind::LoopEnd || follow_token.kind == TokenKind::Eof ) {
        return stmt;
    }
    throw std::runtime_error("Invalid parsing of statement token");
}

LoopStmt Parser::parseLoopStmt() {
    LoopStmt loopStmt;
    Token t = lexer_.peek(1)[0];
    if (t.kind == TokenKind::LoopStart) {
        lexer_.getToken();
        if (++loopDepth_ > kMaxLoopDepth) {
            throw std::runtime_error(std::format("Loops nested too deeply\n\tLine: {}\n\tChar: {}", t.line, t.col));
        }
        loopStmt.stmtList = parseStmtList();
        --loopDepth_;
        if(lexer_.peek(1)[0].kind == TokenKind::LoopEnd) {
            lexer_.getToken();
        }
        else {
            throw std::runtime_error(std::format("Unmatched LoopStart\n\tLine: {}\n\tChar: {}", t.line, t.col));
        }
    } 
    else {
        throw std::runtime_error("Invalid parsing of loop statement token");
    }

    // FOLLOW TEST
    Token follow_token = lexer_.peek(1)[0]; 
    if (follow_token.kind <= TokenKind::LoopEnd || follow_token.kind == TokenKind::Eof ) {
        return loopStmt;
    }
    throw std::runtime_error("Invalid parsing of program token");
}

CmdStmt Parser::parseCmdStmt() {
    CmdStmt cmdStmt;
    Token t = lexer_.peek(1)[0];
    if (t.kind < TokenKind::LoopStart && t.kind <= TokenKind::Dec) {
        lexer_.getToken();
        cmdStmt.setToken(t);
        t = lexer_.peek(1)[0];
        while (t.kind <= TokenKind::Dec) {
            lexer_.getToken();
            if (t.kind == TokenKind::Inc) {
                cmdStmt.incCount();
            }
            else if (t.kind == TokenKind::Dec) {
                cmdStmt.decCount();
            }
            t = lexer_.peek(1)[0];
        }
    } 
    else if (t.kind < TokenKind::LoopStart && t.kind == TokenKind::R) {
        lexer_.getToken();
        cmdStmt.setToken(t);
        t = lexer_.peek(1)[0];
        while (t.kind == TokenKind::R) {
            lexer_.getToken();
            cmdStmt.incCount();
            t = lexer_.peek(1)[0];
        }
    } 
    else if (t.kind < TokenKind::LoopStart && t.kind == TokenKind::L) {
        lexer_.getToken();
        cmdStmt.setToken(t);
        t = lexer_.peek(1)[0];
        while (t.kind == TokenKind::L) {
            lexer_.getToken();
            cmdStmt.incCount();
            t = lexer_.peek(1)[0];
        }
    } 
    else if (t.kind < TokenKind::LoopStart) {
        lexer_.getToken();
        cmdStmt.setToken(t);
        t = lexer_.peek(1)[0];
    } 
    
    Token follow_token = lexer_.peek(1)[0]; 
    if (follow_token.kind <= TokenKind::LoopEnd || follow_token.kind == TokenKind::Eof ) {
        return cmdStmt;
    }
    throw std::runtime_error("Invalid parsing of command statement token");
}

void Parser::printStmtList(const StmtList &sl, std::string &prefix, bool isRoot) {
    const std::vector<Stmt> &list = sl.stmtList;
    const std::size_t ogSize = prefix.size();
    for (std::size_t i = 0; i < list.size(); i++) {
        const Stmt &s = list[i];
        const bool isLast = i + 1 == list.size();
        std::cout << prefix;
        if (!isRoot) {
            std::cout << (isLast ? "    └── " : "    ├── "); // we need for offset so tree looks cleaner
        }
        if (const CmdStmt *c = std::get_if<CmdStmt>(&s)) {
            std::cout << c->toString() << '\n';
        } else if (const LoopStmt *l = std::get_if<LoopStmt>(&s)) {
            std::cout << "<LoopStart>\n";
            if (!isRoot) {
                prefix += isLast ? "    " : "    │   "; // don't know why. somehow not ofsetting the blank line just preserves formatting of the loop_end
            }
            printStmtList(l->stmtList, prefix, false);
            std::cout << prefix << "<LoopEnd>\n";   // prefix is "" at the root, so no isRoot check needed
            prefix.resize(ogSize);
        }
    }
}
