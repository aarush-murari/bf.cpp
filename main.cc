#include "emit_llvm/emit_llvm.h"
#include "input_buff/input_buff.h"
#include "lexer/lexer.h"
#include "parser/ast.h"
#include "parser/parser.h"
#include <iostream>
#include <llvm/IR/Verifier.h>
int main(int argc, char** argv) {
    std::vector<std::string_view> args(argv, argv + argc);  // skip program name
    try {
        if (argc <= 1) {
            throw std::invalid_argument("No arguments passed");
        }
        InputBuff in(argv[1]);
        Lexer lexer(in);
        Parser parser(lexer);
        Program p = parser.parseProgram();
        std::string prefix;
        
        struct BuiltModule bmod;

        if (argc >= 3 && (args[2] == "--show-parse-tree" || args[2] == "-T")) { 
            Parser::printStmtList(p.stmtList, prefix);
        }
        else {
            bmod = emit_llvm(p);
            if (llvm::verifyModule(*bmod.mod, &llvm::errs())) {
                // Returns true if the module is broken, and prints the exact invalid instruction to stderr
                throw std::runtime_error("LLVM module verification failed");
            }
            
            bmod.mod->print(llvm::outs(), nullptr);
        }
        
    } catch (const std::runtime_error& e) {
        std::cerr << "[runtime_error] " << e.what() << '\n';
    } catch (const std::exception& e) {
        std::cerr << "[error]" << e.what() << '\n';
        return 1;
    } catch (...) {
        std::cerr << "An unknown error occurred.\n";
        return 1;
    }
    return 0;
}