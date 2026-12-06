



#include "BinderHook.h"

#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#include <BoxCore.h>
#include "JniHook/JniHook.h"
#include "Log.h"

namespace {
constexpr uint32_t kBinderUidMapMagic = 0x4342554Du; // 'CBUM'
constexpr uint32_t kBinderUidMapVersion = 1u;
constexpr size_t kBinderUidMapSize = 4096u;
constexpr size_t kBinderUidMapMaxEntries = 252u;
constexpr int kMaxSeqlockRetries = 8;

struct alignas(4) BinderUidMapEntry {
    int32_t pid;
    int32_t user_id;
    int32_t buid;
    int32_t reserved;
};
static_assert(sizeof(BinderUidMapEntry) == 16, "BinderUidMapEntry must be 16 bytes");

struct alignas(64) BinderUidMapTable {
    uint32_t magic;
    uint32_t version;
    uint32_t seq;
    uint32_t count;
    uint32_t reserved[12];
    BinderUidMapEntry entries[kBinderUidMapMaxEntries];
};
static_assert(offsetof(BinderUidMapTable, seq) == 8, "seq offset must be 4-byte aligned");
static_assert(offsetof(BinderUidMapTable, entries) == 64, "entries must start on cache line boundary");
static_assert(sizeof(BinderUidMapTable) == kBinderUidMapSize, "BinderUidMapTable must be exactly 4096 bytes");

using CriticalGetIntFn = jint (*)();

CriticalGetIntFn orig_getCallingUid_critical = nullptr;
CriticalGetIntFn orig_getCallingPid_critical = nullptr;

int32_t g_host_uid = -1;
int32_t g_own_buid = 0;
int32_t g_my_user_id = 0;
int32_t g_my_pid = 0;

pthread_mutex_t g_reader_map_mutex = PTHREAD_MUTEX_INITIALIZER;
const BinderUidMapTable *g_map_view = nullptr;

pthread_mutex_t g_writer_map_mutex = PTHREAD_MUTEX_INITIALIZER;
BinderUidMapTable *g_writer_view = nullptr;

bool WriteZeroPage(int fd) {
    uint8_t zeros[kBinderUidMapSize];
    memset(zeros, 0, sizeof(zeros));
    size_t written = 0;
    while (written < kBinderUidMapSize) {
        ssize_t n = pwrite(fd, zeros + written, kBinderUidMapSize - written, static_cast<off_t>(written));
        if (n < 0) {
            if (errno == EINTR) continue;
            return false;
        }
        if (n == 0) return false;
        written += static_cast<size_t>(n);
    }
    while (ftruncate(fd, static_cast<off_t>(kBinderUidMapSize)) < 0) {
        if (errno == EINTR) continue;
        return false;
    }
    return true;
}

int32_t LookupUidInMap(const BinderUidMapTable *table, int32_t calling_pid, int32_t user_id) {
    if (!table || calling_pid <= 0) {
        return -1;
    }
    for (int attempt = 0; attempt < kMaxSeqlockRetries; ++attempt) {
        const uint32_t seq1 = __atomic_load_n(&table->seq, __ATOMIC_ACQUIRE);
        if ((seq1 & 1u) != 0u) {
            continue;
        }
        const uint32_t magic = __atomic_load_n(&table->magic, __ATOMIC_RELAXED);
        const uint32_t version = __atomic_load_n(&table->version, __ATOMIC_RELAXED);
        uint32_t count = __atomic_load_n(&table->count, __ATOMIC_RELAXED);
        int32_t found_buid = -1;
        if (magic == kBinderUidMapMagic && version == kBinderUidMapVersion) {
            if (count > kBinderUidMapMaxEntries) {
                count = static_cast<uint32_t>(kBinderUidMapMaxEntries);
            }
            for (uint32_t i = 0; i < count; ++i) {
                const int32_t entry_pid = __atomic_load_n(&table->entries[i].pid, __ATOMIC_RELAXED);
                const int32_t entry_user = __atomic_load_n(&table->entries[i].user_id, __ATOMIC_RELAXED);
                if (entry_pid == calling_pid && entry_user == user_id) {
                    found_buid = __atomic_load_n(&table->entries[i].buid, __ATOMIC_RELAXED);
                    break;
                }
            }
        }
        __atomic_thread_fence(__ATOMIC_ACQUIRE);
        const uint32_t seq2 = __atomic_load_n(&table->seq, __ATOMIC_RELAXED);
        if (seq1 == seq2) {
            return (magic == kBinderUidMapMagic && version == kBinderUidMapVersion) ? found_buid : -1;
        }
    }
    return -1;
}

// Zero-JNI pure-C++ hook for @CriticalNative android/os/Binder.getCallingUid()I.
// Never touches JNIEnv*, allocates memory, takes locks, or performs Binder IPC.
jint new_getCallingUid_critical() {
    CriticalGetIntFn orig_uid_fn = __atomic_load_n(&orig_getCallingUid_critical, __ATOMIC_ACQUIRE);
    if (!orig_uid_fn) {
        return -1;
    }
    const jint orig = orig_uid_fn();

    const int32_t own_buid = __atomic_load_n(&g_own_buid, __ATOMIC_ACQUIRE);
    const int32_t host_uid = __atomic_load_n(&g_host_uid, __ATOMIC_RELAXED);
    if (own_buid <= 0 || orig != host_uid) {
        return orig;
    }

    CriticalGetIntFn orig_pid_fn = __atomic_load_n(&orig_getCallingPid_critical, __ATOMIC_ACQUIRE);
    if (!orig_pid_fn) {
        return orig;
    }
    const jint calling_pid = orig_pid_fn();
    if (calling_pid <= 0) {
        return orig;
    }

    const int32_t my_pid = __atomic_load_n(&g_my_pid, __ATOMIC_RELAXED);
    if (calling_pid == my_pid) {
        return own_buid;
    }

    const int32_t my_user_id = __atomic_load_n(&g_my_user_id, __ATOMIC_RELAXED);
    const BinderUidMapTable *table = __atomic_load_n(&g_map_view, __ATOMIC_ACQUIRE);
    const int32_t mapped_buid = LookupUidInMap(table, calling_pid, my_user_id);
    return mapped_buid > 0 ? mapped_buid : orig;
}
}  // namespace

HOOK_JNI(jint, getCallingUid, JNIEnv *env, jobject obj) {
    int orig = orig_getCallingUid(env, obj);
    return BoxCore::getCallingUid(env, orig);
}

void BinderHook::setGuestContext(int32_t host_uid, int32_t own_buid, int32_t user_id, const char *map_path) {
    pthread_mutex_lock(&g_reader_map_mutex);
    if (own_buid <= 0 || host_uid < 0) {
        __atomic_store_n(&g_own_buid, 0, __ATOMIC_RELEASE);
        pthread_mutex_unlock(&g_reader_map_mutex);
        return;
    }

    __atomic_store_n(&g_host_uid, host_uid, __ATOMIC_RELAXED);
    __atomic_store_n(&g_my_user_id, user_id, __ATOMIC_RELAXED);
    __atomic_store_n(&g_my_pid, static_cast<int32_t>(getpid()), __ATOMIC_RELAXED);

    if (__atomic_load_n(&g_map_view, __ATOMIC_ACQUIRE) == nullptr && map_path && map_path[0] != '\0') {
        int fd = open(map_path, O_RDONLY | O_CLOEXEC);
        if (fd >= 0) {
            struct stat st{};
            if (fstat(fd, &st) == 0 && S_ISREG(st.st_mode) &&
                st.st_size >= static_cast<off_t>(kBinderUidMapSize)) {
                void *mapped = mmap(nullptr, kBinderUidMapSize, PROT_READ, MAP_SHARED, fd, 0);
                if (mapped != MAP_FAILED) {
                    __atomic_store_n(&g_map_view, static_cast<const BinderUidMapTable *>(mapped),
                                     __ATOMIC_RELEASE);
                } else {
                    ALOGE("BinderHook: mmap read-only failed for %s (errno=%d)", map_path, errno);
                }
            } else {
                ALOGE("BinderHook: map file invalid or undersized: %s (size=%lld)",
                      map_path, static_cast<long long>(st.st_size));
            }
            close(fd);
        } else {
            ALOGE("BinderHook: open read-only failed for %s (errno=%d)", map_path, errno);
        }
    }

    // Publish own_buid last with release semantics so all context fields and g_map_view are visible first.
    __atomic_store_n(&g_own_buid, own_buid, __ATOMIC_RELEASE);
    pthread_mutex_unlock(&g_reader_map_mutex);
}

void BinderHook::clearGuestContext() {
    __atomic_store_n(&g_own_buid, 0, __ATOMIC_RELEASE);
}

void BinderHook::updateUidMap(const char *map_path, const int32_t *pids, const int32_t *user_ids,
                              const int32_t *buids, uint32_t count) {
    pthread_mutex_lock(&g_writer_map_mutex);
    if (!g_writer_view) {
        if (!map_path || map_path[0] == '\0') {
            pthread_mutex_unlock(&g_writer_map_mutex);
            return;
        }
        int fd = open(map_path, O_RDWR | O_CREAT | O_CLOEXEC, 0600);
        if (fd < 0) {
            ALOGE("BinderHook: open read-write failed for %s (errno=%d)", map_path, errno);
            pthread_mutex_unlock(&g_writer_map_mutex);
            return;
        }
        (void) fchmod(fd, 0600);
        struct stat st{};
        if (fstat(fd, &st) != 0 || !S_ISREG(st.st_mode)) {
            ALOGE("BinderHook: map path is not a regular file: %s", map_path);
            close(fd);
            pthread_mutex_unlock(&g_writer_map_mutex);
            return;
        }
        if (st.st_size != static_cast<off_t>(kBinderUidMapSize)) {
            if (!WriteZeroPage(fd)) {
                ALOGE("BinderHook: failed to pre-size map file %s (errno=%d)", map_path, errno);
                close(fd);
                pthread_mutex_unlock(&g_writer_map_mutex);
                return;
            }
        }
        void *mapped = mmap(nullptr, kBinderUidMapSize, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
        close(fd);
        if (mapped == MAP_FAILED) {
            ALOGE("BinderHook: mmap read-write failed for %s (errno=%d)", map_path, errno);
            pthread_mutex_unlock(&g_writer_map_mutex);
            return;
        }
        g_writer_view = static_cast<BinderUidMapTable *>(mapped);
    }

    BinderUidMapTable *table = g_writer_view;
    uint32_t seq = __atomic_load_n(&table->seq, __ATOMIC_RELAXED);
    if ((seq & 1u) != 0u) {
        // Recover cleanly if a previous server process terminated mid-update.
        ++seq;
    }
    // Seqlock begin: mark seq odd before mutating any payload fields.
    __atomic_store_n(&table->seq, seq + 1u, __ATOMIC_RELAXED);
    __atomic_thread_fence(__ATOMIC_RELEASE);

    __atomic_store_n(&table->magic, kBinderUidMapMagic, __ATOMIC_RELAXED);
    __atomic_store_n(&table->version, kBinderUidMapVersion, __ATOMIC_RELAXED);

    uint32_t written = 0;
    if (pids && user_ids && buids) {
        const uint32_t limit = count > kBinderUidMapMaxEntries
                ? static_cast<uint32_t>(kBinderUidMapMaxEntries)
                : count;
        for (uint32_t i = 0; i < limit; ++i) {
            if (pids[i] <= 0 || buids[i] <= 0) {
                continue;
            }
            __atomic_store_n(&table->entries[written].pid, pids[i], __ATOMIC_RELAXED);
            __atomic_store_n(&table->entries[written].user_id, user_ids[i], __ATOMIC_RELAXED);
            __atomic_store_n(&table->entries[written].buid, buids[i], __ATOMIC_RELAXED);
            __atomic_store_n(&table->entries[written].reserved, 0, __ATOMIC_RELAXED);
            ++written;
        }
    }
    __atomic_store_n(&table->count, written, __ATOMIC_RELAXED);
    // Seqlock end: release-store even seq so all payload writes become visible first.
    __atomic_store_n(&table->seq, seq + 2u, __ATOMIC_RELEASE);
    pthread_mutex_unlock(&g_writer_map_mutex);
}

void BinderHook::init(JNIEnv *env) {
    if (!env) return;
    const char *clazz = "android/os/Binder";

    // Ensure android/os/Binder is initialized and native entry points are bound before inspection.
    jclass binder_class = env->FindClass(clazz);
    if (!binder_class) {
        env->ExceptionClear();
        return;
    }
    jmethodID get_pid_mid = env->GetStaticMethodID(binder_class, "getCallingPid", "()I");
    if (get_pid_mid) {
        (void) env->CallStaticIntMethod(binder_class, get_pid_mid);
        if (env->ExceptionCheck()) env->ExceptionClear();
    } else {
        env->ExceptionClear();
    }
    jmethodID get_uid_mid = env->GetStaticMethodID(binder_class, "getCallingUid", "()I");
    if (get_uid_mid) {
        (void) env->CallStaticIntMethod(binder_class, get_uid_mid);
        if (env->ExceptionCheck()) env->ExceptionClear();
    } else {
        env->ExceptionClear();
    }
    env->DeleteLocalRef(binder_class);

    uint32_t uid_flags = 0;
    void *uid_fn = nullptr;
    if (!JniHook::GetNativeMethodInfo(env, clazz, "getCallingUid", "()I", true, &uid_flags, &uid_fn)) {
        ALOGE("BinderHook: failed to inspect Binder.getCallingUid");
        return;
    }

    if (JniHook::IsCriticalNative(uid_flags)) {
        uint32_t pid_flags = 0;
        void *pid_fn = nullptr;
        if (JniHook::GetNativeMethodInfo(env, clazz, "getCallingPid", "()I", true, &pid_flags, &pid_fn) &&
            JniHook::IsCriticalNative(pid_flags) && pid_fn != nullptr) {
            __atomic_store_n(&orig_getCallingPid_critical,
                             reinterpret_cast<CriticalGetIntFn>(pid_fn), __ATOMIC_RELEASE);
            ALOGD("BinderHook: resolved @CriticalNative getCallingPid=%p (flags=0x%x)", pid_fn, pid_flags);
        } else {
            __atomic_store_n(&orig_getCallingPid_critical, nullptr, __ATOMIC_RELEASE);
            ALOGE("BinderHook: getCallingPid is not @CriticalNative (flags=0x%x, fn=%p); failing closed to orig",
                  pid_flags, pid_fn);
        }

        __atomic_store_n(&g_my_pid, static_cast<int32_t>(getpid()), __ATOMIC_RELAXED);
        JniHook::HookCriticalNativeFun(
                env, clazz, "getCallingUid", "()I",
                reinterpret_cast<void *>(new_getCallingUid_critical),
                reinterpret_cast<void **>(&orig_getCallingUid_critical), true);
        return;
    }

    JniHook::HookJniFun(env, clazz, "getCallingUid", "()I",
                        reinterpret_cast<void *>(new_getCallingUid),
                        reinterpret_cast<void **>(&orig_getCallingUid), true);
}