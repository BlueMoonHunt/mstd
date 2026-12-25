#if defined(__clang__) || defined(__GNUC__)
    #define mem_copy_impl   __builtin_memcpy
    #define mem_set_impl    __builtin_memset
    #define mem_move_impl   __builtin_memmove
    #define mem_cmp_impl    __builtin_memcmp
#else
    #define mem_copy_impl   memcpy
    #define mem_set_impl    memset
    #define mem_move_impl   memmove
    #define mem_cmp_impl    memcmp
#endif

internal U8 mem_match(void* mem1, void* mem2, U64 size) {
    return mem_cmp_impl(mem1, mem2, size) == 0;
}

internal void mem_copy(void* dest, void* src, U64 size) {
    mem_copy_impl(dest, src, size);
}

internal void mem_set(void* dest, U8 value, U64 size) {
    mem_set_impl(dest, value, size);
}

internal void mem_move(void* dest, void* src, U64 size) {
    mem_move_impl(dest, src, size);
}

internal U64 mem_write_wrapped(U8* ring_base, U64 ring_size, U64 write_pos, U8* src, U64 src_size) {
    U64 offset;
    U64 pre_split_bytes;
    U64 post_split_bytes;

    offset              = write_pos % ring_size;
    pre_split_bytes     = clamp_top(src_size, ring_size - offset);
    post_split_bytes    = ring_size - pre_split_bytes;

    mem_copy_array(ring_base + offset,  src,                    pre_split_bytes);
    mem_copy_array(ring_base,           src + pre_split_bytes,  post_split_bytes);

    return src_size;
}

internal U64 mem_read_wrapped(U8* ring_base, U64 ring_size, U64 read_pos, U8* dest, U64 dest_size) {
    U64 offset;
    U64 pre_split_bytes;
    U64 post_split_bytes;

    offset           = read_pos % ring_size;
    pre_split_bytes  = clamp_top(dest_size, ring_size - offset);
    post_split_bytes = dest_size - pre_split_bytes;

    mem_copy_array(dest,                   ring_base + offset, pre_split_bytes);
    mem_copy_array(dest + pre_split_bytes, ring_base,          post_split_bytes);

    return dest_size;
}

/* -bmh: Arena functions */
internal Arena* arena_alloc_(ArenaAllocParams* params) {
    Arena* arena;
    U32 align;
    U32 page_size;
    U32 reserve_size;
    U32 commit_size;

    page_size       = mem_page_size();
    reserve_size    = align_up_pow2(params->reserve_size, page_size);
    commit_size     = align_up_pow2(ARENA_HEADER_SIZE + params->commit_size, page_size);
    arena           = mem_reserve(reserve_size);

    mem_commit(arena, commit_size);
    mem_zero_array(arena, 1);
    arena->reserved     = reserve_size;
    arena->committed    = commit_size;
    arena->cursor       = ARENA_HEADER_SIZE;
    arena->flags        = params->flags;

    return arena;
}

internal void arena_release(Arena *arena) {
    mem_release(arena, arena->reserved);
}

internal void* arena_push(Arena* arena, U64 size, U64 align) {
    U64 begin;
    U64 end;
    U32 page_size;
    U64 commit_target;
    U8* commit_ptr;

    begin           = align_up_pow2(arena->cursor, align);
    end             = begin + size;
    arena->cursor   = end;
    page_size       = mem_page_size();

    if (end > arena->committed && end <= arena->reserved) {
        commit_target   = align_up_pow2(end, page_size);
        commit_ptr      = (U8*)arena + arena->committed;

        mem_commit(commit_ptr, commit_target - arena->committed);
        arena->committed = commit_target;
    }

    return (U8*)arena + begin;
}

internal void arena_reset(Arena *arena) {
    arena->cursor = ARENA_HEADER_SIZE;
    arena->temp_head = 0;
}

internal void arena_temp_push(Arena *arena) {
    ArenaTemp* node;
    U64 cursor;

    cursor = arena->cursor;
    node = arena_push_struct(arena, ArenaTemp);
    node->cursor = cursor;

    sll_stack_push(arena->temp_head, node);
}

internal void arena_temp_pop(Arena *arena) {
    arena->cursor = arena->temp_head->cursor;
    sll_stack_pop(arena->temp_head);
}

internal void arena_temp_pop_all(Arena* arena) {
    arena->cursor       = arena->temp_head->cursor;
    arena->temp_head    = 0;
}