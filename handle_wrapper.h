#pragma once
// working with unicode
#ifndef UNICODE
#define UNICODE
#endif

#include <windows.h>

class unique_handle {
public:
    explicit unique_handle(HANDLE h = INVALID_HANDLE_VALUE) : handle(h) {}

    ~unique_handle() {
        close();    
    }

    void close() noexcept {
        if (handle && handle != INVALID_HANDLE_VALUE) {
            CloseHandle(handle);
            handle = INVALID_HANDLE_VALUE;
        }
    }

    // single ownership
    unique_handle& operator=(const unique_handle& other) = delete;
    unique_handle(const unique_handle& other) = delete;

    unique_handle& operator=(unique_handle&& other) noexcept {
        if (this == &other) return *this;
        close();
        handle = other.handle;
        other.handle = INVALID_HANDLE_VALUE;
        return *this;
    }

    unique_handle(unique_handle&& other) noexcept : handle(other.handle) {
        other.handle = nullptr;
    }

    HANDLE get()const  noexcept {
        return handle;
    }

    HANDLE release() noexcept {
        HANDLE temp = handle;
        handle = INVALID_HANDLE_VALUE;
        return temp;
    }

    operator bool() const {
        return handle != nullptr && handle != INVALID_HANDLE_VALUE;
    }
private:
    HANDLE handle;
};
