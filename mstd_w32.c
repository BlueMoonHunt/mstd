/* -bmh: win32 thread entity type */
typedef U8 W32_ThreadEntityType;

enum {
    W32_THREAD_ENTITY_TYPE_UNKNOWN,
    W32_THREAD_ENTITY_TYPE_THREAD,
    W32_THREAD_ENTITY_TYPE_MUTEX,
    W32_THREAD_ENTITY_TYPE_RWMUTEX,
    W32_THREAD_ENTITY_TYPE_COND_VAR,
    W32_THREAD_ENTITY_TYPE_BARRIER,
};

typedef struct W32_ThreadEntity W32_ThreadEntity;
struct W32_ThreadEntity {
    W32_ThreadEntity* next;
    W32_ThreadEntityType type;
    union {
        struct
        {
            ThreadEntryFunction* func;
            void* data;
            HANDLE handle;
            DWORD id;
        } thread;
        CRITICAL_SECTION mutex;
        SRWLOCK rw_mutex;
        CONDITION_VARIABLE cond_var;
        SYNCHRONIZATION_BARRIER synchronization_barrier;
    };
};

#define WIN32_TO_UNIX_EPOCH_TICKS 116444736000000000ULL

global DWORD w32_page_size;
global DWORD w32_allocation_granularity;
global DWORD w32_process_id;
global U64 w32_microsecond_resolution;
global Str8 w32_cwd_path;
global Str8 w32_bin_path;
global CRITICAL_SECTION w32_thread_entity_mutex;
global W32_ThreadEntity* w32_thread_entity_head;
global W32_ThreadEntity* w32_thread_entity_free;
global Arena* w32_internal_arena;
global thread_var HANDLE w32_thread_timer;

internal Arena* w32_arena(void) {
    if (!w32_internal_arena) {
        w32_internal_arena = arena_alloc();
    }
    return w32_internal_arena;
}

internal U32 mem_page_size(void) {
    SYSTEM_INFO info;

    if (!w32_page_size) {
        GetSystemInfo(&info);
        w32_page_size              = info.dwPageSize;
        w32_allocation_granularity = info.dwAllocationGranularity;
    }
    return (U32)w32_page_size;
}

internal U32 mem_allocation_granularity(void) {
    SYSTEM_INFO info;

    if (!w32_allocation_granularity) {
        GetSystemInfo(&info);
        w32_page_size              = info.dwPageSize;
        w32_allocation_granularity = info.dwAllocationGranularity;
    }
    return (U32)w32_allocation_granularity;
}

internal U64 microsecond_resolution(void) {
    LARGE_INTEGER resolution;

    if (!w32_microsecond_resolution) {
        w32_microsecond_resolution = 1;
        if (QueryPerformanceFrequency(&resolution)) {
            w32_microsecond_resolution = (U64)resolution.QuadPart;
        }
    }
    return w32_microsecond_resolution;
}

internal Str8 env_var(Arena* arena, Str8 name) {
    U16 buf[4096];
    Str8 result;
    Str8 value;
    Str16 name16;

    arena_temp_push(w32_arena());
    name16 = str16_from_str8(w32_arena(), name);

    GetEnvironmentVariableW(str16_copy(w32_arena(), name16).data, buf, sizeof buf / sizeof(U16));

    value   = str8_from_str16(w32_arena(), str16_from_u16str(buf));
    result  = str8_copy_nt(arena, value);

    arena_temp_pop(w32_arena());

    return result;
}

internal Str8 file_path_cwd(void) {
    Arena* temp;
    Str16 cwd_path;
    U32 char_count;

    if (!w32_cwd_path.data) {
        char_count = (U32)GetCurrentDirectoryW(0, 0);
        if (char_count) {
            temp                         = arena_alloc();
            cwd_path                     = str16_from_allocation(temp, char_count - 1);
            cwd_path.size                = (U64)GetCurrentDirectoryW((DWORD)char_count, cwd_path.data);
            cwd_path.data[cwd_path.size] = 0;
            w32_cwd_path                 = str8_from_str16(w32_arena(), cwd_path);
            arena_release(temp);
        }
    }
    return w32_cwd_path;
}

internal Str8 file_path_bin(void) {
    Arena* temp;
    Str16 bin_path;
    U32 buffer_size;

    if (!w32_bin_path.data) {
        temp                         = arena_alloc();
        buffer_size                  = KB(32);
        bin_path                     = str16_from_allocation(temp, buffer_size - 1);
        bin_path.size                = (U64)GetModuleFileNameW(0, bin_path.data, (DWORD)buffer_size);
        bin_path.data[bin_path.size] = 0;
        w32_bin_path                 = str8_from_str16(w32_arena(), bin_path);
        arena_release(temp);
    }
    return w32_bin_path;
}

internal void* mem_reserve(U64 size) {
    return VirtualAlloc(0, size, MEM_RESERVE, PAGE_READWRITE);
}

internal void mem_commit(void* mem, U64 size) {
    VirtualAlloc(mem, size, MEM_COMMIT, PAGE_READWRITE);
}

internal void mem_decommit(void* mem, U64 size) {
    VirtualFree(mem, size, MEM_DECOMMIT);
}

internal void mem_release(void* mem, U64 size) {
    (void)size;
    VirtualFree(mem, size, MEM_RELEASE);
}

/* -bmh: Dynamic Lib loader */
internal Handle lib_load(Str8 lib_name) {
    Handle handle;
    Str16 name16;

    arena_temp_push(w32_arena());
    name16          = str16_copy_nt(w32_arena(), str16_from_str8(w32_arena(), lib_name));
    handle.val[0]   = (U64)LoadLibraryW((LPWSTR)name16.data);
    arena_temp_pop(w32_arena());

    return handle;
}

internal void* lib_symbol_get(Handle lib, Str8 symbol_name) {
    return (void *)GetProcAddress((HMODULE)lib.val[0], (LPCSTR)symbol_name.data);
}

internal void lib_unload(Handle lib) {
    FreeLibrary((HMODULE)lib.val[0]);
}

/* -bmh: time */
internal U32 w32_sleep_ms_from_end_us(U64 end_us);

internal U64 ticks_now(void) {
    LARGE_INTEGER counter;
    U64 result;

    result = 0;

    if (QueryPerformanceCounter(&counter)) {
        result = (U64)counter.QuadPart;
    }

    return result;
}

internal U64 ticks_now_unix(void) {
    FILETIME ft;
    U64 ticks;

    GetSystemTimePreciseAsFileTime(&ft);
    ticks = ((U64)ft.dwHighDateTime << 32) | (U64)ft.dwLowDateTime;

    return ticks - WIN32_TO_UNIX_EPOCH_TICKS;
}

internal U32 w32_sleep_ms_from_end_us(U64 end_us) {
    U32 begin_us;
    U32 sleep_ms;

    sleep_ms = 0;

    if (end_us == U64_MAX) {
        sleep_ms = INFINITE;
    }
    else {
        begin_us = time_now_us();
        if (begin_us < end_us) {
            sleep_ms = (U32)((end_us - begin_us + 999)/1000);
        }
    }

    return sleep_ms;
}

/* -bmh: File */
internal void w32_file_access_flags_parse(FileAccessFlag flags, DWORD* access_flags, DWORD* share_mode, DWORD* creation_flags);

internal U32 file_delete(Str8 path) {
    U32 i;
    U32 sleep_us;
    U32 result;
    Str16 path_16;
    DWORD err;

    result      = 0;
    sleep_us    = 100;

    arena_temp_push(w32_arena());
    path_16 = str16_copy_nt(w32_arena(), str16_from_str8(w32_arena(), path));

    for_each_index(i, FILE_MAX_RETRIES) {
        if (DeleteFileW(path_16.data)) {
            result = 1;
            break;
        }

        err = GetLastError();
        if (err != ERROR_SHARING_VIOLATION && err != ERROR_LOCK_VIOLATION) {
            break;
        }

        thread_sleep(sleep_us);
        sleep_us *= 2;
    }

    arena_temp_pop(w32_arena());

    return result;
}

internal U32 file_copy(Str8 src, Str8 dest) {
    U32 i;
    U32 sleep_us;
    U32 result;
    Str16 src_16;
    Str16 dest_16;
    DWORD err;

    result      = 0;
    sleep_us    = 500;

    arena_temp_push(w32_arena());
    src_16  = str16_copy_nt(w32_arena(), str16_from_str8(w32_arena(), src));
    dest_16 = str16_copy_nt(w32_arena(), str16_from_str8(w32_arena(), dest));

    for_each_index(i, FILE_MAX_RETRIES) {
        if (CopyFileW(src_16.data, dest_16.data, 0)) {
            result = 1;
            break;
        }

        err = GetLastError();
        if (err != ERROR_SHARING_VIOLATION && err != ERROR_LOCK_VIOLATION) {
            break;
        }

        thread_sleep(sleep_us);
        sleep_us *= 2;
    }

    arena_temp_pop(w32_arena());

    return result;
}

internal U32 file_move(Str8 src, Str8 dest) {
    U32 i;
    U32 sleep_us;
    U32 result;
    Str16 src_16;
    Str16 dest_16;
    DWORD err;

    result      = 0;
    sleep_us    = 500;

    arena_temp_push(w32_arena());
    src_16  = str16_copy_nt(w32_arena(), str16_from_str8(w32_arena(), src));
    dest_16 = str16_copy_nt(w32_arena(), str16_from_str8(w32_arena(), dest));

    for_each_index(i, FILE_MAX_RETRIES) {
        if (MoveFileExW(src_16.data, dest_16.data, MOVEFILE_REPLACE_EXISTING | MOVEFILE_COPY_ALLOWED)) {
            result = 1;
            break;
        }

        err = GetLastError();
        if (err != ERROR_SHARING_VIOLATION && err != ERROR_LOCK_VIOLATION) {
            break;
        }

        thread_sleep(sleep_us);
        sleep_us *= 2;
    }

    arena_temp_pop(w32_arena());

    return result;
}

internal U32 file_exists(Str8 path) {
    U32 result;
    Str16 path_16;
    DWORD attrs;

    arena_temp_push(w32_arena());
    path_16 = str16_copy_nt(w32_arena(), str16_from_str8(w32_arena(), path));
    attrs   = GetFileAttributesW(path_16.data);
    result  = (attrs != INVALID_FILE_ATTRIBUTES && !(attrs & FILE_ATTRIBUTE_DIRECTORY)) ? 1 : 0;
    arena_temp_pop(w32_arena());

    return result;
}

internal U32 file_directory_exists(Str8 path) {
    U32 result;
    Str16 path_16;
    DWORD attrs;

    arena_temp_push(w32_arena());
    path_16 = str16_copy_nt(w32_arena(), str16_from_str8(w32_arena(), path));
    attrs   = GetFileAttributesW(path_16.data);
    result  = (attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_DIRECTORY)) ? 1 : 0;
    arena_temp_pop(w32_arena());

    return result;
}

internal void w32_file_access_flags_parse(FileAccessFlag flags, DWORD* access_flags, DWORD* share_mode, DWORD* creation_flags) {
    DWORD access;
    DWORD creation;
    DWORD share;

    access   = 0;
    share    = 0;
    creation = OPEN_EXISTING;

    if (flags & FILE_ACCESS_FLAG_READ)        { access |= GENERIC_READ; }
    if (flags & FILE_ACCESS_FLAG_SHARE_READ)  { share  |= FILE_SHARE_READ; }
    if (flags & FILE_ACCESS_FLAG_EXECUTE)     { access |= GENERIC_EXECUTE; }
    if (flags & FILE_ACCESS_FLAG_SHARE_WRITE) { share  |= FILE_SHARE_WRITE | FILE_SHARE_DELETE; }

    if (flags & FILE_ACCESS_FLAG_APPEND) {
        access  |= (FILE_GENERIC_WRITE & ~FILE_WRITE_DATA);
        creation = OPEN_ALWAYS;
    }
    else if (flags & FILE_ACCESS_FLAG_WRITE) {
        access |= GENERIC_WRITE;
        if (flags & FILE_ACCESS_FLAG_CREATE_ALWAYS) {
            creation = CREATE_ALWAYS;
        }
        else if (flags & FILE_ACCESS_FLAG_OPEN_ALWAYS) {
            creation = OPEN_ALWAYS;
        }
        else if (flags & FILE_ACCESS_FLAG_OPEN_EXISTING) {
            creation = OPEN_EXISTING;
        }
        else if (flags & FILE_ACCESS_FLAG_READ) {
            creation = OPEN_ALWAYS;
        }
        else {
            creation = CREATE_ALWAYS;
        }
    }

    *access_flags   = access;
    *share_mode     = share;
    *creation_flags = creation;
}

internal Handle file_open(Str8 name, FileAccessFlag flags) {
    SECURITY_ATTRIBUTES sa;
    Handle result;
    Str16 path_16;
    DWORD access_flags;
    DWORD share_mode;
    DWORD creation_flag;
    HANDLE file;

    arena_temp_push(w32_arena());
    result.val[0]   = 0;
    path_16         = str16_copy_nt(w32_arena(), str16_from_str8(w32_arena(), name));

    w32_file_access_flags_parse(flags, &access_flags, &share_mode, &creation_flag);

    if (flags & FILE_ACCESS_FLAG_INHERIT_HANDLE) {
        sa.nLength              = sizeof sa;
        sa.bInheritHandle       = 1;
        sa.lpSecurityDescriptor = 0;

        file = CreateFileW((WCHAR*)path_16.data, access_flags, share_mode, &sa, creation_flag, FILE_ATTRIBUTE_NORMAL, 0);
    }
    else {
        file = CreateFileW((WCHAR*)path_16.data, access_flags, share_mode, 0, creation_flag, FILE_ATTRIBUTE_NORMAL, 0);
    }

    if (file != INVALID_HANDLE_VALUE)
        result.val[0] = (U64)file;

    arena_temp_pop(w32_arena());

    return result;
}

internal void file_close(Handle handle) {
    CloseHandle((HANDLE)handle.val[0]);
}

internal Str8 file_read(Arena *arena, Handle handle, U64 size, U64 offset) {
    U32 to_read;
    DWORD actual_read;
    U64 remaining;
    U64 total_read_size;
    U64 _size;
    U64 total_to_read;
    Str8 str;
    OVERLAPPED overlapped;
    U8 *out;

    total_read_size = 0;
    str.data = 0;
    str.size = 0;
    _size = 0;

    if (GetFileSizeEx((HANDLE)handle.val[0], (LARGE_INTEGER*)&_size)) {
        total_to_read   = clamp_top(size, _size);
        out             = arena_push_array(arena, U8, total_to_read + 1);

        for (; total_read_size < total_to_read;) {
            remaining   = total_to_read - total_read_size;
            to_read     = (U32)clamp_top(remaining, U32_MAX);
            actual_read = 0;

            mem_zero(&overlapped, sizeof overlapped);
            overlapped.Offset       = (U32)(offset & U32_MAX);
            overlapped.OffsetHigh   = (U32)(offset >> 32);

            if (ReadFile((HANDLE)handle.val[0], out + total_read_size, to_read, &actual_read, &overlapped)) {
                offset += actual_read;
                total_read_size += actual_read;
                if (actual_read < to_read) {
                    break;
                }
            } else {
                break;
            }
        }
        out[total_read_size] = 0;

        str.size = total_read_size;
        str.data = out;
    }

    return str;
}

internal void file_write(Handle handle, void *data, U64 size, U64 offset) {
    U32 to_write;
    DWORD actual_write;
    U64 total_written;
    U64 remaining;
    OVERLAPPED overlapped;

    for (total_written = 0;;) {
        remaining = size - total_written;
        if (!remaining)
            break;

        to_write = (U32)clamp_top(remaining, U32_MAX);
        actual_write = 0;

        mem_zero(&overlapped, sizeof overlapped);
        overlapped.Offset = (U32)(offset & U32_MAX);
        overlapped.OffsetHigh = (U32)(offset >> 32);

        if (!WriteFile((HANDLE)handle.val[0], (U8*)data + total_written, to_write, &actual_write, &overlapped)) {
            break;
        }
        total_written += actual_write;
        offset += actual_write;
    }
}

internal U64 file_size_get(Handle file) {
    LARGE_INTEGER size;
    HANDLE handle;

    handle = (HANDLE)file.val[0];

    if (!GetFileSizeEx(handle, &size))
        return 0;

    return (U64)size.QuadPart;
}

internal Handle file_stdin_get(void) {
  Handle result;
  HANDLE w32_handle;

  w32_handle    = GetStdHandle(STD_INPUT_HANDLE);
  result.val[0] = 0;

  if (w32_handle != INVALID_HANDLE_VALUE)
    result.val[0] = (U64)w32_handle;

  return result;
}

internal U32 file_stdin_set(Handle handle) {
  U32    result;
  HANDLE w32_handle;

  w32_handle = (HANDLE)handle.val[0];
  result     = 0;

  if (w32_handle != INVALID_HANDLE_VALUE) {
    if (SetStdHandle(STD_INPUT_HANDLE, w32_handle))
      result = 1;
  }

  return result;
}

internal Handle file_stdout_get(void) {
  Handle result;
  HANDLE w32_handle;

  w32_handle    = GetStdHandle(STD_OUTPUT_HANDLE);
  result.val[0] = 0;

  if (w32_handle != INVALID_HANDLE_VALUE)
    result.val[0] = (U64)w32_handle;

  return result;
}

internal U32 file_stdout_set(Handle handle) {
  U32    result;
  HANDLE w32_handle;

  w32_handle = (HANDLE)handle.val[0];
  result     = 0;

  if (w32_handle != INVALID_HANDLE_VALUE) {
    if (SetStdHandle(STD_OUTPUT_HANDLE, w32_handle))
      result = 1;
  }

  return result;
}

internal Handle file_stderr_get(void) {
  Handle result;
  HANDLE w32_handle;

  w32_handle    = GetStdHandle(STD_ERROR_HANDLE);
  result.val[0] = 0;

  if (w32_handle != INVALID_HANDLE_VALUE)
    result.val[0] = (U64)w32_handle;

  return result;
}

internal U32 file_stderr_set(Handle handle) {
  U32    result;
  HANDLE w32_handle;

  w32_handle = (HANDLE)handle.val[0];
  result     = 0;

  if (w32_handle != INVALID_HANDLE_VALUE) {
    if (SetStdHandle(STD_ERROR_HANDLE, w32_handle))
      result = 1;
  }

  return result;
}

/* -bmh: File Watcher */
#define W32_FILE_WATCHER_NOTIFICATION_BUFFER_SIZE KB(8)

typedef struct W32_FileWatcher W32_FileWatcher;
struct W32_FileWatcher {
    HANDLE dir_handle;
    HANDLE iocp;
    U8 notification_buffer[W32_FILE_WATCHER_NOTIFICATION_BUFFER_SIZE];
    OVERLAPPED overlapped;
    U32 scan_sub_directories;
};

internal Handle file_watcher_create(Arena* arena, Str8 path, U32 watch_sub_directory) {
    Handle watcher = {0};
    Str16 path_16;
    HANDLE dir;
    W32_FileWatcher* w32_watcher;
    DWORD access;
    DWORD share_mode;
    DWORD attributes;

    arena_temp_push(w32_arena());
    path_16    = str16_copy_nt(w32_arena(), str16_from_str8(w32_arena(), path));
    access     = FILE_LIST_DIRECTORY;
    share_mode = FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE;
    attributes = FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OVERLAPPED;

    dir = CreateFileW((LPCWSTR)path_16.data, access, share_mode, 0, OPEN_EXISTING, attributes, 0);

    if (dir != INVALID_HANDLE_VALUE) {
        w32_watcher = arena_push_struct(arena, W32_FileWatcher);

        w32_watcher->dir_handle           = dir;
        w32_watcher->scan_sub_directories = watch_sub_directory;
        w32_watcher->iocp                 = CreateIoCompletionPort(dir, 0, 0, 1);

        mem_zero(&w32_watcher->overlapped, sizeof(OVERLAPPED));
        ReadDirectoryChangesW(dir, w32_watcher->notification_buffer, sizeof(w32_watcher->notification_buffer),
            watch_sub_directory, FILE_NOTIFY_CHANGE_LAST_WRITE | FILE_NOTIFY_CHANGE_FILE_NAME | FILE_NOTIFY_CHANGE_DIR_NAME,
            0, &w32_watcher->overlapped, 0);

        watcher.val[0] = (U64)w32_watcher;
    }

    arena_temp_pop(w32_arena());
    return watcher;
}

internal void file_watcher_poll_events(Arena* arena, Handle watcher, FileEvents* events, U32 timeout_ms) {
    FILE_NOTIFY_INFORMATION* notify;
    W32_FileWatcher* w32_watcher;
    OVERLAPPED* overlapped;
    DWORD byte;
    U32 count;
    U32 index;
    U64 key;
    Str16 event_file;

    count       = 0;
    index       = 0;
    w32_watcher = (W32_FileWatcher*)watcher.val[0];

    if (!w32_watcher) return;

    mem_zero(events, sizeof(*events));

    if (GetQueuedCompletionStatus(w32_watcher->iocp, &byte, &key, &overlapped, (DWORD)timeout_ms) &&
        overlapped == &w32_watcher->overlapped) {

        if (byte > 0) {
            notify = (FILE_NOTIFY_INFORMATION*)w32_watcher->notification_buffer;

            for (count = 0; notify != 0; ) {
                count++;
                if (notify->NextEntryOffset == 0) break;
                notify = (FILE_NOTIFY_INFORMATION*)((U8*)notify + notify->NextEntryOffset);
            }

            events->count      = count;
            events->file_array = arena_push_array(arena, Str8, count);
            events->type_array = arena_push_array(arena, FileEventType, count);

            notify = (FILE_NOTIFY_INFORMATION*)w32_watcher->notification_buffer;

            for_each_index(index, count) {
                event_file.data = notify->FileName;
                event_file.size = notify->FileNameLength / sizeof(U16);

                events->file_array[index] = str8_from_str16(arena, event_file);

                switch (notify->Action) {
                    case FILE_ACTION_ADDED:
                    case FILE_ACTION_RENAMED_NEW_NAME: {
                        events->type_array[index] = FILE_EVENT_TYPE_ADDED;
                    } break;

                    case FILE_ACTION_REMOVED:
                    case FILE_ACTION_RENAMED_OLD_NAME: {
                        events->type_array[index] = FILE_EVENT_TYPE_DELETED;
                    } break;

                    case FILE_ACTION_MODIFIED: {
                        events->type_array[index] = FILE_EVENT_TYPE_MODIFIED;
                    } break;

                    default: {
                        events->type_array[index] = FILE_EVENT_TYPE_NULL;
                    } break;
                }

                if (notify->NextEntryOffset == 0) break;
                notify = (FILE_NOTIFY_INFORMATION*)((U8*)notify + notify->NextEntryOffset);
            }
        }

        mem_zero(&w32_watcher->overlapped, sizeof overlapped);
        ReadDirectoryChangesW(w32_watcher->dir_handle, w32_watcher->notification_buffer, sizeof(w32_watcher->notification_buffer),
            w32_watcher->scan_sub_directories, FILE_NOTIFY_CHANGE_LAST_WRITE | FILE_NOTIFY_CHANGE_FILE_NAME | FILE_NOTIFY_CHANGE_DIR_NAME,
            0, &w32_watcher->overlapped, 0);
    }
}

internal void file_watcher_destroy(Handle watcher) {
    W32_FileWatcher* w32_watcher = (W32_FileWatcher*)watcher.val[0];
    CancelIoEx(w32_watcher->dir_handle, &w32_watcher->overlapped);
    CloseHandle(w32_watcher->dir_handle);
    CloseHandle(w32_watcher->iocp);
}

/* -bmh: process */
internal U32 process_id(void) {
    if (!w32_process_id) {
        w32_process_id = GetCurrentProcessId();
    }
    return (U32)w32_process_id;
}

internal U32 process_create_(ProcessCreateParams* params) {
    PROCESS_INFORMATION pi;
    STARTUPINFOW si;
    DWORD flags;
    Str16 cmd;

    mem_zero(&pi, sizeof pi);
    mem_zero(&si, sizeof si);
    si.cb           = sizeof si;
    si.dwFlags      = 0;
    flags           = CREATE_UNICODE_ENVIRONMENT;

    switch (params->priority) {
        case PROCESS_PRIORITY_NORMAL:   { flags |= NORMAL_PRIORITY_CLASS; } break;
        case PROCESS_PRIORITY_IDLE:     { flags |= IDLE_PRIORITY_CLASS; } break;
        case PROCESS_PRIORITY_HIGH:     { flags |= HIGH_PRIORITY_CLASS; } break;
        case PROCESS_PRIORITY_REALTIME: { flags |= REALTIME_PRIORITY_CLASS; } break;
    }

    arena_temp_push(w32_arena());

    cmd = str16_from_str8(w32_arena(), str8_concat(w32_arena(), params->cmd_header, params->cmd_line));
    cmd = str16_copy_nt(w32_arena(), cmd);

    if (params->run_detached) {
        flags |= CREATE_NEW_PROCESS_GROUP;
    } else {
        si.dwFlags      |= STARTF_USESTDHANDLES;
        si.hStdInput    = (params->stdin_handle.val[0]) ? (HANDLE)params->stdin_handle.val[0] : INVALID_HANDLE_VALUE;
        si.hStdOutput   = (params->stdout_handle.val[0]) ? (HANDLE)params->stdout_handle.val[0] : INVALID_HANDLE_VALUE;
        si.hStdError    = (params->stderr_handle.val[0]) ? (HANDLE)params->stderr_handle.val[0] : INVALID_HANDLE_VALUE;
    }

    if (params->hidden) {
        si.dwFlags      |= STARTF_USESHOWWINDOW;
        si.wShowWindow  = SW_HIDE;
        flags           |= CREATE_NO_WINDOW;
    }
    else if (params->run_detached) {
        flags |= CREATE_NEW_CONSOLE;
    }

    CreateProcessW(0, cmd.data, 0, 0, !params->run_detached, flags, 0, 0, &si, &pi);

    if (params->wait || !params->run_detached)
        WaitForSingleObject(pi.hProcess, INFINITE);

    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);

    arena_temp_pop(w32_arena());

    return pi.dwProcessId;
}

/* -bmh: thread entity */
internal W32_ThreadEntity*  w32_thread_entity_alloc(W32_ThreadEntityType type);
internal void               w32_thread_entity_release(W32_ThreadEntity* entity);

internal W32_ThreadEntity* w32_thread_entity_alloc(W32_ThreadEntityType type) {
    W32_ThreadEntity* entity;
    U32 i;

    EnterCriticalSection(&w32_thread_entity_mutex);

    entity = w32_thread_entity_head;

    if (entity)
        sll_stack_pop(w32_thread_entity_head);
    else
        entity = arena_push_struct(w32_arena(), W32_ThreadEntity);

    mem_zero_array(entity, 1);
    entity->type = type;
    LeaveCriticalSection(&w32_thread_entity_mutex);

    return entity;
}

internal void w32_thread_entity_release(W32_ThreadEntity* entity) {
    entity->type = W32_THREAD_ENTITY_TYPE_UNKNOWN;
    EnterCriticalSection(&w32_thread_entity_mutex);
    sll_stack_push(w32_thread_entity_head, entity);
    LeaveCriticalSection(&w32_thread_entity_mutex);
}

/* -bmh: thread */

internal DWORD w32_thread_entrypoint(void* ptr) {
    W32_ThreadEntity* entity;

    entity = (W32_ThreadEntity*)ptr;
    thread_entrypoint(entity->thread.func, entity->thread.data);

    return 0;
}

internal Handle thread_create(ThreadEntryFunction* func, void* data) {
    W32_ThreadEntity* entity;
    Handle thread;

    entity = w32_thread_entity_alloc(W32_THREAD_ENTITY_TYPE_THREAD);

    entity->thread.func     = func;
    entity->thread.data     = data;
    entity->thread.handle   = CreateThread(0, 0, w32_thread_entrypoint, entity, 0, &entity->thread.id);

    thread.val[0] = (U64)entity;

    return thread;
}

internal U32 thread_join(Handle thread, U64 end_us) {
    W32_ThreadEntity* entity;
    U32 sleep_ms;
    U32 wait;

    entity  = (W32_ThreadEntity*)thread.val[0];
    wait    = WAIT_OBJECT_0;

    if (entity) {
        sleep_ms    = w32_sleep_ms_from_end_us(end_us);
        wait        = WaitForSingleObject(entity->thread.handle, sleep_ms);

        CloseHandle(entity->thread.handle);
        w32_thread_entity_release(entity);
    }

    return (wait == WAIT_OBJECT_0);
}

internal void thread_destroy(Handle thread) {
    W32_ThreadEntity* entity;

    entity = (W32_ThreadEntity*)thread.val[0];

    if (entity) {
        CloseHandle(entity->thread.handle);
        w32_thread_entity_release(entity);
    }
}

internal U32 thread_id(void) {
    return (U32)GetCurrentThreadId();
}

internal void thread_sleep(U64 us) {
    LARGE_INTEGER due;

    if (!us) {
        SwitchToThread();
        return;
    }

    if (!w32_thread_timer)
        w32_thread_timer = CreateWaitableTimerExW(0, 0, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);

    if (w32_thread_timer) {
        due.QuadPart = -(LONGLONG)(us * 10);
        SetWaitableTimer(w32_thread_timer, &due, 0, 0, 0, FALSE);
        WaitForSingleObject(w32_thread_timer, INFINITE);
    }
    else {
        Sleep(us / 1000);
    }
}

/* -bmh: Mutex */

internal Handle mutex_create(void) {
    W32_ThreadEntity* entity;
    Handle mutex;

    entity = w32_thread_entity_alloc(W32_THREAD_ENTITY_TYPE_MUTEX);
    InitializeCriticalSection(&entity->mutex);
    mutex.val[0] = (U64)entity;

    return mutex;
}

internal void mutex_destroy(Handle mutex) {
    W32_ThreadEntity* entity;

    entity = (W32_ThreadEntity*)mutex.val[0];
    DeleteCriticalSection(&entity->mutex);
    w32_thread_entity_release(entity);
}

internal void mutex_take(Handle mutex) {
    W32_ThreadEntity* entity;

    entity = (W32_ThreadEntity*)mutex.val[0];
    EnterCriticalSection(&entity->mutex);
}

internal void mutex_drop(Handle mutex) {
    W32_ThreadEntity* entity;

    entity = (W32_ThreadEntity*)mutex.val[0];
    LeaveCriticalSection(&entity->mutex);
}

/* -bmh: RWMutex */

internal Handle rw_mutex_create(void) {
    W32_ThreadEntity* entity;
    Handle rw_mutex;

    entity = w32_thread_entity_alloc(W32_THREAD_ENTITY_TYPE_RWMUTEX);
    InitializeSRWLock(&entity->rw_mutex);
    rw_mutex.val[0] = (U64)entity;

    return rw_mutex;
}

internal void rw_mutex_destroy(Handle rw_mutex) {
    W32_ThreadEntity* entity;

    entity = (W32_ThreadEntity*)rw_mutex.val[0];
    w32_thread_entity_release(entity);
}

internal void rw_mutex_take(Handle rw_mutex, U32 write_mode) {
    W32_ThreadEntity* entity;

    entity = (W32_ThreadEntity*)rw_mutex.val[0];

    if (write_mode)
        AcquireSRWLockExclusive(&entity->rw_mutex);
    else
        AcquireSRWLockShared(&entity->rw_mutex);
}

internal void rw_mutex_drop(Handle rw_mutex, U32 write_mode) {
    W32_ThreadEntity* entity;

    entity = (W32_ThreadEntity*)rw_mutex.val[0];

    if (write_mode)
        ReleaseSRWLockExclusive(&entity->rw_mutex);
    else
        ReleaseSRWLockShared(&entity->rw_mutex);
}

/* -bmh: CondVar */

internal Handle cond_var_create(void) {
    W32_ThreadEntity* entity;
    Handle var;

    entity = w32_thread_entity_alloc(W32_THREAD_ENTITY_TYPE_COND_VAR);
    InitializeConditionVariable(&entity->cond_var);
    var.val[0] = (U64)entity;

    return var;
}

internal void cond_var_destroy(Handle cond_var) {
    W32_ThreadEntity* entity;

    entity = (W32_ThreadEntity*)cond_var.val[0];
    w32_thread_entity_release(entity);
}

internal U32 cond_var_wait(Handle cond_var, Handle mutex, U64 end_us) {
    W32_ThreadEntity* entity_cv;
    W32_ThreadEntity* entity_mx;
    U32 sleep_ms;
    U32 result;

    result      = 0;
    entity_cv   = (W32_ThreadEntity*)cond_var.val[0];
    entity_mx   = (W32_ThreadEntity*)mutex.val[0];
    sleep_ms    = w32_sleep_ms_from_end_us(end_us);

    if (sleep_ms)
        result = SleepConditionVariableCS(&entity_cv->cond_var, &entity_mx->mutex, sleep_ms);

    return result;
}

internal U32 cond_var_wait_rw(Handle cond_var, Handle rw_mutex, U32 write_mode, U64 end_us) {
    W32_ThreadEntity* entity_cv;
    W32_ThreadEntity* entity_mx;
    U32 sleep_ms;
    U32 result;

    result      = 0;
    entity_cv   = (W32_ThreadEntity*)cond_var.val[0];
    entity_mx   = (W32_ThreadEntity*)rw_mutex.val[0];
    sleep_ms    = w32_sleep_ms_from_end_us(end_us);

    if (sleep_ms)
        result = SleepConditionVariableSRW(&entity_cv->cond_var, &entity_mx->rw_mutex, sleep_ms, write_mode ? 0 : CONDITION_VARIABLE_LOCKMODE_SHARED);

    return result;
}

internal void cond_var_wake(Handle cond_var) {
    W32_ThreadEntity* entity;

    entity = (W32_ThreadEntity*)cond_var.val[0];
    WakeConditionVariable(&entity->cond_var);
}

internal void cond_var_wake_all(Handle cond_var) {
    W32_ThreadEntity* entity;

    entity = (W32_ThreadEntity*)cond_var.val[0];
    WakeAllConditionVariable(&entity->cond_var);
}

/* -bmh: Semaphore */

internal Handle semaphore_create(U32 initial_count, U32 max_count, Str8 name) {
    Str16 name_16;
    Handle semaphore;

    arena_temp_push(w32_arena());
    name_16             = str16_copy_nt(w32_arena(), str16_from_str8(w32_arena(), name));
    semaphore.val[0]    = (U64)CreateSemaphoreW(0, initial_count, max_count, (WCHAR*)name_16.data);
    arena_temp_pop(w32_arena());

    return semaphore;
}

internal void semaphore_destroy(Handle semaphore) {
    CloseHandle((HANDLE)semaphore.val[0]);
}

internal Handle semaphore_open(Str8 name) {
    Str16 name_16;
    Handle semaphore;

    arena_temp_push(w32_arena());
        name_16             = str16_copy_nt(w32_arena(), str16_from_str8(w32_arena(), name));
        semaphore.val[0]    = (U64)OpenSemaphoreW(SEMAPHORE_ALL_ACCESS, 0, (WCHAR*)name_16.data);
    arena_temp_pop(w32_arena());

    return semaphore;
}

internal void semaphore_close(Handle semaphore) {
    CloseHandle((HANDLE)semaphore.val[0]);
}

internal U32 semaphore_take(Handle semaphore, U64 end_us) {
    U32 sleep_ms;
    U32 result;

    sleep_ms    = w32_sleep_ms_from_end_us(end_us);
    result      = WaitForSingleObject((HANDLE)semaphore.val[0], sleep_ms);

    return (result == WAIT_OBJECT_0);
}

internal void semaphore_drop(Handle semaphore, U64 count) {
    ReleaseSemaphore((HANDLE)semaphore.val[0], count, 0);
}

/* -bmh: Barrier */

internal Handle barrier_create(U32 count) {
    Handle barrier;
    W32_ThreadEntity* entity;

    entity = w32_thread_entity_alloc(W32_THREAD_ENTITY_TYPE_BARRIER);
    InitializeSynchronizationBarrier(&entity->synchronization_barrier, count, -1);
    barrier.val[0] = (U64)entity;

    return barrier;
}

internal void barrier_destroy(Handle barrier) {
    W32_ThreadEntity* entity;

    entity = (W32_ThreadEntity*)barrier.val[0];
    DeleteSynchronizationBarrier(&entity->synchronization_barrier);
}

internal void barrier_wait(Handle barrier) {
    W32_ThreadEntity* entity;

    entity = (W32_ThreadEntity*)barrier.val[0];
    EnterSynchronizationBarrier(&entity->synchronization_barrier, 0);
}

/* -bmh: Wait on address */

internal void atomic_wait_U32(volatile U32* addr, U32 expected_value, U64 end_us) {
    U32 sleep_ms;
    sleep_ms = w32_sleep_ms_from_end_us(end_us);

    if (sleep_ms)
        WaitOnAddress((volatile PVOID)addr, (PVOID)&expected_value, sizeof(U32), sleep_ms);
}

internal void atomic_wake(volatile U32* addr) {
    WakeByAddressSingle((volatile PVOID)addr);
}

internal void atomic_wake_all(volatile U32* addr) {
    WakeByAddressAll((volatile PVOID)addr);
}