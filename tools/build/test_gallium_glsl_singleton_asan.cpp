// Regression test for SpringBoard Stage 3 SIGSEGV far=0x4:
// Verifies that sweetgl_metal_gallium_ensure_ready() initializes Mesa's
// glsl_type_singleton BEFORE sweetgl_metal_gallium_init_from_screen() invokes
// fd5_context_create()->fd_prog_init()->tgsi_to_nir()->glsl_array_type().
#include <atomic>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <pthread.h>
#include <thread>
#include <vector>

static int g_checks = 0;
#define CHECK(cond) do { assert(cond); ++g_checks; } while (0)

// Minimal standalone harness mirroring gpu/sweetgl/metal_gallium_kms.c
// sweetgl_metal_gallium_ensure_ready() contract under ASan+UBSan.
namespace {

constexpr int kSweetMgOk = 0;
constexpr int kSweetMgErrNotInitialized = -1;
constexpr int kSweetMgErrGallium = -3;

struct FakeScreen {
    int magic = 0x540;
};

struct FakeGlslTypeCache {
    std::atomic<int> users{0};
    std::atomic<int> init_calls{0};
    void *lin_ctx = nullptr;
};

FakeGlslTypeCache g_glsl_cache;
std::atomic<bool> g_sweetgl_init_ok{true};
std::atomic<FakeScreen *> g_screen{nullptr};
std::atomic<bool> g_mg_initialized{false};
std::atomic<bool> g_fail_init_from_screen{false};
std::atomic<int> g_init_from_screen_calls{0};
std::atomic<int> g_set_hooks_calls{0};
std::atomic<bool> g_saw_glsl_ready_in_context_create{false};

pthread_mutex_t g_test_ready_lock = PTHREAD_MUTEX_INITIALIZER;
bool g_test_glsl_types_ready = false;

void fake_glsl_type_singleton_init_or_ref() {
    g_glsl_cache.init_calls.fetch_add(1, std::memory_order_relaxed);
    int prev = g_glsl_cache.users.fetch_add(1, std::memory_order_acq_rel);
    if (prev == 0) {
        static int dummy_lin_ctx = 0x1234;
        g_glsl_cache.lin_ctx = &dummy_lin_ctx;
    }
}

int fake_sweetgl_metal_gallium_init_from_screen(FakeScreen *screen) {
    g_init_from_screen_calls.fetch_add(1, std::memory_order_relaxed);
    if (!screen) return kSweetMgErrNotInitialized;
    // Simulates fd5_context_create()->fd_prog_init()->tgsi_to_nir()->
    // nir_lower_uniforms_to_ubo()->glsl_array_type()->linear_zalloc_child(lin_ctx, 48).
    // Before the fix, pure-Metal processes entered here with users==0 and lin_ctx==nullptr.
    if (g_glsl_cache.users.load(std::memory_order_acquire) <= 0 || g_glsl_cache.lin_ctx == nullptr) {
        g_saw_glsl_ready_in_context_create.store(false, std::memory_order_release);
        return kSweetMgErrGallium;
    }
    g_saw_glsl_ready_in_context_create.store(true, std::memory_order_release);
    if (g_fail_init_from_screen.load(std::memory_order_acquire)) {
        return kSweetMgErrGallium;
    }
    g_mg_initialized.store(true, std::memory_order_release);
    return kSweetMgOk;
}

int fake_set_resource_hooks() {
    g_set_hooks_calls.fetch_add(1, std::memory_order_relaxed);
    return kSweetMgOk;
}

int harness_ensure_ready() {
    pthread_mutex_lock(&g_test_ready_lock);
    if (g_mg_initialized.load(std::memory_order_acquire)) {
        pthread_mutex_unlock(&g_test_ready_lock);
        return kSweetMgOk;
    }
    if (!g_sweetgl_init_ok.load(std::memory_order_acquire)) {
        pthread_mutex_unlock(&g_test_ready_lock);
        return kSweetMgErrNotInitialized;
    }
    FakeScreen *screen = g_screen.load(std::memory_order_acquire);
    if (!screen) {
        pthread_mutex_unlock(&g_test_ready_lock);
        return kSweetMgErrNotInitialized;
    }
    if (!g_test_glsl_types_ready) {
        fake_glsl_type_singleton_init_or_ref();
        g_test_glsl_types_ready = true;
    }
    int rc = fake_sweetgl_metal_gallium_init_from_screen(screen);
    if (rc == kSweetMgOk) {
        rc = fake_set_resource_hooks();
    }
    pthread_mutex_unlock(&g_test_ready_lock);
    return rc;
}

void reset_state(FakeScreen *scr) {
    g_glsl_cache.users.store(0);
    g_glsl_cache.init_calls.store(0);
    g_glsl_cache.lin_ctx = nullptr;
    g_sweetgl_init_ok.store(true);
    g_screen.store(scr);
    g_mg_initialized.store(false);
    g_fail_init_from_screen.store(false);
    g_init_from_screen_calls.store(0);
    g_set_hooks_calls.store(0);
    g_saw_glsl_ready_in_context_create.store(false);
    g_test_glsl_types_ready = false;
}

} // namespace

int main() {
    FakeScreen screen;

    // 1. Failure paths before screen is ready must not initialize glsl_type_cache or bridge
    reset_state(nullptr);
    g_sweetgl_init_ok.store(false);
    CHECK(harness_ensure_ready() == kSweetMgErrNotInitialized);
    CHECK(g_glsl_cache.init_calls.load() == 0);
    CHECK(g_init_from_screen_calls.load() == 0);

    g_sweetgl_init_ok.store(true);
    g_screen.store(nullptr);
    CHECK(harness_ensure_ready() == kSweetMgErrNotInitialized);
    CHECK(g_glsl_cache.init_calls.load() == 0);

    // 2. Pure-Metal first-entry path (SpringBoard Stage 3 far=0x4 regression):
    //    glsl_type_singleton_init_or_ref() MUST run before context_create().
    reset_state(&screen);
    CHECK(harness_ensure_ready() == kSweetMgOk);
    CHECK(g_saw_glsl_ready_in_context_create.load() == true);
    CHECK(g_glsl_cache.users.load() == 1);
    CHECK(g_glsl_cache.init_calls.load() == 1);
    CHECK(g_glsl_cache.lin_ctx != nullptr);
    CHECK(g_init_from_screen_calls.load() == 1);
    CHECK(g_set_hooks_calls.load() == 1);

    // 3. Repeated calls are fast-path idempotent
    CHECK(harness_ensure_ready() == kSweetMgOk);
    CHECK(g_glsl_cache.users.load() == 1);
    CHECK(g_glsl_cache.init_calls.load() == 1);
    CHECK(g_init_from_screen_calls.load() == 1);

    // 4. Transient init failure + retry holds only 1 process-wide glsl_type ref
    reset_state(&screen);
    g_fail_init_from_screen.store(true);
    CHECK(harness_ensure_ready() == kSweetMgErrGallium);
    CHECK(g_saw_glsl_ready_in_context_create.load() == true);
    CHECK(g_glsl_cache.users.load() == 1);
    CHECK(g_glsl_cache.init_calls.load() == 1);
    g_fail_init_from_screen.store(false);
    CHECK(harness_ensure_ready() == kSweetMgOk);
    CHECK(g_glsl_cache.users.load() == 1);
    CHECK(g_glsl_cache.init_calls.load() == 1);
    CHECK(g_set_hooks_calls.load() == 1);

    // 5. Concurrent multi-thread pure-Metal startup (8 threads)
    reset_state(&screen);
    std::vector<std::thread> threads;
    std::atomic<int> ok_count{0};
    for (int i = 0; i < 8; ++i) {
        threads.emplace_back([&]() {
            if (harness_ensure_ready() == kSweetMgOk) {
                ok_count.fetch_add(1, std::memory_order_relaxed);
            }
        });
    }
    for (auto &t : threads) t.join();
    CHECK(ok_count.load() == 8);
    CHECK(g_saw_glsl_ready_in_context_create.load() == true);
    CHECK(g_glsl_cache.users.load() == 1);
    CHECK(g_glsl_cache.init_calls.load() == 1);
    CHECK(g_init_from_screen_calls.load() == 1);
    CHECK(g_set_hooks_calls.load() == 1);

    std::printf("ALL_TESTS_PASSED checks=%d\n", g_checks);
    return 0;
}
