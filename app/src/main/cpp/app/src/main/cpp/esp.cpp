#include <jni.h>
#include <android/log.h>
#include <cmath>
#include <cstdint>
#include <vector>

#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "SO2ESP", __VA_ARGS__)

struct Vec3 { float x, y, z; };

// Оффсеты IL2CPP — обновлять под версию игры (дамп через Il2CppDumper)
static constexpr uintptr_t OFF_LOCAL_PLAYER = 0x5A2C1F8;
static constexpr uintptr_t OFF_ENTITY_LIST  = 0x5A2C8A0;
static constexpr uintptr_t OFF_ENTITY_COUNT = 0x5A2C8A8;
static constexpr uintptr_t OFF_ENTITY_POS   = 0x8C;
static constexpr uintptr_t OFF_ENTITY_TEAM  = 0x94;
static constexpr uintptr_t OFF_ENTITY_HP    = 0x9C;
static constexpr uintptr_t OFF_CAMERA       = 0x4C;

struct EspEntry { float sx, sy; float dist; int hp; bool enemy; };

static std::vector<EspEntry> g_entries;

static Vec3 ReadVec3(uintptr_t addr) {
    Vec3 v{};
    memcpy(&v, reinterpret_cast<void*>(addr), sizeof(Vec3));
    return v;
}

static float* GetViewMatrix(uintptr_t base) {
    return reinterpret_cast<float*>(base + OFF_CAMERA);
}

static bool WorldToScreen(const Vec3& w, float* vm, float sw, float sh, float& ox, float& oy) {
    float clip[4];
    clip[0] = w.x * vm[0] + w.y * vm[4] + w.z * vm[8] + vm[12];
    clip[1] = w.x * vm[1] + w.y * vm[5] + w.z * vm[9] + vm[13];
    clip[2] = w.x * vm[2] + w.y * vm[6] + w.z * vm[10] + vm[14];
    clip[3] = w.x * vm[3] + w.y * vm[7] + w.z * vm[11] + vm[15];
    if (clip[3] < 0.01f) return false;
    float inv = 1.0f / clip[3];
    ox = (sw * 0.5f) + (clip[0] * inv) * (sw * 0.5f);
    oy = (sh * 0.5f) - (clip[1] * inv) * (sh * 0.5f);
    return ox > 0 && ox < sw && oy > 0 && oy < sh;
}

extern "C" JNIEXPORT void JNICALL
Java_com_eni_so2esp_OverlayService_updateEsp(JNIEnv*, jobject, jint sw, jint sh) {
    g_entries.clear();
    uintptr_t base = reinterpret_cast<uintptr_t>(/* база игры из maps */);
    auto* vm = GetViewMatrix(base);

    uintptr_t local = *reinterpret_cast<uintptr_t*>(base + OFF_LOCAL_PLAYER);
    int localTeam = *reinterpret_cast<int*>(local + OFF_ENTITY_TEAM);
    Vec3 localPos = ReadVec3(local + OFF_ENTITY_POS);

    uintptr_t list = *reinterpret_cast<uintptr_t*>(base + OFF_ENTITY_LIST);
    int count = *reinterpret_cast<int*>(base + OFF_ENTITY_COUNT);

    for (int i = 0; i < count && i < 64; ++i) {
        uintptr_t ent = *reinterpret_cast<uintptr_t*>(list + i * 8);
        if (!ent || ent == local) continue;

        Vec3 pos = ReadVec3(ent + OFF_ENTITY_POS);
        int team = *reinterpret_cast<int*>(ent + OFF_ENTITY_TEAM);
        int hp   = *reinterpret_cast<int*>(ent + OFF_ENTITY_HP);
        if (hp <= 0) continue;

        float sx, sy;
        if (!WorldToScreen(pos, vm, sw, sh, sx, sy)) continue;

        float dx = pos.x - localPos.x, dy = pos.y - localPos.y, dz = pos.z - localPos.z;
        float dist = sqrtf(dx*dx + dy*dy + dz*dz);

        g_entries.push_back({sx, sy, dist, hp, team != localTeam});
    }
}

extern "C" JNIEXPORT jint JNICALL
Java_com_eni_so2esp_OverlayService_getEntryCount(JNIEnv*, jobject) {
    return static_cast<jint>(g_entries.size());
}

extern "C" JNIEXPORT jfloatArray JNICALL
Java_com_eni_so2esp_OverlayService_getEntry(JNIEnv* env, jobject, jint i) {
    jfloatArray out = env->NewFloatArray(4);
    if (i < 0 || i >= (jint)g_entries.size()) return out;
    float buf[4] = { g_entries[i].sx, g_entries[i].sy,
                     g_entries[i].dist, (float)g_entries[i].hp };
    env->SetFloatArrayRegion(out, 0, 4, buf);
    return out;
}
