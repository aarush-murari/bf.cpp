#ifndef AST_H
#define AST_H

#include "../lexer/lexer.h"
#include <cassert>
#include <string>
#include <variant>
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
 * Follow(STMT_LIST)    = {LoopEnd, Eof}
 * Follow(STMT)         = {Inc, Dec, L, R< In, Out, LoopStart, LoopEnd, Eof}
 * Follow(LOOP)         = {Inc, Dec, L, R< In, Out, LoopStart, LoopEnd, Eof} 
 * Follow(CND)          = {Inc, Dec, L, R< In, Out, LoopStart, LoopEnd, Eof}
 */



struct LoopStmt;
class CmdStmt;
using Stmt = std::variant<CmdStmt, LoopStmt>;


struct StmtList {
    std::vector<Stmt> stmtList;
};

struct Program {
    StmtList stmtList;
};
struct LoopStmt {
    StmtList stmtList;
};

class CmdStmt {
    public: 
        enum class StmtKind {Inc, Dec, L, R, In, Out};
        explicit CmdStmt() = default;
        explicit CmdStmt(Token token) : kind_(static_cast<StmtKind>(token.kind)), token_(token) {};
        void setToken(Token token) {
            kind_ = static_cast<StmtKind>(token.kind);
            token_ = token;
        }
        
        Token getToken() const {
            return token_;
        }
        
        StmtKind getKind() const {
            return kind_;
        }

        std::string toString() const {
            std::string stmtKindStr;
            switch (kind_) {
               	case (StmtKind::Inc):
                    stmtKindStr = "StmtKind::Inc";
                    break;
               	case (StmtKind::Dec):
                    stmtKindStr = "StmtKind::Dec";
                    break;
               	case (StmtKind::L):
                    stmtKindStr = "StmtKind::L";
                    break;
               	case (StmtKind::R):
                    stmtKindStr = "StmtKind::R";
                    break;
               	case (StmtKind::In):
                    stmtKindStr = "StmtKind::In";
                    break;
               	case (StmtKind::Out):
                    stmtKindStr = "StmtKind::Out";
                    break;
            }
            return std::format("<kind: {}, Token: {}>", stmtKindStr, token_.toString());  
        }
    private:
        StmtKind kind_;
        Token token_;
};

#endif