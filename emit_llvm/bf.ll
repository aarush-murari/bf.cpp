declare ptr @malloc(i64)
declare ptr @calloc(i64, i64)
declare ptr @realloc(ptr, i64)
declare void @free(ptr)
declare i32 @getchar()
declare i32 @putchar(i32)
declare i32  @fflush(ptr)
declare i64  @write(i32, ptr, i64)
declare void @abort() noreturn nounwind
declare void @llvm.memset.p0.i64(ptr nocapture writeonly, i8, i64, i1 immarg)

%tape = type {
    ptr, ; idx 0 = unsigned char*
    i64, ; idx 1 = head_pos
    i64  ; idx 2 = tape_size
}

define i32 @construct_tape(ptr %t) {
entry:
    %new = call ptr @malloc(i64 ptrtoint (ptr getelementptr (%tape, ptr null, i32 1) to i64))
    store ptr %new, ptr %t                    ; *t = malloc(...)
    %isnull = icmp eq ptr %new, null          ; if (*t == NULL)
    br i1 %isnull, label %fail, label %alloc_data
alloc_data:
    %d = call ptr @calloc(i64 64, i64 1)
    %dnull = icmp eq ptr %d, null
    br i1 %dnull, label %free_t, label %init
free_t:
    %cur = load ptr, ptr %t                   ; free(*t)
    call void @free(ptr %cur)
    ret i32 0
init:
    %cur2 = load ptr, ptr %t                  ; (*t)->...
    store ptr %d, ptr %cur2                   ; ->tape_data (field 0)
    %sp = getelementptr %tape, ptr %cur2, i32 0, i32 2
    store i64 64, ptr %sp                     ; ->tape_size
    %hp = getelementptr %tape, ptr %cur2, i32 0, i32 1
    store i64 0, ptr %hp                      ; ->head_pos
    ret i32 1
fail:
    ret i32 0
}

define i32 @destruct_tape(ptr %t) {
entry:
    %isnull_t = icmp eq ptr %t, null 
    br i1 %isnull_t, label %fail, label %cur_null_check
cur_null_check:
    %cur = load ptr, ptr %t                             ; *t
    %isnull_cur = icmp eq ptr %cur, null 
    br i1 %isnull_cur, label %fail, label %free_data
free_data:
    %ptr = getelementptr %tape, ptr %cur, i32 0, i32 0  ; &(*t)->tape_data
    %data = load ptr, ptr %ptr                          ; (*t)->tape_data
    call void @free(ptr %data)                          ; free((*t)->tape_data);
    call void @free(ptr %cur)                           ; free(*t);
    store ptr null, ptr %t                              ; *t = NULL;
    ret i32 1
fail:
    ret i32 0
}

define i32 @grow_tape(ptr %t) {                                     ; grow_tape(struct tape* t);
entry:
    %size_ptr       = getelementptr %tape, ptr %t, i32 0, i32 2     ; &(t->tape_size)
    %tape_size      = load i64, ptr %size_ptr                       ; t->tape_size
    %new_size       = shl i64 %tape_size, 1                         ; size_t new_size = t->tape_size << 1;
    %isless_than    = icmp ult i64  %new_size, %tape_size           ; new_size < t->tape_size
    br i1 %isless_than, label %fail, label %resize_data
resize_data:
    ; unsigned char* tape_data = (unsigned char *)realloc(t->tape_data, new_size);
    
    %data_ptr  = getelementptr %tape, ptr %t, i32 0, i32 0          ; &t->tape_data
    %tape_data = load ptr, ptr %data_ptr                            ; t->tape_data
    %new_data  = call ptr @realloc(ptr %tape_data, i64 %new_size)   ; realloc(t->tape_data, new_size);
    
    %isnull = icmp eq ptr %new_data, null                           ; if (*t == NULL)
    br i1 %isnull, label %fail, label %zero_data
zero_data:
    %offset_ptr = getelementptr i8, ptr %new_data, i64 %tape_size
    call void @llvm.memset.p0.i64(ptr %offset_ptr, i8 0, i64 %tape_size, i1 false)
    store ptr %new_data, ptr %data_ptr                              ; t->tape_data = new_data;
    store i64 %new_size, ptr %size_ptr                              ; t->tape_size = new_size;
    ret i32 1
fail:
    ret i32 0
}

define void @move_right(ptr %t) {                                   ; void move_right(struct tape *t)
entry:
    %head_ptr       = getelementptr %tape, ptr %t, i32 0, i32 1     ; &(t->head_pos)
    %head_pos       = load i64, ptr %head_ptr                       ; t->head_pos
    %size_ptr       = getelementptr %tape, ptr %t, i32 0, i32 2     ; &(t->tape_size)
    %tape_size      = load i64, ptr %size_ptr                       ; t->tape_size
    %ts_m1          = sub i64 %tape_size, 1
    %needs_to_grow  = icmp eq i64 %head_pos, %ts_m1
    br i1 %needs_to_grow, label %grow, label %inc_head
grow:                                                               ; if (t->head_pos == t->tape_size - 1) {
    %grew           = call i32 @grow_tape(ptr %t);
    %failed_to_grow = icmp eq i32 %grew, 0
    br i1 %failed_to_grow, label %fail, label %inc_head
inc_head:
    %new_head = add i64 %head_pos, 1
    store i64 %new_head, ptr %head_ptr                              ; t->head_pos++
    ret void
fail:
    ; print err message
    call void @llvm.trap()
    unreachable
}

define i32 @move_left(ptr %t) {                                     ; int move_left(struct tape* t)
entry:
    %head_ptr       = getelementptr %tape, ptr %t, i32 0, i32 1     ; &(t->head_pos)
    %head_pos       = load i64, ptr %head_ptr                       ; t->head_pos
    %at_left        = icmp eq i64 %head_pos, 0
    br i1 %at_left, label %fail, label %dec
dec:
    %new_head = sub i64 %head_pos, 1
    store i64 %new_head, ptr %head_ptr                              ; t->head_pos--
    ret i32 1
fail:
    ret i32 0
}

define void @in(ptr %t) { ; define void in(struct tape* t);
entry:
    %data_ptr   = getelementptr %tape, ptr %t, i32 0, i32 0         ; &t->tape_data
    %tape_data  = load ptr, ptr %data_ptr                           ; t->tape_data
    %head_ptr   = getelementptr %tape, ptr %t, i32 0, i32 1         ; &(t->head_pos)
    %head_pos   = load i64, ptr %head_ptr                           ; t->head_pos
    %cell_ptr   = getelementptr i8, ptr %tape_data, i64 %head_pos   ; &(t->head_pos)
    %in_c32     = call i32 @getchar();
    %in_c   = trunc i32 %in_c32 to i8
    store i8 %in_c, ptr %cell_ptr;
    ret void
}

define void @out(ptr %t) {                                           ; void out(struct tape* t)
entry:
    %data_ptr   = getelementptr %tape, ptr %t, i32 0, i32 0         ; &t->tape_data
    %tape_data  = load ptr, ptr %data_ptr                           ; t->tape_data
    %head_ptr   = getelementptr %tape, ptr %t, i32 0, i32 1         ; &(t->head_pos)
    %head_pos   = load i64, ptr %head_ptr                           ; t->head_pos
    %cell_ptr   = getelementptr i8, ptr %tape_data, i64 %head_pos   ; &(t->head_pos)
    %out_c      = load i8, ptr %cell_ptr     
    %out_c32    = zext i8 %out_c to i32     
    call i32 @putchar(i32 %out_c32)
    ret void;
}

define void @add(ptr %t) {
    %data_ptr   = getelementptr %tape, ptr %t, i32 0, i32 0         ; &t->tape_data
    %tape_data  = load ptr, ptr %data_ptr                           ; t->tape_data
    %head_ptr   = getelementptr %tape, ptr %t, i32 0, i32 1         ; &(t->head_pos)
    %head_pos   = load i64, ptr %head_ptr                           ; t->head_pos
    %cell_ptr   = getelementptr i8, ptr %tape_data, i64 %head_pos   ; &(t->head_pos)
    %c          = load i8, ptr %cell_ptr
    %c_inc      = add i8 %c, 1
    store i8 %c_inc, ptr %cell_ptr;
    ret void;
}

define void @sub(ptr %t) {
    %data_ptr   = getelementptr %tape, ptr %t, i32 0, i32 0         ; &t->tape_data
    %tape_data  = load ptr, ptr %data_ptr                           ; t->tape_data
    %head_ptr   = getelementptr %tape, ptr %t, i32 0, i32 1         ; &(t->head_pos)
    %head_pos   = load i64, ptr %head_ptr                           ; t->head_pos
    %cell_ptr   = getelementptr i8, ptr %tape_data, i64 %head_pos   ; &(t->head_pos)
    %c          = load i8, ptr %cell_ptr
    %c_inc      = sub i8 %c, 1
    store i8 %c_inc, ptr %cell_ptr;
    ret void;
}

define i32 @main() {
entry:
    %t_ptr      = alloca ptr
    store ptr null, ptr %t_ptr                          ; struct tape *t = NULL;
    %const_ret  = call i32 @construct_tape(ptr %t_ptr)  ; construct_tape(&t)
    %constructed = icmp eq i32 %const_ret, 0            ; construct_tape(&t) == 0
    br i1 %constructed, label %failed_alloc, label %continue
continue:
    %t = load ptr, ptr %t_ptr                           ; load tape struct to %t
    ; insert fine shitz right here
    ; what each fine shit translates to in even finer LLVM
    ; ====================================================
    ; # +
    ; call void @add(ptr %t)
    ;
    ; # -
    ; call void @sub(ptr %t)
    ;
    ; # ,
    ; call void @in(ptr %t)
    ;
    ; # .
    ; call void @out(ptr %t)
    ;
    ; # <
    ; call i32 @move_left(ptr %t)
    ;
    ; # >
    ; call void @move_right(ptr %t)
    ;
    ; loops are a holy grail and we implement them next
    ; let's do it
    ; one simple option involves pushing the pc to a stack, and after completing it popping it to  avariable.If we still need to loop, the we jump to the pc
    ; if LLVM is so limited that we can't do ts, then we need a counter keeping track of practically every loop known to humanity
    ;
    br label %end
failed_alloc:
    ; fprintf(stderr, "Failed to allocate tape") // we will figure out how to do it with a triple.
    ret i32 1
failed_movr:
    ;  fprintf(stderr, \"Failed to move head right!\");  // we will figure out how to do it with a triple.
    ret i32 1
end:
    call i32 @destruct_tape(ptr %t_ptr)
    ret i32 0
}
