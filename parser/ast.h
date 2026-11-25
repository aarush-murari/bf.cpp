#ifndef AST_H
#define AST_H

#include "../lexer/lexer.h"
#include <cassert>
#include <vector>

/*
 * Here is our PRDP
 * For our parser we must define a CFG first:
 * PROGRAM      -> STMNT_LIST
 * STMNT_LIST   -> STMNT STMNT_LIST | ε
 * STMT         -> CMD | LOOP
 * LOOP         -> LoopStart STMT_LIST LoopEnd 
 * CMD          -> Inc | Dec | L | R | In | Out  
 */

/* 
 * First-Sets
 * ----------
 * First(PROGRAM)   = {First(STMT_LIST)} = {Inc. Dec. L. R. In. Out. LoopStart. ε}
 * First(STMT_LIST) = {First(STMT)} = {First(STMT). ε} = {Inc. Dec. L. R. In. Out. LoopStart. ε}
 * First(STMT)      = {First(CMD). First(LOOP)} = {Inc. Dec. L. R. In. Out. LoopStart}
 * First(LOOP)      = {LoopStart}
 * First(CND)       = {Inc. Dec. L. R. In. Out}
 */

/* 
 * Follow-Sets
 * ----------
 * Follow(PROGRAM)      = {Eof}
 * Follow(STMT_LIST)    = {Eof}
 * Follow(STMT)         = {Inc, Dec, L, R< In, Out, LoopStart, Eof}
 * Follow(LOOP)         = {Inc, Dec, L, R< In, Out, LoopStart, Eof} 
 * Follow(CND)          = {Inc, Dec, L, R< In, Out, LoopStart, Eof}
 */

struct Program {
};

struct Stmt {};

struct CmdStmt : public Stmt {
    enum class StmtKind {Inc, Dec, L, R, In, Out};
    StmtKind kind;
    explicit CmdStmt(StmtKind kind) : kind(kind) {}
    explicit CmdStmt(TokenKind k) : kind(static_cast<StmtKind>(k)) {};
};

struct StmtList : public Program {
    std::vector<Stmt> stmtList;
};

struct LoopStmt : public Stmt {
    StmtList stmtList;
};

#endif