#include <llvm/IR/BasicBlock.h>
#include <llvm/IR/Constants.h>
#include <llvm/IR/DerivedTypes.h>
#include <llvm/IR/Function.h>
#include <llvm/IR/InstrTypes.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Module.h>
#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/Value.h>
#include <llvm/IR/Verifier.h>
#include <llvm/IRReader/IRReader.h>
#include <llvm/Support/SourceMgr.h>
#include <llvm/Support/raw_ostream.h>
#include <llvm/TargetParser/Host.h>
#include <llvm/TargetParser/Triple.h>
#include <memory>

#include "emit_llvm.h"
#include "parser/ast.h"

struct Externals {
    // declare ptr @malloc(i64)
    llvm::FunctionCallee mallocFn;
    
    // declare ptr @calloc(i64, i64)
    llvm::FunctionCallee callocFn;
    
    // declare ptr @realloc(ptr, i64)
    llvm::FunctionCallee reallocFn;
    
    // declare void @free(ptr)
    llvm::FunctionCallee freeFn;
    
    // declare i32 @getchar()
    llvm::FunctionCallee getcharFn;
    
    // declare i32 @putchar(i32) 
    llvm::FunctionCallee putcharFn;
    
    // declare i32  @fflush(ptr)
    llvm::FunctionCallee fflushFn;
    
    // declare i64  @write(i32, ptr, i64)
    llvm::FunctionCallee writeFn;
    
    // declare void @abort() noreturn nounwind
    llvm::Function *abortFn;
};

Externals declareExternals(llvm::Module &mod, llvm::IRBuilder<> &builder);

llvm::Function *defineWriteStderr(llvm::Module &mod, llvm::IRBuilder<> &builder,
                                  const Externals &ext, bool isWin);

llvm::Function *defineTapeConstructor(llvm::LLVMContext &ctx,
                                      llvm::Module &mod,
                                      llvm::IRBuilder<> &builder,
                                      llvm::StructType *tapeType, 
                                      const Externals &ext); 

llvm::Function *defineTapeDestructor(llvm::LLVMContext &ctx,
                                     llvm::Module &mod,
                                     llvm::IRBuilder<> &builder,
                                     llvm::StructType *tapeType, 
                                     const Externals &ext); 

llvm::Function *defineGrowTape(llvm::LLVMContext &ctx,
                                     llvm::Module &mod,
                                     llvm::IRBuilder<> &builder,
                                     llvm::StructType *tapeType, 
                                     const Externals &ext); 

llvm::Function *defineMain(const Program &p,
                                llvm::LLVMContext &ctx,
                                llvm::Module &mod,
                                llvm::IRBuilder<> &builder,
                                llvm::StructType *tapeType, 
                                llvm::Function *constructTapeFn, 
                                llvm::Function *destructTapeFn, 
                                llvm::Function *growTapeFn, 
                                const Externals &ext,
                                llvm::Function *writeStderrFn);

llvm::BasicBlock* emit_commands(const StmtList &sl,
                                    llvm::BasicBlock *fmovrBB,
                                    llvm::LLVMContext &ctx,
                                    llvm::IRBuilder<> &builder,
                                    llvm::StructType *tapeType, 
                                    llvm::Value *tape, 
                                    const Externals &ext,
                                    llvm::Function *mainFn,
                                    llvm::Function *growTapeFn);

BuiltModule emit_llvm(const Program &p) {
    auto ctx = std::make_unique<llvm::LLVMContext>();
    auto mod = std::make_unique<llvm::Module>("bf_module", *ctx);
    mod->setTargetTriple(llvm::Triple(llvm::sys::getDefaultTargetTriple()));
    bool isWin = mod->getTargetTriple().isOSWindows();
    llvm::IRBuilder<> builder(*ctx);
    
    // declare externals
    Externals ext = declareExternals(*mod, builder);
    
    // tape struct
    llvm::StructType* tapeType = llvm::StructType::create(*ctx, "tape");
    tapeType->setBody({
        builder.getPtrTy(),   // idx 0 = unsigned char*
        builder.getInt64Ty(), // idx 1 = head_pos
        builder.getInt64Ty()  // idx 2 = tape_size
    });
    
    llvm::Function *writeStderrFn = defineWriteStderr(*mod, builder, ext, isWin);
    // define i32 @construct_tape(ptr %t)
    llvm::Function *constructorFn = defineTapeConstructor(*ctx, *mod, builder, tapeType, ext);    
    llvm::Function *destructFn    = defineTapeDestructor(*ctx, *mod, builder, tapeType, ext);    
    llvm::Function *growTapeFn    = defineGrowTape(*ctx, *mod, builder, tapeType, ext);    
    llvm::Function *mainFn        = defineMain(p, *ctx, *mod, builder, tapeType, constructorFn, destructFn, growTapeFn, ext, writeStderrFn);
    
    return BuiltModule{std::move(ctx), std::move(mod)};
}

Externals declareExternals(llvm::Module &mod, llvm::IRBuilder<> &builder) {
    // declare ptr @malloc(i64)
    llvm::FunctionCallee mallocFn = mod.getOrInsertFunction(
        "malloc",
        llvm::FunctionType::get(builder.getPtrTy(), {builder.getInt64Ty()}, false)
    );
    
    // declare ptr @calloc(i64, i64)
    llvm::FunctionCallee callocFn = mod.getOrInsertFunction(
        "calloc",
        llvm::FunctionType::get(builder.getPtrTy(), {builder.getInt64Ty(), builder.getInt64Ty()}, false)
    );
    
    // declare ptr @realloc(ptr, i64)
    llvm::FunctionCallee reallocFn = mod.getOrInsertFunction(
        "realloc",
        llvm::FunctionType::get(builder.getPtrTy(), {builder.getPtrTy(), builder.getInt64Ty()}, false)
    );
    
    // declare void @free(ptr)
    llvm::FunctionCallee freeFn = mod.getOrInsertFunction(
        "free",
        llvm::FunctionType::get(builder.getVoidTy(), {builder.getPtrTy()}, false)
    );
    
    // declare i32 @getchar()
    llvm::FunctionCallee getcharFn = mod.getOrInsertFunction(
        "getchar",
        llvm::FunctionType::get(builder.getInt32Ty(), {}, false)
    );
    
    // declare i32 @putchar(i32) 
    llvm::FunctionCallee putcharFn = mod.getOrInsertFunction(
        "putchar",
        llvm::FunctionType::get(builder.getInt32Ty(), {builder.getInt32Ty()}, false)
    );
    
    // declare i32  @fflush(ptr)
    llvm::FunctionCallee fflushFn = mod.getOrInsertFunction(
        "fflush",
        llvm::FunctionType::get(builder.getInt32Ty(), {builder.getPtrTy()}, false)
    );
    
    // declare i64  @write(i32, ptr, i64)
    llvm::FunctionCallee writeFn = mod.getOrInsertFunction(
        "write",
        llvm::FunctionType::get(builder.getInt64Ty(), {builder.getInt32Ty(), builder.getPtrTy(), builder.getInt64Ty()}, false)
    );
    
    // declare void @abort() noreturn nounwind
    llvm::Function *abortFn = llvm::Function::Create(
        llvm::FunctionType::get(builder.getVoidTy(), {}, false),
        llvm::Function::ExternalLinkage,
        "abort",
        &mod
    );
    
    abortFn->addFnAttr(llvm::Attribute::NoReturn);
    abortFn->addFnAttr(llvm::Attribute::NoUnwind);
    return Externals{.mallocFn = mallocFn, .callocFn = callocFn, .reallocFn = reallocFn, .freeFn = freeFn, .getcharFn = getcharFn, .putcharFn = putcharFn, .fflushFn = fflushFn, .writeFn = writeFn, .abortFn = abortFn};
}

llvm::Function *defineWriteStderr(llvm::Module &mod, llvm::IRBuilder<> &builder,
                                  const Externals &ext, bool isWin) {
    llvm::Function *fn = llvm::Function::Create(
        llvm::FunctionType::get(builder.getVoidTy(),
                                {builder.getPtrTy(), builder.getInt64Ty()}, false),
        llvm::Function::InternalLinkage, "write_stderr", &mod);

    llvm::Value *msg = fn->getArg(0);
    llvm::Value *len = fn->getArg(1);
    builder.SetInsertPoint(llvm::BasicBlock::Create(mod.getContext(), "entry", fn));

    // Windows' _write takes an i32 length; POSIX write takes i64.
    llvm::Value *n = isWin ? builder.CreateTrunc(len, builder.getInt32Ty(), "n") : len;
    builder.CreateCall(ext.writeFn, {builder.getInt32(2), msg, n});
    builder.CreateRetVoid();
    return fn;
}


llvm::Function *defineTapeConstructor(llvm::LLVMContext &ctx,
                                      llvm::Module &mod,
                                      llvm::IRBuilder<> &builder,
                                      llvm::StructType *tapeType, 
                                      const Externals &ext){ 
    llvm::Function* constructTapeFn = llvm::Function::Create(
        llvm::FunctionType::get(builder.getInt32Ty(), {builder.getPtrTy()}, false),
        llvm::Function::ExternalLinkage, "construct_tape", &mod
    );
    llvm::Value* t = constructTapeFn->getArg(0);
    t->setName("t"); // ptr %t
    
    llvm::BasicBlock* entryBB = llvm::BasicBlock::Create(ctx, "entry", constructTapeFn); // entry:
    llvm::BasicBlock* allocDataBB = llvm::BasicBlock::Create(ctx, "alloc_data", constructTapeFn); // alloc_data:
    llvm::BasicBlock* freeBB = llvm::BasicBlock::Create(ctx, "free_t", constructTapeFn); // free_t:
    llvm::BasicBlock* initBB = llvm::BasicBlock::Create(ctx, "init", constructTapeFn); // init:
    llvm::BasicBlock* failBB = llvm::BasicBlock::Create(ctx, "fail", constructTapeFn); // fail:

    builder.SetInsertPoint(entryBB);
    /*
     * entry:
     *     %new = call ptr @malloc(i64 ptrtoint (ptr getelementptr (%tape, ptr null, i32 1) to i64))
     *     store ptr %new, ptr %t                    ; *t = malloc(...)
     *     %isnull = icmp eq ptr %new, null          ; if (*t == NULL)
     *     br i1 %isnull, label %fail, label %alloc_data
     */
    llvm::Value *tapeSize = llvm::ConstantExpr::getSizeOf(tapeType);
    llvm::Value *newTape = builder.CreateCall(ext.mallocFn, {tapeSize}, "new");
    builder.CreateStore(newTape, t); // stire prt %new, ptr %t
    builder.CreateCondBr(builder.CreateIsNull(newTape), failBB, allocDataBB);
    
    builder.SetInsertPoint(failBB);
    /*
     * fail:
     *    ret i32 0
     */
    builder.CreateRet(builder.getInt32(0));

    builder.SetInsertPoint(allocDataBB);
    /*
     * %d = call ptr @calloc(i64 64, i64 1)
     * %dnull = icmp eq ptr %d, null
     * br i1 %dnull, label %free_t, label %init
     */
    llvm::Value *data = builder.CreateCall(ext.callocFn, {builder.getInt64(64), builder.getInt64(1)}, "d");
    builder.CreateCondBr(builder.CreateIsNull(data), freeBB, initBB);

    builder.SetInsertPoint(freeBB);
    /*
     * free_t:
     *     %cur = load ptr, ptr %t                   ; free(*t)
     *     call void @free(ptr %cur)
     *     ret i32 0
     */
    llvm::Value *curPtr = builder.CreateLoad(builder.getPtrTy(), t, "cur");
    builder.CreateCall(ext.freeFn, {curPtr});
    builder.CreateRet(builder.getInt32(0));

    builder.SetInsertPoint(initBB);
    /*
     * init:
     *     %cur2 = load ptr, ptr %t                  ; (*t)->...
     *     store ptr %d, ptr %cur2                   ; ->tape_data (field 0)
     *     %sp = getelementptr %tape, ptr %cur2, i32 0, i32 2
     *     store i64 64, ptr %sp                     ; ->tape_size
     *     %hp = getelementptr %tape, ptr %cur2, i32 0, i32 1
     *     store i64 0, ptr %hp                      ; ->head_pos
     *     ret i32 1
     */
    
    llvm::Value *dataPtr = builder.CreateStructGEP(tapeType, newTape, 0, "ptr");
    builder.CreateStore(data, dataPtr); // why deref cur2 when newTape already points to *t
    
    // head_pos = 0
    llvm::Value *hp = builder.CreateStructGEP(tapeType, newTape, 1, "hp");
    builder.CreateStore(builder.getInt64(0), hp);
    
    // tape_size = 64
    llvm::Value *sp = builder.CreateStructGEP(tapeType, newTape, 2, "sp");
    builder.CreateStore(builder.getInt64(64), sp);
    
    builder.CreateRet(builder.getInt32(1));
    return constructTapeFn;
}

llvm::Function *defineTapeDestructor(llvm::LLVMContext &ctx,
                                     llvm::Module &mod,
                                     llvm::IRBuilder<> &builder,
                                     llvm::StructType *tapeType, 
                                     const Externals &ext){ 
    llvm::Function* destructTapeFn = llvm::Function::Create(
        llvm::FunctionType::get(builder.getInt32Ty(), {builder.getPtrTy()}, false),
        llvm::Function::ExternalLinkage, "destruct_tape", &mod
    );
    llvm::Value* t = destructTapeFn->getArg(0);
    t->setName("t"); // ptr %t
    
    llvm::BasicBlock* entryBB = llvm::BasicBlock::Create(ctx, "entry", destructTapeFn); // entry:
    llvm::BasicBlock* nullCheckBB = llvm::BasicBlock::Create(ctx, "cur_null_check", destructTapeFn); // cur_null_check: 
    llvm::BasicBlock* freeBB = llvm::BasicBlock::Create(ctx, "free_data", destructTapeFn); // free_data:
    llvm::BasicBlock* failBB = llvm::BasicBlock::Create(ctx, "fail", destructTapeFn); // fail:

    builder.SetInsertPoint(entryBB);
    /*
     * entry:
     *     %isnull_t = icmp eq ptr %t, null 
     *     br i1 %isnull_t, label %fail, label %cur_null_check
     */
    builder.CreateCondBr(builder.CreateIsNull(t), failBB, nullCheckBB);
    
    builder.SetInsertPoint(failBB);
    /*
     * fail:
     *    ret i32 0
     */
    builder.CreateRet(builder.getInt32(0));

    builder.SetInsertPoint(nullCheckBB);
    /*
     * cur_null_check:
     *     %cur = load ptr, ptr %t                             ; *t
     *     %isnull_cur = icmp eq ptr %cur, null 
     *     br i1 %isnull_cur, label %fail, label %free_data
     */
    llvm::Value *curPtr = builder.CreateLoad(builder.getPtrTy(), t, "cur");
    builder.CreateCondBr(builder.CreateIsNull(curPtr), failBB, freeBB);

    builder.SetInsertPoint(freeBB);
    /*
     * free_data:
     *     %ptr = getelementptr %tape, ptr %cur, i32 0, i32 0  ; &(*t)->tape_data
     *     %data = load ptr, ptr %ptr                          ; (*t)->tape_data
     *     call void @free(ptr %data)                          ; free((*t)->tape_data);
     *     call void @free(ptr %cur)                           ; free(*t);
     *     store ptr null, ptr %t                              ; *t = NULL;
     *     ret i32 1
     */

    llvm::Value *dataPtr = builder.CreateStructGEP(tapeType, curPtr, 0, "ptr");
    llvm::Value *data = builder.CreateLoad(builder.getPtrTy(), dataPtr);
    builder.CreateCall(ext.freeFn, {data});
    builder.CreateCall(ext.freeFn, {curPtr});
    builder.CreateStore(llvm::ConstantPointerNull::get(builder.getPtrTy()), t);
    builder.CreateRet(builder.getInt32(1));
    return destructTapeFn;
}

llvm::Function *defineGrowTape(llvm::LLVMContext &ctx,
                                     llvm::Module &mod,
                                     llvm::IRBuilder<> &builder,
                                     llvm::StructType *tapeType, 
                                     const Externals &ext){ 
    llvm::Function* growTapeFn = llvm::Function::Create(
        llvm::FunctionType::get(builder.getInt32Ty(), {builder.getPtrTy()}, false),
        llvm::Function::ExternalLinkage, "grow_tape", &mod
    );
    llvm::Value* t = growTapeFn->getArg(0);
    t->setName("t"); // ptr %t
    
    llvm::BasicBlock* entryBB = llvm::BasicBlock::Create(ctx, "entry", growTapeFn); // entry:
    llvm::BasicBlock* resizeBB = llvm::BasicBlock::Create(ctx, "resize_tape", growTapeFn); // free_data:
    llvm::BasicBlock* zeroBB = llvm::BasicBlock::Create(ctx, "zero_data", growTapeFn); // free_data:
    llvm::BasicBlock* failBB = llvm::BasicBlock::Create(ctx, "fail", growTapeFn); // fail:

    builder.SetInsertPoint(entryBB);
    /*
     * entry:
     *     %size_ptr       = getelementptr %tape, ptr %t, i32 0, i32 2     ; &(t->tape_size)
     *     %tape_size      = load i64, ptr %size_ptr                       ; t->tape_size
     *     %new_size       = shl i64 %tape_size, 1                         ; size_t new_size = t->tape_size << 1;
     *     %isless_than    = icmp ult i64  %new_size, %tape_size           ; new_size < t->tape_size
     *     br i1 %isless_than, label %fail, label %resize_data
     */
    llvm::Value *sizePtr = builder.CreateGEP(tapeType, t, {builder.getInt32(0), builder.getInt32(2)}, "size_ptr");
    llvm::Value *size = builder.CreateLoad(builder.getInt64Ty(), sizePtr, "tape_size"); 
    llvm::Value *newSize = builder.CreateShl(size, builder.getInt64(1), "new_size"); 
    llvm::Value *isLessThan = builder.CreateICmpULT(newSize, size);
    builder.CreateCondBr(isLessThan, failBB, resizeBB);
    
    builder.SetInsertPoint(failBB);
    /*
     * fail:
     *    ret i32 0
     */
    builder.CreateRet(builder.getInt32(0));

    builder.SetInsertPoint(resizeBB);
    /*
     * resize_data:
     *     ; unsigned char* tape_data = (unsigned char *)realloc(t->tape_data, new_size);
     *     
     *     %data_ptr  = getelementptr %tape, ptr %t, i32 0, i32 0          ; &t->tape_data
     *     %tape_data = load ptr, ptr %data_ptr                            ; t->tape_data
     *     %new_data  = call ptr @realloc(ptr %tape_data, i64 %new_size)   ; realloc(t->tape_data, new_size);
     *     
     *     %isnull = icmp eq ptr %new_data, null                           ; if (*t == NULL)
     *     br i1 %isnull, label %fail, label %zero_data
     */
    llvm::Value *dataPtr = builder.CreateGEP(tapeType, t, {builder.getInt32(0), builder.getInt32(0)}, "data_ptr");
    llvm::Value *data = builder.CreateLoad(builder.getPtrTy(), dataPtr, "tape_data"); 
    llvm::Value *newData = builder.CreateCall(ext.reallocFn, {data, newSize});
    builder.CreateCondBr(builder.CreateIsNull(newData), failBB, zeroBB);
    
    builder.SetInsertPoint(zeroBB);
    /*
     * zero_data:
     *     %offset_ptr = getelementptr i8, ptr %new_data, i64 %tape_size
     *     call void @llvm.memset.p0.i64(ptr %offset_ptr, i8 0, i64 %tape_size, i1 false)
     *     store ptr %new_data, ptr %data_ptr                              ; t->tape_data = new_data;
     *     store i64 %new_size, ptr %size_ptr                              ; t->tape_size = new_size;
     *     ret i32 1
     */
    llvm::Value *offsetPtr = builder.CreateGEP(builder.getInt8Ty(), newData, size, "offset_ptr");
    builder.CreateMemSet(offsetPtr, builder.getInt8(0), size, llvm::MaybeAlign(1));
    builder.CreateStore(newData, dataPtr);
    builder.CreateStore(newSize, sizePtr);
    builder.CreateRet(builder.getInt32(1));
    return growTapeFn;
}

llvm::Function *defineMain(const Program &p,
                                llvm::LLVMContext &ctx,
                                llvm::Module &mod,
                                llvm::IRBuilder<> &builder,
                                llvm::StructType *tapeType, 
                                llvm::Function *constructTapeFn, 
                                llvm::Function *destructTapeFn, 
                                llvm::Function *growTapeFn, 
                                const Externals &ext,
                                llvm::Function *writeStderrFn) {
    llvm::Function *mainFn = llvm::Function::Create(
        llvm::FunctionType::get(builder.getInt32Ty(), {}, false),
        llvm::Function::ExternalLinkage, "main", &mod
    );
    llvm::BasicBlock* entryBB = llvm::BasicBlock::Create(ctx, "entry", mainFn); // entry:
    llvm::BasicBlock* continueBB = llvm::BasicBlock::Create(ctx, "continue", mainFn); // free_data:
    llvm::BasicBlock* fallocBB = llvm::BasicBlock::Create(ctx, "failed_alloc", mainFn); // free_data:
    llvm::BasicBlock* fmovrBB = llvm::BasicBlock::Create(ctx, "failed_movr", mainFn); // free_data:
    llvm::BasicBlock* endBB = llvm::BasicBlock::Create(ctx, "end", mainFn); // fail:
    
    builder.SetInsertPoint(entryBB);
    /*
     * entry:
     *     %t_ptr      = alloca ptr
     *     store ptr null, ptr %t_ptr                          ; struct tape *t = NULL;
     *     %const_ret  = call i32 @construct_tape(ptr %t_ptr)  ; construct_tape(&t)
     *     %constructed = icmp eq i32 %const_ret, 0            ; construct_tape(&t) == 0
     *     br i1 %constructed, label %failed_alloc, label %continue
     */
    llvm::Value *tapePtr = builder.CreateAlloca(builder.getPtrTy(), nullptr, "t_ptr");
    builder.CreateStore(llvm::ConstantPointerNull::get(builder.getPtrTy()), tapePtr);
    builder.CreateCondBr(
        builder.CreateIsNull(
            builder.CreateCall(constructTapeFn, {tapePtr})
        ),
        fallocBB,
        continueBB);
    builder.SetInsertPoint(fallocBB);
    /*
     * failed_alloc:
     *     ; fprintf(stderr, "Failed to allocate tape") // we will figure out how to do it with a triple.
     *     ret i32 1
     */
    llvm::StringRef fallocMsg = "Failed to allocate tape\n";
    llvm::Value *fallocStr = builder.CreateGlobalString(fallocMsg, "err_alloc");
    builder.CreateCall(writeStderrFn, {fallocStr, builder.getInt64(fallocMsg.size())});
    builder.CreateRet(builder.getInt32(1));
    
    builder.SetInsertPoint(fmovrBB);
    /*
     * failed_movr:
     *     ;  fprintf(stderr, \"Failed to move head right!\");  // we will figure out how to do it with a triple.
     *     ret i32 1
     */
    llvm::StringRef fmovrMsg = "Failed to move head right\n";
    llvm::Value *fmovrStr = builder.CreateGlobalString(fmovrMsg, "err_alloc");
    builder.CreateCall(writeStderrFn, {fmovrStr, builder.getInt64(fmovrMsg.size())});
    builder.CreateRet(builder.getInt32(1));
    
    builder.SetInsertPoint(continueBB);
    llvm::Value *tape = builder.CreateLoad(builder.getPtrTy(), tapePtr); 
    continueBB = emit_commands(p.stmtList, fmovrBB, ctx, builder, tapeType, tape, ext, mainFn, growTapeFn);
    builder.SetInsertPoint(continueBB);
    builder.CreateBr(endBB);

    builder.SetInsertPoint(endBB);
    builder.CreateCall(destructTapeFn, {tapePtr});
    builder.CreateRet(builder.getInt32(0));
    return mainFn;
}

llvm::BasicBlock* emit_commands(const StmtList &sl,
                                    llvm::BasicBlock *fmovrBB,
                                    llvm::LLVMContext &ctx,
                                    llvm::IRBuilder<> &builder,
                                    llvm::StructType *tapeType, 
                                    llvm::Value *tape, 
                                    const Externals &ext,
                                    llvm::Function *mainFn,
                                    llvm::Function *growTapeFn) {
    const std::vector<Stmt> &list = sl.stmtList;
    llvm::BasicBlock *curBB = builder.GetInsertBlock();
    for (std::size_t i = 0; i < list.size(); i++) {
        const Stmt &s = list[i];
        if (const CmdStmt *c = std::get_if<CmdStmt>(&s)) {
            if (c->getKind() == CmdStmt::StmtKind::Inc) {
                llvm::Value *tapeData = builder.CreateLoad(builder.getPtrTy(), builder.CreateStructGEP(tapeType, tape, 0));
                llvm::Value *headPos  = builder.CreateLoad(builder.getInt64Ty(), builder.CreateStructGEP(tapeType, tape, 1));
                llvm::Value *cellPtr  = builder.CreateGEP(builder.getInt8Ty(), tapeData, headPos);
                llvm::Value *cell     = builder.CreateLoad(builder.getInt8Ty(), cellPtr);
                builder.CreateStore(builder.CreateAdd(cell, builder.getInt8(1)), cellPtr);
            }
            else if (c->getKind() == CmdStmt::StmtKind::Dec) {
                llvm::Value *tapeData = builder.CreateLoad(builder.getPtrTy(), builder.CreateStructGEP(tapeType, tape, 0));
                llvm::Value *headPos  = builder.CreateLoad(builder.getInt64Ty(), builder.CreateStructGEP(tapeType, tape, 1));
                llvm::Value *cellPtr  = builder.CreateGEP(builder.getInt8Ty(), tapeData, headPos);
                llvm::Value *cell     = builder.CreateLoad(builder.getInt8Ty(), cellPtr);
                builder.CreateStore(builder.CreateSub(cell, builder.getInt8(1)), cellPtr);
            }
            else if (c->getKind() == CmdStmt::StmtKind::In) {
                llvm::Value *tapeData = builder.CreateLoad(builder.getPtrTy(), builder.CreateStructGEP(tapeType, tape, 0));
                llvm::Value *headPos  = builder.CreateLoad(builder.getInt64Ty(), builder.CreateStructGEP(tapeType, tape, 1));
                llvm::Value *cellPtr  = builder.CreateGEP(builder.getInt8Ty(), tapeData, headPos);
                llvm::Value *cellIn  = builder.CreateTrunc(builder.CreateCall(ext.getcharFn, {}), builder.getInt8Ty());
                builder.CreateStore(cellIn, cellPtr);
            }
            else if (c->getKind() == CmdStmt::StmtKind::Out) {
                llvm::Value *tapeData = builder.CreateLoad(builder.getPtrTy(), builder.CreateStructGEP(tapeType, tape, 0));
                llvm::Value *headPos  = builder.CreateLoad(builder.getInt64Ty(), builder.CreateStructGEP(tapeType, tape, 1));
                llvm::Value *cellPtr  = builder.CreateGEP(builder.getInt8Ty(), tapeData, headPos);
                llvm::Value *cellOut  = builder.CreateZExt(builder.CreateLoad(builder.getInt8Ty(), cellPtr), builder.getInt32Ty());
                builder.CreateCall(ext.putcharFn, {cellOut});
            }
            else if (c->getKind() == CmdStmt::StmtKind::L) {
                curBB = llvm::BasicBlock::Create(ctx, "continue", mainFn); // free_data:
                llvm::BasicBlock* decBB = llvm::BasicBlock::Create(ctx, "dec", mainFn); // free_data:
                /*
                 * %head_ptr       = getelementptr %tape, ptr %t, i32 0, i32 1     ; &(t->head_pos)
                 * %head_pos       = load i64, ptr %head_ptr                       ; t->head_pos
                 * %at_left        = icmp eq i64 %head_pos, 0
                 * br i1 %at_left, label %fail, label %dec
                 */
                llvm::Value *headPtr = builder.CreateStructGEP(tapeType, tape, 1);
                llvm::Value *headPos = builder.CreateLoad(builder.getInt64Ty(), headPtr);
                builder.CreateCondBr(builder.CreateICmpEQ(headPos, builder.getInt64(0)), curBB, decBB);
                
                builder.SetInsertPoint(decBB);
                /*
                 * %new_head = sub i64 %head_pos, 1
                 * store i64 %new_head, ptr %head_ptr                              ; t->head_pos--
                 * br curBB
                 */
                builder.CreateStore(builder.CreateSub(headPos, builder.getInt64(1)), headPtr);
                builder.CreateBr(curBB);
                
                builder.SetInsertPoint(curBB);
            }
            else if (c->getKind() == CmdStmt::StmtKind::R) {
                curBB = llvm::BasicBlock::Create(ctx, "continue", mainFn); // free_data:
                llvm::BasicBlock* growBB = llvm::BasicBlock::Create(ctx, "grow", mainFn); // free_data:
                llvm::BasicBlock* incHeadBB = llvm::BasicBlock::Create(ctx, "inc_head", mainFn); // free_data:

                /*
                 * %head_ptr       = getelementptr %tape, ptr %t, i32 0, i32 1     ; &(t->head_pos)
                 * %head_pos       = load i64, ptr %head_ptr                       ; t->head_pos
                 * %size_ptr       = getelementptr %tape, ptr %t, i32 0, i32 2     ; &(t->tape_size)
                 * %tape_size      = load i64, ptr %size_ptr                       ; t->tape_size
                 * %ts_m1          = sub i64 %tape_size, 1
                 * %needs_to_grow  = icmp eq i64 %head_pos, %ts_m1
                 * br i1 %needs_to_grow, label %grow, label %inc_head
                 */
                
                llvm::Value *headPtr = builder.CreateStructGEP(tapeType, tape, 1);
                llvm::Value *headPos = builder.CreateLoad(builder.getInt64Ty(), headPtr);
                llvm::Value *sizePtr = builder.CreateStructGEP(tapeType, tape, 2);
                llvm::Value *tapeSize = builder.CreateLoad(builder.getInt64Ty(), sizePtr);
                llvm::Value *growCmp = builder.CreateICmpEQ(headPos, builder.CreateSub(tapeSize, builder.getInt64(1)));
                builder.CreateCondBr(growCmp, growBB, incHeadBB);

                builder.SetInsertPoint(growBB);
                /*
                 * %grew           = call i32 @grow_tape(ptr %t);
                 * %failed_to_grow = icmp eq i32 %grew, 0
                 * br i1 %failed_to_grow, label %fail, label %inc_head
                 */
                llvm::Value *growRet = builder.CreateCall(growTapeFn, {tape}, "grow");
                builder.CreateCondBr(builder.CreateICmpEQ(growRet, builder.getInt32(0)), fmovrBB, incHeadBB);

                builder.SetInsertPoint(incHeadBB);
                builder.CreateStore(builder.CreateAdd(headPos, builder.getInt64(1)), headPtr);
                builder.CreateBr(curBB);
                builder.SetInsertPoint(curBB);
            }
        } else if (const LoopStmt *l = std::get_if<LoopStmt>(&s)) {
            llvm::BasicBlock* loopStartBB = llvm::BasicBlock::Create(ctx, "loop_entry", mainFn); // entry:
            llvm::BasicBlock* loopContBB = llvm::BasicBlock::Create(ctx, "loop_continue", mainFn); // entry:
            llvm::BasicBlock* loopEndBB = llvm::BasicBlock::Create(ctx, "continue", mainFn); // free_data:
            builder.CreateBr(loopStartBB);
            builder.SetInsertPoint(loopStartBB);
            llvm::Value *tapeData = builder.CreateLoad(builder.getPtrTy(), builder.CreateStructGEP(tapeType, tape, 0));
            llvm::Value *headPos  = builder.CreateLoad(builder.getInt64Ty(), builder.CreateStructGEP(tapeType, tape, 1));
            llvm::Value *cellPtr  = builder.CreateGEP(builder.getInt8Ty(), tapeData, headPos);
            llvm::Value *cellVal  = builder.CreateLoad(builder.getInt8Ty(), cellPtr);
            builder.CreateCondBr(builder.CreateICmpEQ(cellVal, builder.getInt8(0)), loopEndBB, loopContBB);
            builder.SetInsertPoint(loopContBB);
            curBB = emit_commands(l->stmtList, fmovrBB, ctx, builder, tapeType,  tape,  ext, mainFn, growTapeFn);
            builder.SetInsertPoint(curBB);
            builder.CreateBr(loopStartBB);
            curBB = loopEndBB;
            builder.SetInsertPoint(curBB);
        }
    }
    return curBB;
}
