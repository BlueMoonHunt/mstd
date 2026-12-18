#if !defined(BASE_PROCESS_H)
#define BASE_PROCESS_H

typedef U8 ProcessPriority;

enum {
    PROCESS_PRIORITY_NORMAL    = 0,
    PROCESS_PRIORITY_IDLE      = bit(0),
    PROCESS_PRIORITY_HIGH      = bit(1),
    PROCESS_PRIORITY_REALTIME  = bit(2),
};

typedef struct ProcessCreateParams ProcessCreateParams;
struct ProcessCreateParams {
    Str8 cmd_line;
    Str8 stdin_path;
    Str8 stdout_path;
    Str8 stderr_path;
    FileAccessFlag stdin_access_flags;
    FileAccessFlag stdout_access_flags;
    FileAccessFlag stderr_access_flags;
    ProcessPriority priority;
    U8 inherit_handles;
    U8 run_detached;
    U8 hidden;
    U8 wait;
    U8 strip_default_header;
};

internal U32 process_create_(ProcessCreateParams* params);

#define process_create(...) process_create_(&(ProcessCreateParams){.cmd_line = S("help"), __VA_ARGS__})

#endif /* BASE_PROCESS_H */