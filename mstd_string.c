global read_only U8 utf8_class[32] = {
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 2, 2, 2, 2, 3, 3, 4, 5,
};

internal UnicodeDecode utf8_decode(U8* str, U32 max) {
    UnicodeDecode result;
    U8 byte;
    U8 byte_class;
    U8 cont_byte[3];

    result.inc = 1;
    result.codepoint = U32_MAX;

    byte = str[0];
    byte_class = utf8_class[byte >> 3];

    switch (byte_class) {
    case 1: {
        result.codepoint = byte;
    } break;
    case 2: {
        if (1 < max) {
            cont_byte[0] = str[1];
            if (utf8_class[cont_byte[0] >> 3] == 0) {
                result.codepoint = (byte & 0x1f) << 6;
                result.codepoint |= (cont_byte[0] & 0x3f);
                result.inc = 2;
            }
        }
    } break;
    case 3: {
        if (2 < max) {
            cont_byte[0] = str[1];
            cont_byte[1] = str[2];
            if (utf8_class[cont_byte[0] >> 3] == 0 && utf8_class[cont_byte[1] >> 3] == 0) {
                result.codepoint = (byte & 0xf) << 12;
                result.codepoint |= ((cont_byte[0] & 0x3f) << 6);
                result.codepoint |= (cont_byte[1] & 0x3f);
                result.inc = 3;
            }
        }
    } break;
    case 4: {
        if (3 < max) {
            cont_byte[0] = str[1];
            cont_byte[1] = str[2];
            cont_byte[2] = str[3];
            if (utf8_class[cont_byte[0] >> 3] == 0 && utf8_class[cont_byte[1] >> 3] == 0 &&
                utf8_class[cont_byte[2] >> 3] == 0) {
                result.codepoint = (byte & 0x7) << 18;
                result.codepoint |= ((cont_byte[0] & 0x3f) << 12);
                result.codepoint |= ((cont_byte[1] & 0x3f) << 6);
                result.codepoint |= (cont_byte[2] & 0x3f);
                result.inc = 4;
            }
        }
    }
    }

    return result;
}

internal UnicodeDecode utf16_decode(U16* str, U32 max) {
    UnicodeDecode result;

    result.codepoint = str[0];
    result.inc = 1;

    if (max > 1 && 0xD800 <= str[0] && str[0] < 0xDC00 && 0xDC00 <= str[1] && str[1] < 0xE000) {
        result.codepoint = ((str[0] - 0xD800) << 10) | ((str[1] - 0xDC00) + 0x10000);
        result.inc = 2;
    }

    return result;
}

internal U32 utf8_encode(U8* str, U32 codepoint) {
    U32 inc = 0;

    if (codepoint <= 0x7F) {
        str[0] = (U8)codepoint;
        inc = 1;
    } else if (codepoint <= 0x7FF) {
        str[0] = (0x3 << 6) | ((codepoint >> 6) & 0x1f);
        str[1] = (1 << 7) | (codepoint & 0x3f);
        inc = 2;
    } else if (codepoint <= 0xFFFF) {
        str[0] = (0x7 << 5) | ((codepoint >> 12) & 0xf);
        str[1] = (1 << 7) | ((codepoint >> 6) & 0x3f);
        str[2] = (1 << 7) | (codepoint & 0x3f);
        inc = 3;
    } else if (codepoint <= 0x10FFFF) {
        str[0] = (0xf << 4) | ((codepoint >> 18) & 0x7);
        str[1] = (1 << 7) | ((codepoint >> 12) & 0x3f);
        str[2] = (1 << 7) | ((codepoint >> 6) & 0x3f);
        str[3] = (1 << 7) | (codepoint & 0x3f);
        inc = 4;
    } else {
        str[0] = '?';
        inc = 1;
    }

    return inc;
}

internal U32 utf16_encode(U16* str, U32 codepoint) {
    U32 inc = 1;

    if (codepoint == U32_MAX)
        str[0] = (U16)'?';
    else if (codepoint < 0x10000)
        str[0] = (U16)codepoint;
    else {
        U32 v = codepoint - 0x10000;
        str[0] = (U16)(0xD800 + (v >> 10));
        str[1] = (U16)(0xDC00 + (v & 0x3ff));
        inc = 2;
    }

    return inc;
}

internal U32 utf8_size(U32 cp) {
    if (cp <= 0x7F)
        return 1;
    if (cp <= 0x7FF)
        return 2;
    if (cp <= 0xFFFF)
        return 3;
    return 4;
}

internal U32 utf16_size(U32 cp) {
    if (cp > 0x10FFFF)
        return 0;
    if (cp >= 0xD800 && cp <= 0xDFFF)
        return 0;
    if (cp <= 0xFFFF)
        return 1;
    return 2;
}

/* -bmh: string */
internal Str8 str8_from_cstr(char* str) {
    Str8 result;
    U32 size;

    for (size = 0; str[size] != 0; size++);

    result.data         = (U8*)str;
    result.size         = size;
    result.allocation   = 0;

    return result;
}

internal Str8 str8_from_allocation(Arena* arena, U32 allocation_size) {
    Str8 result;

    result.data         = arena_push_array(arena, U8, allocation_size);
    result.size         = 0;
    result.allocation   = allocation_size;

    return result;
}

internal Str8 str8_from_fmt(Arena* arena, const char* fmt, ...) {
    Str8 result;
    va_list args;
    va_list args_copy;
    I32 length;

    result.data = 0;
    result.size = 0;
    result.allocation = 0;

    va_start(args, fmt);

    va_copy(args_copy, args);
    length = vsnprintf(NULL, 0, fmt, args_copy);
    va_end(args_copy);

    if (length > 0) {
        result.data = arena_push_array(arena, U8, (U32)length + 1);
        result.size = (U32)length;
        result.allocation = (U32)length + 1;
        vsnprintf((char*)result.data, result.allocation, fmt, args);
    }

    va_end(args);
    return result;
}

internal Str8 str8_from_str16(Arena* arena, Str16 str) {
    U16* ptr;
    U16* opl;
    U32 size;
    U32 at;
    Str8 result;
    UnicodeDecode d;
    U8* out;

    ptr = str.data;
    opl = ptr + str.size;

    for (size = 0; ptr < opl;) {
        d = utf16_decode(ptr, (U32)(opl - ptr));
        ptr += d.inc;
        size += utf8_size(d.codepoint);
    }

    out = arena_push_array(arena, U8, size);

    for (ptr = str.data, at = 0; ptr < opl;) {
        d = utf16_decode(ptr, (U32)(opl - ptr));
        ptr += d.inc;
        at += utf8_encode(out + at, d.codepoint);
    }

    result.data         = out;
    result.size         = size;
    result.allocation   = size;
    return result;
}

internal Str8 str8_from_str32(Arena* arena, Str32 str) {
    Str8 result;
    U32* opl;
    U32* ptr;
    U32 size;
    U32 at;
    U8* out;

    ptr = str.data;
    opl = ptr + str.size;

    for (size = 0; ptr < opl; ptr++) {
        size += utf8_size(*ptr);
    }

    out = arena_push_array(arena, U8, size);

    for (ptr = str.data, at = 0; ptr < opl; ptr++) {
        at += utf8_encode(out + at, *ptr);
    }

    result.data = out;
    result.size = size;
    result.allocation = size;

    return result;
}

internal Str16 str16_from_u16str(U16* str) {
    U32 size;
    Str16 result;

    for (size = 0; str[size] != 0; size++);

    result.data         = str;
    result.size         = size;
    result.allocation   = 0;

    return result;
}

internal Str16 str16_from_str8(Arena* arena, Str8 str) {
    Str16 result;
    U8* ptr;
    U8* opl;
    U16* out;
    U32 size;
    U32 at;
    UnicodeDecode d;

    ptr = str.data;
    opl = ptr + str.size;

    for (size = 0; ptr < opl;) {
        d       = utf8_decode(ptr, (U32)(opl - ptr));
        ptr     += d.inc;
        size    += utf16_size(d.codepoint);
    }

    out = arena_push_array(arena, U16, size);
    ptr = str.data;

    for (at = 0; ptr < opl;) {
        d   = utf8_decode(ptr, (U32)(opl - ptr));
        ptr += d.inc;
        at  += utf16_encode(out + at, d.codepoint);
    }

    result.data         = out;
    result.size         = size;
    result.allocation   = size;

    return result;
}

internal Str16 str16_from_allocation(Arena* arena, U32 allocation_size) {
    Str16 result;

    result.data         = arena_push_array(arena, U16, allocation_size);
    result.size         = 0;
    result.allocation   = allocation_size;

    return result;
}

internal Str32 str32_from_u32str(U32* str) {
    U32 size;
    Str32 result;

    for (size = 0; str[size] != 0; size++);

    result.data         = str;
    result.size         = size;
    result.allocation   = 0;

    return result;
}

internal Str32 str32_from_allocation(Arena* arena, U32 allocation_size) {
    Str32 result;

    result.data         = arena_push_array(arena, U32, allocation_size);
    result.size         = 0;
    result.allocation   = allocation_size;

    return result;
}

internal Str32 str32_from_str8(Arena* arena, Str8 str) {
    Str32 result;
    U8* ptr;
    U8* opl;
    U32* out;
    U32 size;
    U32 at;
    UnicodeDecode d;

    ptr = str.data;
    opl = ptr + str.size;

    for (size = 0; ptr < opl; size++) {
        d   = utf8_decode(ptr, (U32)(opl - ptr));
        ptr += d.inc;
    }

    out = arena_push_array(arena, U32, size);
    ptr = str.data;

    for (at = 0; ptr < opl; at += 1) {
        d       = utf8_decode(ptr, (U32)(opl - ptr));
        ptr     += d.inc;
        out[at] = d.codepoint;
    }

    result.data         = out;
    result.size         = size;
    result.allocation   = size;

    return result;
}

internal Str8 str8_slice(Str8 str, U32 begin, U32 end) {
    Str8 result;

    begin   = clamp_top(begin, str.size);
    end     = clamp_bottom(end, str.size);

    result.data         = str.data + begin;
    result.size         = end - begin + 1;
    result.allocation   = 0;

    return result;
}

internal Str16 str16_slice(Str16 str, U32 begin, U32 end) {
    Str16 result;

    begin   = clamp_top(begin, str.size);
    end     = clamp_bottom(end, str.size);

    result.data         = str.data + begin;
    result.size         = end - begin + 1;
    result.allocation   = 0;

    return result;
}

internal Str32 str32_slice(Str32 str, U32 begin, U32 end) {
    Str32 result;

    begin   = clamp_top(begin, str.size);
    end     = clamp_bottom(end, str.size);

    result.data         = str.data + begin;
    result.size         = end - begin + 1;
    result.allocation   = 0;

    return result;
}

internal Str8 str8_concat(Arena* arena, Str8 a, Str8 b) {
    Str8 result;

    result      = str8_from_allocation(arena, a.size + b.size);
    result.size = a.size + b.size;

    mem_copy(result.data, a.data, a.size);
    mem_copy(result.data + a.size, b.data, b.size);

    return result;
}

internal Str16 str16_concat(Arena* arena, Str16 a, Str16 b) {
    Str16 result;

    result      = str16_from_allocation(arena, a.size + b.size);
    result.size = a.size + b.size;

    mem_copy(result.data, a.data, a.size * sizeof(U16));
    mem_copy(result.data + a.size, b.data, b.size * sizeof(U16));

    return result;
}

internal Str32 str32_concat(Arena* arena, Str32 a, Str32 b) {
    Str32 result;

    result = str32_from_allocation(arena, a.size + b.size);
    result.size = a.size + b.size;

    mem_copy(result.data, a.data, a.size * sizeof(U32));
    mem_copy(result.data + a.size, b.data, b.size * sizeof(U32));

    return result;
}

internal Str8 str8_copy(Arena* arena, Str8 str) {
    Str8 result;

    result      = str8_from_allocation(arena, str.size);
    result.size = str.size;
    mem_copy(result.data, str.data, str.size);

    return result;
}

internal Str16 str16_copy(Arena* arena, Str16 str) {
    Str16 result;

    result      = str16_from_allocation(arena, str.size);
    result.size = str.size;
    mem_copy(result.data, str.data, str.size * sizeof(U16));

    return result;
}

internal Str32 str32_copy(Arena* arena, Str32 str) {
    Str32 result;

    result      = str32_from_allocation(arena, str.size);
    result.size = str.size;
    mem_copy(result.data, str.data, str.size * sizeof(U32));

    return result;
}

internal Str8 str8_copy_nt(Arena* arena, Str8 str) {
    Str8 new_str;

    new_str = str8_from_allocation(arena, str.size + 1);
    mem_copy_array(new_str.data, str.data, str.size);
    new_str.data[str.size] = 0;
    new_str.size = str.size;

    return new_str;
}

internal Str16 str16_copy_nt(Arena* arena, Str16 str) {
    Str16 new_str;

    new_str = str16_from_allocation(arena, str.size + 1);
    mem_copy_array(new_str.data, str.data, str.size);
    new_str.data[str.size] = 0;
    new_str.size = str.size;

    return new_str;
}

internal Str32 str32_copy_nt(Arena* arena, Str32 str) {
    Str32 new_str;

    new_str = str32_from_allocation(arena, str.size + 1);
    mem_copy_array(new_str.data, str.data, str.size);
    new_str.data[str.size] = 0;
    new_str.size = str.size;

    return new_str;
}

/* -bmh: str8 only functions */
internal U32 str8_match(Str8 a, Str8 b, U8 case_sensitive, U8 slash_sensitive); /* compare two Str8 strings with optional case and slash insensitivity */

internal U32 str8_match(Str8 a, Str8 b, U8 case_sensitive, U8 slash_sensitive) {
    U32 match;
    U32 i;
    U8 ca;
    U8 cb;

    match = 0;

    if (a.size == b.size) {
        if (case_sensitive && slash_sensitive)
            match = mem_match(a.data, b.data, a.size);
        else {
            match = 1;
            for (i = 0; i < a.size; i += 1) {
                ca = a.data[i];
                cb = b.data[i];

                if (!case_sensitive) {
                    ca = char_to_lower(ca);
                    cb = char_to_lower(cb);
                }

                if (!slash_sensitive) {
                    if (char_is_slash(ca))
                        ca = '/';

                    if (char_is_slash(cb))
                        cb = '/';
                }

                if (ca != cb) {
                    match = 0;
                    break;
                }
            }
        }
    }

    return match;
}

internal U32 str8_find(Str8 target, Str8 query, U32 offset, U8 case_sensitive, U8 slash_sensitive) {
    U32 result;
    U8* cursor;
    U8* stop;
    U8 c1;
    U8 c2;
    Str8 sub_str;

    result = U32_MAX;

    if (query.size > 0 && target.size >= (query.size + offset)) {
        stop = target.data + target.size - query.size + 1;

        for (cursor = target.data + offset; cursor < stop; cursor++) {
            c1 = query.data[0];
            c2 = *cursor;

            if (!case_sensitive) {
                c1 = char_to_lower(c1);
                c2 = char_to_lower(c2);
            }
            if (!slash_sensitive) {
                if (char_is_slash(c1))
                    c1 = '/';
                if (char_is_slash(c2))
                    c2 = '/';
            }

            sub_str.data = cursor;
            sub_str.size = query.size;

            if (c2 == c1 && str8_match(sub_str, query, case_sensitive, slash_sensitive)) {
                result = (U32)(cursor - target.data);
                break;
            }
        }
    }

    return result;
}

internal U32 str8_find_reverse(Str8 target, Str8 query, U32 offset, U8 case_sensitive, U8 slash_sensitive) {
    U32 result;
    U8* cursor;
    U8 c1;
    U8 c2;
    Str8 sub_str;

    result = U32_MAX;

    if (query.size > 0 && target.size >= (query.size + offset))
        for (cursor = target.data + target.size - offset - query.size; cursor >= target.data; cursor--) {

            c1 = query.data[0];
            c2 = *cursor;

            if (!case_sensitive) {
                c1 = char_to_lower(c1);
                c2 = char_to_lower(c2);
            }
            if (!slash_sensitive) {
                if (char_is_slash(c1))
                    c1 = '/';
                if (char_is_slash(c2))
                    c2 = '/';
            }

            sub_str.data = cursor;
            sub_str.size = query.size;

            if (c2 == c1 && str8_match(sub_str, query, case_sensitive, slash_sensitive)) {
                result = (U32)(cursor - target.data);
                break;
            }
        }

    return result;
}

/* -bmh: str8 push */
internal U32 str8_try_push(Str8* dest, Str8 src) {
    U32 count;

    count = 0;

    if (dest->allocation > dest->size) {
        count = clamp_top(src.size, dest->allocation - dest->size);
        mem_copy(dest->data + dest->size, src.data, count);
        dest->size += count;
    }

    return count;
}

internal U32 str8_is_integer(Str8 str) {
    U32 i, result;

    result = 1;

    for_each_index(i, str.size) {
        if (!char_is_numeric(str.data[i]))
            result = 0;
    }

    return result;
}

internal Str8 str8_from_u64(Arena* arena, U64 value, U8 base) {
    Str8 result;
    U64 tmp;
    U32 size;
    U32 at;

    size = 1;
    for (tmp = value / base; tmp != 0; tmp /= base) {
        size += 1;
    }

    result = str8_from_allocation(arena, size);

    for (at = size; at > 0; ) {
        at -= 1;
        result.data[at] = NUM_CHAR_LUT[value % base];
        value /= base;
    }

    result.size = size;

    return result;
}

internal Str8 str8_from_i64(Arena* arena, I64 value, U8 base) {
    Str8 result;
    U64 mag;
    U64 tmp;
    U32 size;
    U32 at;
    U32 is_neg;

    is_neg = 0;
    if (value < 0) {
        is_neg = 1;
        mag = (U64)(-(value + 1)) + 1;
    }
    else {
        mag = (U64)value;
    }

    size = 1 + is_neg;
    for (tmp = mag / base; tmp != 0; tmp /= base) {
        size += 1;
    }

    result = str8_from_allocation(arena, size);

    for (at = size; at > is_neg; ) {
        at -= 1;
        result.data[at] = NUM_CHAR_LUT[mag % base];
        mag /= base;
    }

    result.size = size;

    if (is_neg) {
        result.data[0] = '-';
    }

    return result;
}

internal U64 u64_from_str8(Str8 str, U8 base) {
    U32 i;
    U64 number;
    U8 entry;
    U8 digit;

    number = 0;

    for_each_index(i, str.size) {
        entry = CHAR_LUT[str.data[i]];
        digit = (U8)(entry & CHAR_DIGIT_MASK);
        if (!(entry & CHAR_TYPE_DIGIT) || digit >= base) {
            break;
        }
        number *= base;
        number += digit;
    }

    return number;
}

internal I64 i64_from_str8(Str8 str, U8 base) {
    I64 result;
    U64 mag;
    U32 is_neg;

    is_neg = 0;
    if (str.size > 0) {
        if (str.data[0] == '-') {
            is_neg = 1;
            str.data += 1;
            str.size -= 1;
        }
        else if (str.data[0] == '+') {
            str.data += 1;
            str.size -= 1;
        }
    }

    mag = u64_from_str8(str, base);
    if (is_neg) {
        result = -(I64)(mag - 1) - 1;
    }
    else {
        result = (I64)mag;
    }

    return result;
}