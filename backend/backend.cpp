#include "backend/backend.h"

#include <llvm/ExecutionEngine/Orc/Core.h>
#include <llvm/ExecutionEngine/Orc/LLJIT.h>
#include <llvm/ExecutionEngine/Orc/Shared/ExecutorAddress.h>
#include <llvm/ExecutionEngine/Orc/Shared/ExecutorSymbolDef.h>
#include <llvm/ExecutionEngine/Orc/ThreadSafeModule.h>

#include <llvm/IR/LegacyPassManager.h>
#include <llvm/MC/TargetRegistry.h>
#include <llvm/Support/FileSystem.h>
#include <llvm/Support/TargetSelect.h>
#include <llvm/Target/TargetMachine.h>
#include <llvm/Target/TargetOptions.h>
#include <llvm/TargetParser/Host.h>
#include <llvm/Support/raw_ostream.h>

#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif

void emitObject(llvm::Module& mod, const std::string& path) {
    llvm::InitializeAllTargetInfos();
    llvm::InitializeAllTargets();
    llvm::InitializeAllTargetMCs();
    llvm::InitializeAllAsmParsers();
    llvm::InitializeAllAsmPrinters();

    llvm::Triple triple(llvm::sys::getDefaultTargetTriple());

    std::string err;
    const llvm::Target* target = llvm::TargetRegistry::lookupTarget(triple, err);
    if (!target) {
        throw std::runtime_error(err);
    }

    std::string CPU = "generic";
    std::string Features = "";
    llvm::TargetOptions opt;

    std::unique_ptr<llvm::TargetMachine> targetMachine(
        target->createTargetMachine(triple, CPU, Features, opt, llvm::Reloc::PIC_));
    if (!targetMachine) {
        throw std::runtime_error("Failed to create TargetMachine");
    }

    mod.setDataLayout(targetMachine->createDataLayout());
    mod.setTargetTriple(triple);

    std::error_code ec;
    llvm::raw_fd_ostream dest(path, ec, llvm::sys::fs::OF_None);
    if (ec) {
        throw std::runtime_error(ec.message());
    }

    llvm::legacy::PassManager pass;
    auto FileType = llvm::CodeGenFileType::ObjectFile;

    if (targetMachine->addPassesToEmitFile(pass, dest, nullptr, FileType)) {
        throw std::runtime_error("TargetMachine can't emit a file of this type");
    }

    pass.run(mod);
    dest.flush();
}

int runJit(BuiltModule&& bmod) {
    llvm::InitializeNativeTarget();
    llvm::InitializeNativeTargetAsmPrinter();
    llvm::InitializeNativeTargetAsmParser();

    auto jitOrErr = llvm::orc::LLJITBuilder().create();
    if (!jitOrErr) {
        throw std::runtime_error(llvm::toString(jitOrErr.takeError()));
    }
    auto jit = std::move(*jitOrErr);

    // Register external C runtime symbols explicitly (works with both static and dynamic libc)
    auto& mainJD = jit->getMainJITDylib();
    auto mangle = llvm::orc::MangleAndInterner(jit->getExecutionSession(), jit->getDataLayout());

    auto makeSym = [](auto* fnPtr) {
        return llvm::orc::ExecutorSymbolDef(
            llvm::orc::ExecutorAddr::fromPtr(fnPtr),
            llvm::JITSymbolFlags::Exported);
    };

    llvm::orc::SymbolMap syms;
    syms[mangle("malloc")]  = makeSym(&std::malloc);
    syms[mangle("calloc")]  = makeSym(&std::calloc);
    syms[mangle("realloc")] = makeSym(&std::realloc);
    syms[mangle("free")]    = makeSym(&std::free);
    syms[mangle("getchar")] = makeSym(&std::getchar);
    syms[mangle("putchar")] = makeSym(&std::putchar);
    syms[mangle("fflush")]  = makeSym(&std::fflush);
    syms[mangle("abort")]   = makeSym(&std::abort);
#ifdef _WIN32
    syms[mangle("write")]   = makeSym(&_write);
#else
    syms[mangle("write")]   = makeSym(&::write);
#endif

    if (auto err = mainJD.define(llvm::orc::absoluteSymbols(std::move(syms)))) {
        throw std::runtime_error(llvm::toString(std::move(err)));
    }

    llvm::orc::ThreadSafeModule tsm(std::move(bmod.mod), std::move(bmod.ctx));
    if (auto err = jit->addIRModule(std::move(tsm))) {
        throw std::runtime_error(llvm::toString(std::move(err)));
    }

    auto symOrErr = jit->lookup("main");
    if (!symOrErr) {
        throw std::runtime_error(llvm::toString(symOrErr.takeError()));
    }

    auto* mainFn = symOrErr->toPtr<int()>();
    int ret = mainFn();
    std::fflush(nullptr);
    return ret;
}