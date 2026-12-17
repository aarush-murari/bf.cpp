#include "backend/backend.h"
#include "emit_llvm/emit_llvm.h"
#include "input_buff/input_buff.h"
#include "lexer/lexer.h"
#include "parser/ast.h"
#include "parser/parser.h"

#include <iostream>
#include <llvm/IR/Verifier.h>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

int main(int argc, char** argv) {
    std::vector<std::string_view> args(argv, argv + argc);  // skip program name
    try {
        if (argc <= 1) {
            throw std::invalid_argument("No arguments passed");
        }

        if (argc < 3) {
            throw std::invalid_argument("Too few args");
        }
        
        InputBuff in(argv[1]);
        Lexer lexer(in);
        Parser parser(lexer);
        Program p = parser.parseProgram();
        
        struct BuiltModule bmod;

        if (argc >= 3) {
            if (args[2] == "--show-parse-tree" || args[2] == "-T") { 
                std::string prefix;
                Parser::printStmtList(p.stmtList, prefix);
                return 0;
            }
            
            BuiltModule bmod = emit_llvm(p);
            if (llvm::verifyModule(*bmod.mod, &llvm::errs())) {
                // Returns true if the module is broken, and prints the exact invalid instruction to stderr
                throw std::runtime_error("LLVM module verification failed");
            }
            if (args[2] == "--emit-llvm" || args[2] == "-L") { 
                bmod = emit_llvm(p);
                bmod.mod->print(llvm::outs(), nullptr);
            }
            else if (args[2] == "--emit-obj" || args[2] == "-c") { 
                std::string objstring;
                if (argc >= 4) {
                    objstring = args[3];
                } else {
                    objstring = "output.o";
                }
                std::string outPath = (argc >= 4) ? std::string(args[3]) : objstring;
                emitObject(*bmod.mod, outPath);
            } else if (args[2] == "--jit" || args[2] == "-J") {
                return runJit(std::move(bmod));
            } else {
                throw std::invalid_argument("Unknown flag: " + std::string(args[2]));
            }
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