// How game.wasm calls the functions here. A pointer inside is a position in its memory, and a thing of SDL is a number.
#pragma once

#include <wasmtime.h>

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include <condition_variable>
#include <mutex>
#include <type_traits>
#include <utility>

namespace bridge {

extern wasmtime_linker_t *linker;
extern wasmtime_sharedmemory_t *memory;

void stop_if(const char *what, wasmtime_error_t *error, wasm_trap_t *trap = nullptr);  // tells why, then exits

struct OutsideOfMemory {};

// A pointer from inside.
template <class T>
struct In {
    uint32_t place;
    T *get(size_t count = 1) const {
        if (place == 0) return nullptr;
        const size_t size = wasmtime_sharedmemory_data_size(memory);
        if (place > size || count > (size - place) / sizeof(T)) throw OutsideOfMemory();
        return (T *)(wasmtime_sharedmemory_data(memory) + place);
    }
    T *operator->() const { return &**this; }
    T &operator*() const {
        if (place == 0) throw OutsideOfMemory();
        return *get();
    }
};

// How a parameter or a result travels.
template <class T>
struct Slot {
    static_assert(sizeof(T) == 4 && (std::is_integral_v<T> || std::is_enum_v<T>));
    static const wasm_valkind_t KIND = WASM_I32;
    static T get(const wasmtime_val_raw_t &slot) { return (T)slot.i32; }
    static void set(wasmtime_val_raw_t &slot, T value) { slot.i32 = (int32_t)value; }
};
template <>
struct Slot<bool> {
    static const wasm_valkind_t KIND = WASM_I32;
    static bool get(const wasmtime_val_raw_t &slot) { return slot.i32 != 0; }
    static void set(wasmtime_val_raw_t &slot, bool value) { slot.i32 = value; }
};
template <>
struct Slot<uint64_t> {
    static const wasm_valkind_t KIND = WASM_I64;
    static uint64_t get(const wasmtime_val_raw_t &slot) { return (uint64_t)slot.i64; }
    static void set(wasmtime_val_raw_t &slot, uint64_t value) { slot.i64 = (int64_t)value; }
};
template <>
struct Slot<float> {
    static const wasm_valkind_t KIND = WASM_F32;
    static float get(const wasmtime_val_raw_t &slot) {
        float value;
        memcpy(&value, &slot.f32, 4);
        return value;
    }
};
template <class T>
struct Slot<In<T>> {
    static const wasm_valkind_t KIND = WASM_I32;
    static In<T> get(const wasmtime_val_raw_t &slot) { return {(uint32_t)slot.i32}; }
};

template <class R, class... A, size_t... I>
void call(R (*function)(A...), wasmtime_val_raw_t *slots, std::index_sequence<I...>) {
    if constexpr (std::is_void_v<R>) function(Slot<A>::get(slots[I])...);
    else Slot<R>::set(slots[0], function(Slot<A>::get(slots[I])...));
}

template <class R, class... A>
void define(const char *module, const char *name, R (*function)(A...)) {
    wasm_valtype_t *kinds[] = {wasm_valtype_new(Slot<A>::KIND)..., nullptr};
    wasm_valtype_vec_t parameters, results;
    wasm_valtype_vec_new(&parameters, sizeof...(A), kinds);
    if constexpr (std::is_void_v<R>) {
        wasm_valtype_vec_new_empty(&results);
    } else {
        wasm_valtype_t *kind = wasm_valtype_new(Slot<R>::KIND);
        wasm_valtype_vec_new(&results, 1, &kind);
    }
    wasm_functype_t *type = wasm_functype_new(&parameters, &results);
    auto enter = [](void *data, wasmtime_caller_t *, wasmtime_val_raw_t *slots, size_t) -> wasm_trap_t * {
        try {
            call((R (*)(A...))data, slots, std::index_sequence_for<A...>());
            return nullptr;
        } catch (OutsideOfMemory) {
            const char text[] = "a position outside of the memory";
            return wasmtime_trap_new(text, sizeof text - 1);
        }
    };
    stop_if(name, wasmtime_linker_define_func_unchecked(linker, module, strlen(module), name, strlen(name), type, enter,
                                                        (void *)function, nullptr));
    wasm_functype_delete(type);
}

// Calls from here into the game. Only a thread that the game has started can run its code, so one of those waits here
// for the next call (../wasm/sdl.cpp).
struct Call {
    uint32_t function, data, first, second;
};
class Calls {
  public:
    uint32_t ask(const Call &call);  // runs it and returns its result; 0 after end()
    void end();
    bool next(uint32_t result, Call *call);  // on the game's thread: the result of the last call, then a new one

  private:
    std::mutex asking_, lock_;
    std::condition_variable changed_;
    const Call *call_ = nullptr;
    bool running_ = false, ended_ = false;
    uint32_t result_ = 0;
};

void define_sdl();
void define_wasi(int count, char **words);  // the parameters of the program
void define_network();

}  // namespace bridge

#define BRIDGE(module, name, ...) bridge::define(module, #name, +__VA_ARGS__)
