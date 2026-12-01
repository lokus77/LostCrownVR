// VR controllers as an Xbox pad, included by LostCrownVRNative.cpp. The XR thread reads the hand controllers through
// OpenXR actions (xr\LcXR.cpp, lcxr::GetPad); here XInput is hooked in every XInput DLL the game may use, so the game
// (Unity's Input System, through XInput) and the mod's own menu see them as the pad in slot 0. A real pad in slot 0
// keeps working: both are merged. Rumble sent to slot 0 goes to the controllers too.
// Once the controllers have been seen, slot 0 stays connected (neutral when the headset loses focus), so the game
// never sees the pad come and go.
#include <xinput.h>

namespace vrpad {

typedef DWORD(WINAPI* GetState_t)(DWORD, XINPUT_STATE*);
typedef DWORD(WINAPI* SetState_t)(DWORD, XINPUT_VIBRATION*);
typedef DWORD(WINAPI* GetCaps_t)(DWORD, DWORD, XINPUT_CAPABILITIES*);
struct CapsEx { XINPUT_CAPABILITIES caps; WORD vendorId, productId, versionNumber, unknown1; DWORD unknown2; };
typedef DWORD(WINAPI* GetCapsEx_t)(DWORD, DWORD, DWORD, CapsEx*);

// One set of originals per DLL: each hooked function calls its own DLL's original.
enum { kDlls = 3 };
static const char* const kDllNames[kDlls] = {"xinput1_4.dll", "xinput1_3.dll", "xinput9_1_0.dll"};
static GetState_t oGetState[kDlls], oGetStateEx[kDlls];
static SetState_t oSetState[kDlls];
static GetCaps_t oGetCaps[kDlls];
static GetCapsEx_t oGetCapsEx[kDlls];
static std::atomic<uint32_t> g_calls[kDlls];

static std::mutex g_mx;
static XINPUT_GAMEPAD g_last{}; static DWORD g_packet = 1;

// Slot 0 as the game should see it. realRes is the real pad's result; returns the result to hand back.
static DWORD Merge(DWORD realRes, XINPUT_STATE* s) {
    lcxr::Pad p;
    if (!lcxr::GetPad(&p)) return realRes;  // controllers never seen: slot 0 is only the real pad
    XINPUT_GAMEPAD g{};
    if (realRes == ERROR_SUCCESS) g = s->Gamepad;
    if (p.active) {
        g.wButtons |= p.buttons;
        g.bLeftTrigger = (std::max)(g.bLeftTrigger, p.lt); g.bRightTrigger = (std::max)(g.bRightTrigger, p.rt);
        auto pick = [](SHORT a, int16_t b) { return (SHORT)(abs(b) > abs(a) ? b : a); };
        g.sThumbLX = pick(g.sThumbLX, p.lx); g.sThumbLY = pick(g.sThumbLY, p.ly);
        g.sThumbRX = pick(g.sThumbRX, p.rx); g.sThumbRY = pick(g.sThumbRY, p.ry);
    }
    std::lock_guard<std::mutex> lk(g_mx);
    if (memcmp(&g, &g_last, sizeof g)) { g_last = g; g_packet++; }  // a new packet number for every change, as XInput does
    s->dwPacketNumber = g_packet; s->Gamepad = g;
    return ERROR_SUCCESS;
}
static bool PadSeen() { lcxr::Pad p; return lcxr::GetPad(&p); }

template <int D> static DWORD WINAPI hkGetState(DWORD i, XINPUT_STATE* s) {
    g_calls[D]++;
    DWORD r = oGetState[D](i, s);
    return (i == 0 && s) ? Merge(r, s) : r;
}
template <int D> static DWORD WINAPI hkGetStateEx(DWORD i, XINPUT_STATE* s) {  // ordinal 100: also reports the Guide button
    g_calls[D]++;
    DWORD r = oGetStateEx[D](i, s);
    return (i == 0 && s) ? Merge(r, s) : r;
}
static void FillCaps(XINPUT_CAPABILITIES* c) {
    memset(c, 0, sizeof *c);
    c->Type = XINPUT_DEVTYPE_GAMEPAD; c->SubType = XINPUT_DEVSUBTYPE_GAMEPAD;
    c->Gamepad.wButtons = 0xF3FF; c->Gamepad.bLeftTrigger = c->Gamepad.bRightTrigger = 0xFF;
    c->Gamepad.sThumbLX = c->Gamepad.sThumbLY = c->Gamepad.sThumbRX = c->Gamepad.sThumbRY = (SHORT)0xFFC0;
    c->Vibration.wLeftMotorSpeed = c->Vibration.wRightMotorSpeed = 0xFFFF;
}
template <int D> static DWORD WINAPI hkGetCaps(DWORD i, DWORD flags, XINPUT_CAPABILITIES* c) {
    DWORD r = oGetCaps[D](i, flags, c);
    if (i == 0 && c && r != ERROR_SUCCESS && PadSeen()) { FillCaps(c); r = ERROR_SUCCESS; }
    return r;
}
template <int D> static DWORD WINAPI hkGetCapsEx(DWORD a, DWORD i, DWORD flags, CapsEx* c) {  // ordinal 108 (xinput1_4)
    DWORD r = oGetCapsEx[D](a, i, flags, c);
    if (i == 0 && c && r != ERROR_SUCCESS && PadSeen()) {
        memset(c, 0, sizeof *c); FillCaps(&c->caps);
        c->vendorId = 0x045E; c->productId = 0x028E; c->versionNumber = 0x0114;  // an Xbox 360 pad
        r = ERROR_SUCCESS;
    }
    return r;
}
template <int D> static DWORD WINAPI hkSetState(DWORD i, XINPUT_VIBRATION* v) {
    DWORD r = oSetState[D](i, v);
    if (i == 0 && v && PadSeen()) {
        lcxr::SetRumble(v->wLeftMotorSpeed / 65535.0f, v->wRightMotorSpeed / 65535.0f);
        r = ERROR_SUCCESS;
    }
    return r;
}

static bool HookOne(HMODULE m, const char* dll, const char* name, LPCSTR proc, void* detour, void** orig) {
    void* f = (void*)GetProcAddress(m, proc);
    if (!f) return false;
    MH_STATUS a = MH_CreateHook(f, detour, orig), b = MH_EnableHook(f);
    bool ok = a == MH_OK && b == MH_OK;
    if (!ok) Log("CONTROLLERS hook %s!%s FAILED (%d, %d)", dll, name, (int)a, (int)b);
    return ok;
}
template <int D> static void HookDll() {
    HMODULE m = LoadLibraryA(kDllNames[D]);  // loaded now so the hooks are in place before the game's first call
    if (!m) { Log("CONTROLLERS %s not on this PC", kDllNames[D]); return; }
    int n = 0;
    n += HookOne(m, kDllNames[D], "XInputGetState", "XInputGetState", (void*)&hkGetState<D>, (void**)&oGetState[D]);
    n += HookOne(m, kDllNames[D], "XInputSetState", "XInputSetState", (void*)&hkSetState<D>, (void**)&oSetState[D]);
    n += HookOne(m, kDllNames[D], "XInputGetCapabilities", "XInputGetCapabilities", (void*)&hkGetCaps<D>, (void**)&oGetCaps[D]);
    if (D != 2) {  // the hidden exports are not in xinput9_1_0
        n += HookOne(m, kDllNames[D], "#100 (GetStateEx)", (LPCSTR)100, (void*)&hkGetStateEx<D>, (void**)&oGetStateEx[D]);
        n += HookOne(m, kDllNames[D], "#108 (GetCapabilitiesEx)", (LPCSTR)108, (void*)&hkGetCapsEx<D>, (void**)&oGetCapsEx[D]);
    }
    Log("CONTROLLERS %d XInput hooks in place in %s", n, kDllNames[D]);
}

static void Install() {
    if (!lcxr::ControllersOn()) { Log("CONTROLLERS off in the settings ([VR] Controllers=0): XInput not hooked"); return; }
    HookDll<0>(); HookDll<1>(); HookDll<2>();
}

// Called once from the main thread after a while: which XInput DLLs are polled, and how often (for the log). The mod's
// own menu polls xinput1_4 every frame, so the game's own use shows as calls beyond that.
static void LogUse() {
    std::string s;
    for (int d = 0; d < kDlls; d++) s += std::string(d ? ", " : "") + kDllNames[d] + " " + std::to_string(g_calls[d].load());
    Log("CONTROLLERS XInput state reads so far: %s (the mod's menu reads xinput1_4 once a frame)", s.c_str());
}

// ---------------------------------------------------------------- the pad inside Unity's Input System
// The game does not read pads through XInput (first headset test: no game reads at all), so the VR pad is also added to
// Unity's Input System as a device of its own: an XInputControllerWindows (Xbox pad, the same 12-byte state as XInput,
// button bits included), or a plain Gamepad if that layout is refused. Its state goes in every frame as a state event
// through the native event queue, as a real pad's would.
typedef Il2CppObject* (*AddDevice_t)(Il2CppObject*, Il2CppObject*, Il2CppObject*, MethodInfo*);
typedef void (*QueueInputEvent_t)(void*);
typedef double (*CurrentTime_t)();
static MethodInfo *mAddDevice, *mDeviceId;
static QueueInputEvent_t g_queue; static CurrentTime_t g_time;
static Il2CppObject* g_device; static int g_deviceId = -1; static bool g_gamepadLayout = false, g_gaveUp = false;
static uint32_t g_events = 0;
static double g_lastSentTime = 0; static int16_t g_lastSentLy = 0;
// Timing check (menus kept moving after one stick tap, 2026-12-01): is the pad's last event applied by the Input System?
static MethodInfo *mLastUpdate, *mStateNow, *mSettings, *mUpdateMode;
static void LogTiming() {
    if (!g_device) return;
    typedef double (*D0)(MethodInfo*); typedef double (*D1)(Il2CppObject*, MethodInfo*);
    double native = g_time ? g_time() : -1;
    double managed = mStateNow ? P<D0>(mStateNow)(mStateNow) : -1;
    double devLast = mLastUpdate ? P<D1>(mLastUpdate)(g_device, mLastUpdate) : -1;
    int mode = -1;
    if (mSettings && mUpdateMode) { Il2CppObject* st = P<Il2CppObject* (*)(MethodInfo*)>(mSettings)(mSettings); if (st) mode = P<int (*)(Il2CppObject*, MethodInfo*)>(mUpdateMode)(st, mUpdateMode); }
    Log("CONTROLLERS timing: native clock %.3f, Input System clock %.3f (offset %.3f), last event sent at %.3f native (stick Y %d), pad last updated %.3f Input System time, update mode %d",
        native, managed, native - managed, g_lastSentTime, g_lastSentLy, devLast, mode);
}

static MethodInfo* FindByParam(void* klass, const char* name, int argc, const char* paramHas) {
    void* it = nullptr;
    while (MethodInfo* m = il2cpp_class_get_methods(klass, &it)) {
        if (strcmp(il2cpp_method_get_name(m), name) || (int)il2cpp_method_get_param_count(m) != argc) continue;
        char* tn = il2cpp_type_get_name(il2cpp_method_get_param(m, 0));
        bool ok = tn && strstr(tn, paramHas) && !strchr(tn, '&');
        if (tn) il2cpp_free(tn);
        if (ok && m->methodPointer) return m;
    }
    return nullptr;
}
static constexpr int FourCC(char a, char b, char c, char d) { return (a << 24) | (b << 16) | (c << 8) | d; }
// Device commands (rumble, queries) for a device the managed side added go to the native backend, which never made
// it. The game ended itself (abort) a few seconds after the VR pad was added, so commands for the VR pad's id are
// answered here and never reach the native side: rumble goes to the controllers, everything else is "not supported".
typedef int64_t (*Ioctl_t)(int deviceId, int code, void* data, int size);
static Ioctl_t oIoctl;
static std::atomic<uint32_t> g_cmds{0};
static int64_t hkIoctl(int deviceId, int code, void* data, int size) {
    if (g_deviceId < 0 || deviceId != g_deviceId) return oIoctl(deviceId, code, data, size);
    uint32_t n = ++g_cmds;
    char cc[5] = {(char)(code >> 24), (char)(code >> 16), (char)(code >> 8), (char)code, 0};
    if (n <= 200) Log("CONTROLLERS command '%s' (%d bytes) for the VR pad answered by the mod", cc, size);
    if (code == FourCC('R', 'M', 'B', 'L') && data && size >= 16) {
        float low = *(float*)((uint8_t*)data + 8), high = *(float*)((uint8_t*)data + 12);
        lcxr::SetRumble(low, high);
        return 0;
    }
    return -1;  // InputDeviceCommand.GenericFailure: the managed side treats it as not supported
}
static void Bind() {
    if (void* io = il2cpp_resolve_icall("UnityEngineInternal.Input.NativeInputSystem::IOCTL")) {
        MH_STATUS a = MH_CreateHook(io, (void*)&hkIoctl, (void**)&oIoctl), b = MH_EnableHook(io);
        Log("CONTROLLERS hook NativeInputSystem::IOCTL (VR pad commands answered by the mod) %s", (a == MH_OK && b == MH_OK) ? "in place" : "FAILED");
        if (a != MH_OK || b != MH_OK) { g_gaveUp = true; return; }
    } else { Log("CONTROLLERS NativeInputSystem::IOCTL not found: the VR pad is not added to the game, it would not be safe"); g_gaveUp = true; return; }
    void* kIS = FindClass("UnityEngine.InputSystem", "InputSystem");
    void* kDev = FindClass("UnityEngine.InputSystem", "InputDevice");
    mAddDevice = kIS ? FindByParam(kIS, "AddDevice", 3, "String") : nullptr;
    mDeviceId = kDev ? FindMethod(kDev, "get_deviceId", 0) : nullptr;
    mLastUpdate = kDev ? FindMethod(kDev, "get_lastUpdateTime", 0) : nullptr;
    void* kState = FindClass("UnityEngine.InputSystem.LowLevel", "InputState");
    mStateNow = kState ? FindMethod(kState, "get_currentTime", 0) : nullptr;
    mSettings = kIS ? FindMethod(kIS, "get_settings", 0) : nullptr;
    void* kSet = FindClass("UnityEngine.InputSystem", "InputSettings");
    mUpdateMode = kSet ? FindMethod(kSet, "get_updateMode", 0) : nullptr;
    g_queue = (QueueInputEvent_t)il2cpp_resolve_icall("UnityEngineInternal.Input.NativeInputSystem::QueueInputEvent");
    g_time = (CurrentTime_t)il2cpp_resolve_icall("UnityEngineInternal.Input.NativeInputSystem::get_currentTime");
    Log("CONTROLLERS Input System: AddDevice %s, deviceId %s, QueueInputEvent %s, currentTime %s", mAddDevice ? "found" : "MISSING",
        mDeviceId ? "found" : "MISSING", g_queue ? "found" : "MISSING", g_time ? "found" : "missing (time 0)");
    if (!mAddDevice || !mDeviceId || !g_queue) g_gaveUp = true;
}
// A managed exception (unknown layout) comes up as a C++ exception: caught here instead of ending the game.
static Il2CppObject* AddCall(Il2CppObject* layout, Il2CppObject* name) {
    __try { return ((AddDevice_t)mAddDevice->methodPointer)(layout, name, nullptr, mAddDevice); }
    __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
}
static Il2CppObject* TryAdd(const char* layout) { return AddCall(il2cpp_string_new(layout), il2cpp_string_new("LostCrownVR controllers")); }

// Added with a description like the one Unity's native XInput backend gives a real pad (interface XInput, capabilities
// JSON with the XInput user index): the game reads it (PlayerInputDevice.GetMotionDeviceIdWindows threw on the VR pad
// added by layout name only, and gameplay ignored that pad). The description's fields are found by name.
typedef Il2CppObject* (*AddDesc_t)(void* descCopy, MethodInfo*);
static Il2CppObject* DescCall(MethodInfo* m, void* desc) {
    __try { return ((AddDesc_t)m->methodPointer)(desc, m); }
    __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
}
static Il2CppObject* AddByDescription() {
    void* kIS = FindClass("UnityEngine.InputSystem", "InputSystem");
    void* kDesc = FindClass("UnityEngine.InputSystem.Layouts", "InputDeviceDescription");
    MethodInfo* m = kIS ? FindByParam(kIS, "AddDevice", 1, "InputDeviceDescription") : nullptr;
    if (!m || !kDesc) { Log("CONTROLLERS AddDevice(InputDeviceDescription) not found"); return nullptr; }
    static const struct { const char* field; const char* value; } kVals[] = {
        {"m_InterfaceName", "XInput"}, {"m_Manufacturer", "Microsoft"}, {"m_Product", "Xbox Controller"}, {"m_Serial", "LostCrownVR"},
        {"m_Capabilities", "{\"userIndex\":0,\"type\":1,\"subType\":1,\"flags\":0,\"gamepad\":{\"buttons\":62463,\"leftTrigger\":255,\"rightTrigger\":255,"
                           "\"leftStickX\":-64,\"leftStickY\":-64,\"rightStickX\":-64,\"rightStickY\":-64},\"vibration\":{\"leftMotor\":65535,\"rightMotor\":65535}}"},
    };
    alignas(16) uint8_t desc[128] = {};
    for (auto& v : kVals) {
        void* f = il2cpp_class_get_field_from_name(kDesc, v.field);
        int off = f ? (int)il2cpp_field_get_offset(f) - 16 : -1;  // value type: the offset counts an object header
        if (off < 0 || off + 8 > (int)sizeof desc) { Log("CONTROLLERS InputDeviceDescription.%s not found (offset %d)", v.field, off); return nullptr; }
        *(Il2CppObject**)(desc + off) = il2cpp_string_new(v.value);
    }
    Il2CppObject* d = DescCall(m, desc);
    if (!d) Log("CONTROLLERS AddDevice(description) refused");
    return d;
}

static bool AddDevice() {
    g_device = AddByDescription();
    if (g_device) Log("CONTROLLERS VR pad added with an XInput description (layout %s)", ClassName(g_device));
    if (!g_device) g_device = TryAdd("XInputControllerWindows");
    if (!g_device) { Log("CONTROLLERS XInputControllerWindows layout refused, trying Gamepad"); g_device = TryAdd("Gamepad"); g_gamepadLayout = true; }
    if (!g_device) { Log("CONTROLLERS could not add a pad to the Input System: VR controllers reach the mod menu only"); g_gaveUp = true; return false; }
    Keep(g_device);
    g_deviceId = P<int (*)(Il2CppObject*, MethodInfo*)>(mDeviceId)(g_device, mDeviceId);
    Log("CONTROLLERS added to the game's Input System as %s, device id %d", g_gamepadLayout ? "Gamepad" : "XInputControllerWindows", g_deviceId);
    return true;
}
#pragma pack(push, 1)
struct EventXinp { int type; uint16_t size, deviceId; int eventId; double time; int format; XINPUT_GAMEPAD state; };
struct GpadState { uint32_t buttons; float lx, ly, rx, ry, lt, rt; };
struct EventGpad { int type; uint16_t size, deviceId; int eventId; double time; int format; GpadState state; };
#pragma pack(pop)
static_assert(sizeof(EventXinp) == 36 && sizeof(EventGpad) == 52, "state event layout");

// Main thread, once a frame.
static void Update() {
    if (g_gaveUp || g_set.controllers != 2) return;  // 2: the pad inside the Input System (experimental); 1 is the keyboard (VrKeys.inc)
    lcxr::Pad p;
    if (!lcxr::GetPad(&p)) return;  // no controller seen yet: no device
    if (!g_device && !AddDevice()) return;
    // Only a changed state is sent, as the native XInput backend does: the game's pass-through actions act on every
    // event, so a held stick sent every frame moved its menus once a frame (headset test 2026-12-01).
    static lcxr::Pad sent; static bool sentOnce = false;
    if (!p.active) p = lcxr::Pad{};
    // At rest the neutral state is sent again every 15 frames, so a release the game missed cannot leave it stuck
    // (one stick tap kept its menu moving, 2026-12-01); a repeated neutral event moves nothing.
    static int sinceSent = 0;
    bool same = sentOnce && !memcmp(&p.buttons, &sent.buttons, sizeof(lcxr::Pad) - offsetof(lcxr::Pad, buttons));
    bool neutral = !p.buttons && !p.lt && !p.rt && !p.lx && !p.ly && !p.rx && !p.ry;
    if (same && !(neutral && ++sinceSent >= 15)) return;
    sent = p; sentOnce = true; sinceSent = 0;
    double t = g_time ? g_time() : 0;
    if (!g_gamepadLayout) {
        EventXinp e{FourCC('S', 'T', 'A', 'T'), (uint16_t)sizeof(EventXinp), (uint16_t)g_deviceId, 0, t, FourCC('X', 'I', 'N', 'P'), {}};
        e.state.wButtons = p.buttons; e.state.bLeftTrigger = p.lt; e.state.bRightTrigger = p.rt;
        e.state.sThumbLX = p.lx; e.state.sThumbLY = p.ly; e.state.sThumbRX = p.rx; e.state.sThumbRY = p.ry;
        g_queue(&e);
    } else {
        EventGpad e{FourCC('S', 'T', 'A', 'T'), (uint16_t)sizeof(EventGpad), (uint16_t)g_deviceId, 0, t, FourCC('G', 'P', 'A', 'D'), {}};
        if (p.active) {  // XInput bits to Gamepad bits (DpadUp 0 ... North 4, East 5, South 6, West 7 ... Start 12, Select 13)
            static const struct { uint16_t x; int bit; } map[] = {{0x0001, 0}, {0x0002, 1}, {0x0004, 2}, {0x0008, 3}, {0x8000, 4}, {0x2000, 5}, {0x1000, 6},
                {0x4000, 7}, {0x0040, 8}, {0x0080, 9}, {0x0100, 10}, {0x0200, 11}, {0x0010, 12}, {0x0020, 13}};
            for (auto& m : map) if (p.buttons & m.x) e.state.buttons |= 1u << m.bit;
            e.state.lx = p.lx / 32767.0f; e.state.ly = p.ly / 32767.0f; e.state.rx = p.rx / 32767.0f; e.state.ry = p.ry / 32767.0f;
            e.state.lt = p.lt / 255.0f; e.state.rt = p.rt / 255.0f;
        }
        g_queue(&e);
    }
    g_events++; g_lastSentTime = t; g_lastSentLy = p.ly;
}

}  // namespace vrpad
