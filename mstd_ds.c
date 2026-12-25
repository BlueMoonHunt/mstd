internal VArray* varray_create_(U64 capacity_limit, U32 element_size, U32 element_alignment) {
    U64 reserve;
    U32 page_size;
    VArray* array;

    if (!element_alignment)
        element_alignment = 1;

    page_size   = mem_page_size();
    reserve     = align_up_pow2(align_up_pow2(sizeof(VArray), element_alignment) + capacity_limit * element_size, page_size);
    array       = mem_reserve(reserve);

    mem_commit(array, page_size);

    array->element_alignment    = element_alignment;
    array->element_size         = element_size;
    array->committed            = page_size;
    array->reserved             = reserve;
    array->size                 = 0;

    return array;
}

internal void varray_destroy(VArray* array) {
    mem_release(array, array->reserved);
}

internal void varray_reserve(VArray* array, U64 new_capacity) {
    U64 target_committed;

    target_committed = varray_header_size(array) + new_capacity * array->element_size;
    target_committed = align_up_pow2(target_committed, mem_page_size());
    target_committed = clamp_top(target_committed, array->reserved);

    if (array->committed < target_committed) {
        mem_commit((U8*)array + array->committed, target_committed - array->committed);
        array->committed = target_committed;
    }
}

internal void varray_push(VArray* array, void* elements, U64 count) {
    U8* items;
    U64 needed;

    needed = array->size + count;

    if (needed > varray_capacity(array))
        varray_reserve(array, needed);

    items = (U8*)varray_get(array, array->size);

    if (items) {
        mem_copy(items, elements, count * array->element_size);
        array->size += count;
    }
}

internal void varray_set(VArray* array, void* element, U64 index) {
    U8* item;

    item = (U8*)varray_get(array, index);

    if (item) {
        mem_copy(item, element, array->element_size);

        if (index >= array->size) {
            array->size = index + 1;
        }
    }
}

internal void* varray_get(VArray* array, U64 index) {
    void* result;

    result = 0;

    if (index < varray_capacity(array)) {
        result = (U8*)array + varray_header_size(array) + index * array->element_size;
    }

    return result;
}

internal void* varray_pop(VArray* array, U64 count) {
    void* result;

    result = 0;

    if (count && array->size) {
        array->size = array->size - clamp_top(count, array->size);
        result      = varray_get(array, array->size);
    }

    return result;
}

internal U64 varray_capacity(VArray* array) {
    return (array->committed - varray_header_size(array)) / array->element_size;
}

internal U64 varray_theoratical_capacity(VArray* array) {
    return (array->reserved - varray_header_size(array)) / array->element_size;
}

internal U64 varray_header_size(VArray* array) {
    return align_up_pow2(sizeof(VArray), array->element_alignment);
}

internal void varray_element_redefine_and_reset_(VArray* array, U32 element_size, U32 element_alignment) {
    array->size                 = 0;
    array->element_size         = element_size;
    array->element_alignment    = element_alignment;
}

/* -bmh: ring buffer */

internal RingBuffer* ring_buffer_create(Arena* arena, U64 size) {
    RingBuffer* rb;

    rb = arena_push_struct(arena, RingBuffer);
    rb->base = arena_push_array(arena, U8, size);
    rb->size = size;

    return rb;
}

internal U32 ring_buffer_try_read(RingBuffer* ring_buffer, void* data, U64 size) {
    U64 available;
    I32 result;

    available = ring_buffer->write_pos - ring_buffer->read_pos;
    result    = 0;

    if (available >= size) {
        result = 1;

        if (data) {
            ring_buffer->read_pos += mem_read_wrapped(ring_buffer->base, ring_buffer->size, ring_buffer->read_pos, data, size);
        }
    }

    return result;
}

internal U32 ring_buffer_try_write(RingBuffer* ring_buffer, void* data, U64 size) {
    U64 free_space;
    I32 result;

    free_space = ring_buffer->size - (ring_buffer->write_pos - ring_buffer->read_pos);
    result     = 0;

    if (free_space >= size) {
        result = 1;

        if (data) {
            ring_buffer->write_pos += mem_write_wrapped(ring_buffer->base, ring_buffer->size, ring_buffer->write_pos, data, size);
        }
    }

    return result;
}

internal TS_RingBuffer* ts_ring_buffer_create(Arena* arena, U64 size) {
    TS_RingBuffer* rb;

    rb = arena_push_struct(arena, TS_RingBuffer);

    rb->ring_buffer = ring_buffer_create(arena, size);
    rb->mutex       = mutex_create();
    rb->cond_var    = cond_var_create();

    return rb;
}

internal void ts_ring_buffer_destroy(TS_RingBuffer* ring_buffer) {
    mutex_destroy(ring_buffer->mutex);
    cond_var_destroy(ring_buffer->cond_var);
}

internal RingBuffer* ts_ring_buffer_open(TS_RingBuffer* rb) {
    mutex_take(rb->mutex);
    return rb->ring_buffer;
}

internal void ts_ring_buffer_close(TS_RingBuffer* rb) {
    mutex_drop(rb->mutex);
}

internal U32 ts_ring_buffer_try_read(TS_RingBuffer* rb, void* data, U64 size) {
    U32 bytes_read;

    bytes_read = ring_buffer_try_read(rb->ring_buffer, data, size);

    if (bytes_read && data) {
        cond_var_wake_all(rb->cond_var);
    }

    return bytes_read;
}

internal U32 ts_ring_buffer_try_write(TS_RingBuffer* rb, void* data, U64 size) {
    U32 bytes_written;

    bytes_written = ring_buffer_try_write(rb->ring_buffer, data, size);

    if (bytes_written && data) {
        cond_var_wake_all(rb->cond_var);
    }

    return bytes_written;
}

internal U32 ts_ring_buffer_read_or_wait(TS_RingBuffer* rb, void* data, U64 size, U64 end_us) {
    U32 done;

    for (done = 0; !done; ) {
        done = ts_ring_buffer_try_read(rb, data, size);

        if (done || time_now_us() >= end_us) {
            break;
        }

        cond_var_wait(rb->cond_var, rb->mutex, end_us);
    }

    return done;
}

internal U32 ts_ring_buffer_write_or_wait(TS_RingBuffer* rb, void* data, U64 size, U64 end_us) {
    U32 done;

    for (done = 0; !done; ) {
        done = ts_ring_buffer_try_write(rb, data, size);

        if (done || time_now_us() >= end_us) {
            break;
        }

        cond_var_wait(rb->cond_var, rb->mutex, end_us);
    }

    return done;
}