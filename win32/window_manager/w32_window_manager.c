internal LRESULT CALLBACK w32_message_callback(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    LRESULT result;

    result = 0;

    switch (uMsg) {
        case WM_CLOSE: {
            DestroyWindow(hWnd);
        } break;

        case WM_DESTROY: {
            PostQuitMessage(0);
        } break;

        default: {
            result = DefWindowProcW(hWnd, uMsg, wParam, lParam);
        } break;
    }

    return result;
}

internal void window_manager_init(void) {
    w32_class_create();

    w32_window_list = arena_push_struct(w32_state.arena, W32_WindowList);
}

internal void w32_class_create(void) {
    WNDCLASSEXW w32_class;
    HINSTANCE instance;

    instance = GetModuleHandleW(0);

    mem_zero_struct(&w32_class);
    w32_class.hInstance     = instance;
    w32_class.lpszClassName = W32_WINDOW_CLASS;
    w32_class.cbSize        = sizeof w32_class;
    w32_class.lpfnWndProc   = w32_message_callback;
    w32_class.style         = CS_HREDRAW | CS_VREDRAW;
    w32_class.hCursor       = LoadCursorW(0, (LPCWSTR)IDC_ARROW);

    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

    RegisterClassExW(&w32_class);
}

internal W32_Window* w32_window_alloc(void) {
    W32_Window* window;

    window = w32_window_list->free;

    if (!w32_window_list->instance)
        w32_window_list->instance = GetModuleHandleW(0);

    if (window)
        sll_stack_pop(w32_window_list->free);
    else
        window = arena_push_struct(w32_state.arena, W32_Window);

    mem_zero_struct(window);
    dll_push_back(w32_window_list->head, w32_window_list->tail, window);

    return window;
}

internal void w32_window_release(W32_Window* window) {
    dll_remove(w32_window_list->head, w32_window_list->tail, window);
    sll_stack_push(w32_window_list->free, window);
}

internal Handle window_open_(WindowOpenParams* params) {
    DWORD style;
    DWORD style_ex;
    HWND wnd;
    RECT rect;
    Arena* arena;
    W32_Window* window;
    U32 width;
    U32 height;


    style       = WS_OVERLAPPEDWINDOW;
    style_ex    = WS_EX_APPWINDOW;
    arena       = arena_scratch_alloc();

    if (!(params->flags & WINDOW_FLAG_RESIZABLE))
        style &= ~(WS_THICKFRAME | WS_MAXIMIZEBOX);

    if (params->flags & WINDOW_FLAG_VISIBLE)
        style |= WS_VISIBLE;

    rect.left   = 0;
    rect.top    = 0;
    rect.right  = params->width;
    rect.bottom = params->height;

    AdjustWindowRectEx(&rect, style, FALSE, style_ex);

    width   = rect.right - rect.left;
    height  = rect.bottom - rect.top;

    wnd = CreateWindowExW(style_ex, W32_WINDOW_CLASS, (LPWSTR)str16_from_str8(arena, params->title).data, style,
                          CW_USEDEFAULT, CW_USEDEFAULT, width, height, 0, 0, GetModuleHandleW(0), 0);

    DragAcceptFiles(wnd, TRUE);
    arena_scratch_release(arena);

    GetClientRect(wnd, &rect);

    window          = w32_window_alloc();
    window->width   = rect.right - rect.left;
    window->height  = rect.bottom - rect.top;
    window->handle  = wnd;
    window->dc      = GetDC(wnd);

    return (Handle){.val[0] = (U64)window};
}

internal void window_close(Handle window) {
    W32_Window* w32_window = (W32_Window*)window.val[0];

    ReleaseDC(w32_window->handle, w32_window->dc);
    DestroyWindow(w32_window->handle);
}

internal U32 window_width(Handle window) {
    return ((W32_Window*)window.val[0])->width;
}

internal U32 window_height(Handle window) {
    return ((W32_Window*)window.val[0])->width;
}

internal U32 window_title_set(Handle window, Str8 title) {
    Str16 window_title;
    Arena* arena;
    U32 result;
    HWND wnd;

    arena           = arena_scratch_alloc();
    wnd             = ((W32_Window*)window.val[0])->handle;
    window_title    = str16_nt(arena, str16_from_str8(arena, title));
    result          = SetWindowTextW(wnd, window_title.data);

    arena_scratch_release(arena);

    return result;
}

internal Str8 window_title_get(Arena* arena, Handle window) {
    Str8 title;
    U16* data;
    U64 length;
    HWND wnd;

    wnd     = ((W32_Window*)window.val[0])->handle;
    length  = GetWindowTextLengthW(wnd);
    title   = str8_from_size(arena, length);

    if (length) {
        data = arena_push_array(arena, U16, length + 1);

        arena_temp_alloc(arena);

        GetWindowTextW(wnd, data, length + 1);
        mem_copy_array(title.data, str8_from_str16(arena, (Str16){.data = data, .size = length}).data, length);

        title.size = length;

        arena_temp_release(arena);
    }

    return title;
}