#ifndef BACKEND_H
#define BACKEND_H

#include "emit_llvm/emit_llvm.h"   // for BuiltModule
#include <string>

void emitObject(llvm::Module& mod, const std::string& path);

int runJit(BuiltModule&& bmod);

#endif