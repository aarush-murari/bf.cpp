#ifndef PARSER_H
#define PARSER_H

#include "../lexer/lexer.h"
#include "ast.h"
#include <variant>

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
 * Follow(STMT_LIST)    = {LoopEnd, Eof}
 * Follow(STMT)         = {Inc, Dec, L, R< In, Out, LoopStart, Eof}
 * Follow(LOOP)         = {Inc, Dec, L, R< In, Out, LoopStart, Eof} 
 * Follow(CND)          = {Inc, Dec, L, R< In, Out, LoopStart, Eof}
 */

class Parser {
    public:
        Parser(Lexer & lexer) : lexer_(lexer) {}
        Program parseProgram();
        StmtList parseStmtList();
        Stmt parseStmt();
        CmdStmt parseCmdStmt();
        LoopStmt parseLoopStmt();
        static void printStmtList(const StmtList &sl, std::string& prefix, bool isRoot = true); 
    private:
        Lexer &lexer_;
        static constexpr std::size_t kMaxLoopDepth = 1000;
        std::size_t loopDepth_ = 0;
};

#endif
