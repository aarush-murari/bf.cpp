#include "parser.h"
#include "lexer/lexer.h"
#include "parser/ast.h"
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
    if (lexer_.peek(1)[0].kind == TokenKind::Eof) {
        return program;
    }
    throw std::runtime_error("Invalid parsing of program token");
}

StmtList Parser::parseStmtList() {
    StmtList stmtList;
    Token t = lexer_.peek(1)[0];
    // FIRST TESTS 
    while (t.kind <= TokenKind::LoopStart) {
        Stmt stmt = parseStmt();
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
        loopStmt.stmtList = parseStmtList();
        if(lexer_.peek(1)[0].kind == TokenKind::LoopEnd) {
            lexer_.getToken();
        }
        else {
            throw std::runtime_error("Unmatched ending loop");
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
    if (t.kind < TokenKind::LoopStart) {
        lexer_.getToken();
        cmdStmt.setToken(t);
    } 
    Token follow_token = lexer_.peek(1)[0]; 
    if (follow_token.kind <= TokenKind::LoopEnd || follow_token.kind == TokenKind::Eof ) {
        return cmdStmt;
    }
    throw std::runtime_error("Invalid parsing of command statement token");
}

void Parser::printStmtList(StmtList &sl) {
    for (Stmt &s : sl.stmtList) {
        if (CmdStmt *c = std::get_if<CmdStmt>(&s)) {
            std::cout << c->toString() << std::endl;
        }
        if (LoopStmt *l = std::get_if<LoopStmt>(&s)) {
            std:: cout << "<LoopStart>" << std::endl;
            printStmtList(l->stmtList);
            std:: cout << "<LoopEnd>" << std::endl;
        }
    }
}