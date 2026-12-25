internal Timer timer_create(void) {
    Timer timer;

    timer.ticks         = ticks_now();
    timer.delta         = 1.0/60.0;
    timer.ticks_pre_sec = microsecond_resolution();
    timer.us_per_tick   = 1000000.0 / (F64)timer.ticks_pre_sec;

    return timer;
}

internal void timer_update(Timer *timer) {
    U64 current_ticks;
    U64 elapsed_ticks;
    F64 us;

    current_ticks = ticks_now();
    elapsed_ticks = current_ticks - timer->ticks;
    us = elapsed_ticks * timer->us_per_tick;

    timer->delta = us;
    timer->ticks = current_ticks;
}

internal U64 timer_get_timestamp_us(Timer* timer) {
    return (U64)(timer->ticks * timer->us_per_tick);
}

internal U32 timer_get_timestamp_ms(Timer* timer) {
    return (U32)(timer_get_timestamp_us(timer) / 1000ULL);
}

internal U64 time_now_ns(void) {
    U64 ticks;
    U64 freq;
    U64 result;

    ticks   = ticks_now();
    freq    = microsecond_resolution();
    result  = ((ticks / freq) * 1000000000ULL) + (((ticks % freq) * 1000000000ULL) / freq);

    return result;
}

internal U64 time_now_us(void) {
    U64 ticks;
    U64 freq;
    U64 result;

    ticks   = ticks_now();
    freq    = microsecond_resolution();
    result  = ((ticks / freq) * 1000000ULL) + (((ticks % freq) * 1000000ULL) / freq);

    return result;
}

internal F64 time_now_ms(void) {
    U64 ticks;
    F64 result;

    ticks   = ticks_now();
    result  = ((F64)ticks * 1000.0) / (F64)microsecond_resolution();

    return result;
}

internal F64 time_now_sec(void) {
    U64 ticks;
    F64 result;

    ticks   = ticks_now();
    result  = (F64)ticks / (F64)microsecond_resolution();

    return result;
}

internal U64 time_now_unix_ns(void) {
    U64 ticks;
    U64 result;

    ticks   = ticks_now_unix();
    result  = ticks * 100ULL;

    return result;
}

internal U64 time_now_unix_us(void) {
    U64 ticks;
    U64 result;

    ticks   = ticks_now_unix();
    result  = ticks / 10ULL;

    return result;
}

internal F64 time_unix_ms(void) {
    U64 ticks;
    F64 result;

    ticks   = ticks_now_unix();
    result  = (F64)ticks / 10000.0;

    return result;
}

internal F64 time_unix_sec(void) {
    U64 ticks;
    F64 result;

    ticks   = ticks_now_unix();
    result  = (F64)ticks / 10000000.0;

    return result;
}