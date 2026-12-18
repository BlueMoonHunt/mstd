#if !defined(W32_WINDOW_MANAGER_H)
#define W32_WINDOW_MANAGER_H

#define W32_WINDOW_CLASS L"W32_WINDOW_CLASS"

typedef struct W32_Window W32_Window;
struct W32_Window {
    U32 width;
    U32 height;
    HDC dc;
    HWND handle;
    W32_Window* next;
    W32_Window* prev;
};

typedef struct W32_WindowList W32_WindowList;
struct W32_WindowList {
    HINSTANCE instance;
    W32_Window* head;
    W32_Window* tail;
    W32_Window* free;
};

internal void w32_class_create(void);

global W32_WindowList* w32_window_list;

internal W32_Window* w32_window_alloc(void);
internal void w32_window_release(W32_Window* window);

#endif /* W32_WINDOW_MANAGER_H */