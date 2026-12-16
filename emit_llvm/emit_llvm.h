#ifndef EMIT_LLVM_H
#define EMIT_LLVM_H

#include <llvm/IR/BasicBlock.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Module.h>
#include <llvm/IR/IRBuilder.h>
#include <memory>

#include "parser/ast.h"

struct BuiltModule {
    std::unique_ptr<llvm::LLVMContext> ctx;
    std::unique_ptr<llvm::Module> mod;
};

BuiltModule emit_llvm(const Program &p);
#endif
