// The program that the player starts: it runs game.wasm, a part of it as machine code, in Wasmtime.
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include <atomic>
#include <string>

#include "bridge.h"

// code.cpp. macOS would put a _ in front of the names.
extern const uint8_t game_code[] asm("game_code"), game_code_end[] asm("game_code_end");

namespace bridge {
wasmtime_linker_t *linker;
wasmtime_sharedmemory_t *memory;

void stop_if(const char *what, wasmtime_error_t *error, wasm_trap_t *trap) {
    wasm_byte_vec_t text;
    if (error != nullptr) wasmtime_error_message(error, &text);
    else if (trap != nullptr) wasm_trap_message(trap, &text);
    else return;
    fprintf(stderr, "opensmacx: %s: %.*s\n", what, (int)text.size, text.data);
    fflush(nullptr);
    _exit(3);
}

uint32_t Calls::ask(const Call &call) {
    std::lock_guard<std::mutex> one_at_a_time(asking_);
    std::unique_lock<std::mutex> guard(lock_);
    if (ended_) return 0;
    call_ = &call;
    running_ = true;
    changed_.notify_all();
    changed_.wait(guard, [this] { return !running_ || ended_; });
    return running_ ? 0 : result_;
}

void Calls::end() {
    std::lock_guard<std::mutex> guard(lock_);
    ended_ = true;
    changed_.notify_all();
}

bool Calls::next(uint32_t result, Call *call) {
    std::unique_lock<std::mutex> guard(lock_);
    if (running_ && call_ == nullptr) {
        result_ = result;
        running_ = false;
        changed_.notify_all();
    }
    changed_.wait(guard, [this] { return call_ != nullptr || ended_; });
    if (ended_) return false;
    *call = *call_;
    call_ = nullptr;
    return true;
}
}  // namespace bridge
using namespace bridge;

static wasm_engine_t *engine;
static wasmtime_module_t *module;

// The features are those that the build names when it translates the game (CMakeLists.txt).
static wasm_engine_t *new_engine() {
    wasm_config_t *config = wasm_config_new();
    wasmtime_config_shared_memory_set(config, true);
    wasmtime_config_wasm_exceptions_set(config, true);  // setjmp uses them
    wasmtime_config_max_wasm_stack_set(config, 4 << 20);
    wasmtime_config_async_stack_size_set(config, 6 << 20);  // unused, but it must be the larger one
    return wasm_engine_new_with_config(config);
}

// Every thread of the game has its own instance. They share the memory.
static void run(const char *function, int count, int number, int argument) {
    wasmtime_store_t *store = wasmtime_store_new(engine, nullptr, nullptr);
    wasmtime_context_t *context = wasmtime_store_context(store);
    wasmtime_instance_t instance;
    wasm_trap_t *trap = nullptr;
    stop_if("start", wasmtime_linker_instantiate(linker, context, module, &instance, &trap), trap);
    wasmtime_extern_t entry;
    if (!wasmtime_instance_export_get(context, &instance, function, strlen(function), &entry)) {
        fprintf(stderr, "opensmacx: game.wasm has no %s\n", function);
        _exit(3);
    }
    wasmtime_val_t parameters[2] = {};
    parameters[0].kind = parameters[1].kind = WASMTIME_I32;
    parameters[0].of.i32 = number;
    parameters[1].of.i32 = argument;
    wasmtime_error_t *error = wasmtime_func_call(context, &entry.of.func, parameters, count, nullptr, 0, &trap);
    stop_if("the game crashed", error, trap);
    wasmtime_store_delete(store);
}

struct Thread {
    int number, argument;
};

static void *run_thread(void *data) {
    const Thread thread = *(Thread *)data;
    delete (Thread *)data;
    run("wasi_thread_start", 2, thread.number, thread.argument);
    return nullptr;
}

static int start_thread(int argument) {
    static std::atomic<int> last{0};
    const int number = ++last;
    pthread_attr_t options;
    pthread_attr_init(&options);
    pthread_attr_setdetachstate(&options, PTHREAD_CREATE_DETACHED);
    pthread_attr_setstacksize(&options, 8 << 20);  // the game may use 4 MB of it, but macOS would give it 512 KB
    pthread_t thread;
    const int error = pthread_create(&thread, &options, run_thread, new Thread{number, argument});
    pthread_attr_destroy(&options);
    return error == 0 ? number : -1;
}

static void share_memory() {
    wasm_importtype_vec_t imports;
    wasmtime_module_imports(module, &imports);
    for (size_t i = 0; i < imports.size; ++i) {
        const wasm_externtype_t *type = wasm_importtype_type(imports.data[i]);
        if (const wasm_memorytype_t *of_memory = wasm_externtype_as_memorytype_const(type))
            stop_if("memory", wasmtime_sharedmemory_new(engine, of_memory, &memory));
    }
    wasm_importtype_vec_delete(&imports);
    wasmtime_extern_t shared;
    shared.kind = WASMTIME_EXTERN_SHAREDMEMORY;
    shared.of.sharedmemory = memory;
    wasmtime_store_t *store = wasmtime_store_new(engine, nullptr, nullptr);
    stop_if("memory", wasmtime_linker_define(linker, wasmtime_store_context(store), "env", 3, "memory", 6, &shared));
    wasmtime_store_delete(store);
}

int main(int count, char **words) {
    engine = new_engine();
    if (engine == nullptr) {
        fprintf(stderr, "opensmacx: Wasmtime does not start\n");
        return 3;
    }
    stop_if("load", wasmtime_module_deserialize(engine, game_code, game_code_end - game_code, &module));
    linker = wasmtime_linker_new(engine);
    define_sdl();
    define_wasi(count, words);
    define_network();
    BRIDGE("wasi", thread-spawn, start_thread);
    share_memory();
    run("_start", 0, 0, 0);
    fflush(nullptr);
    _exit(0);  // other threads of the game may still run
}
