



#ifndef BLACKBOX_BINDERHOOK_H
#define BLACKBOX_BINDERHOOK_H

#include <stdint.h>
#include "BaseHook.h"

class BinderHook : public BaseHook {
public:
    static void init(JNIEnv *env);
    static void setGuestContext(int32_t host_uid, int32_t own_buid, int32_t user_id, const char *map_path);
    static void clearGuestContext();
    static void updateUidMap(const char *map_path, const int32_t *pids, const int32_t *user_ids,
                             const int32_t *buids, uint32_t count);
};

#endif 
