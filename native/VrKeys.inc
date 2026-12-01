// VR controllers as the keyboard ([VR] Controllers=1, the default), included by LostCrownVRNative.cpp after VrPad.inc.
// The game ignored or mis-read a pad added to its Input System (menus kept scrolling after one stick tap, gameplay did
// not react: headset tests 2026-12-01), so the controllers press the keys the game itself binds instead. The game's
// Input System action assets are read (ToJson); for every action with both a pad and a keyboard binding, the pad
// control is tied to that key. Only actions in the game's currently enabled action maps count, so a button means
// Enter in a menu and Space in play if that is how the game binds it. Keys are real key presses (SendInput), sent only
// while the game window has the focus and the mod menu is closed. The asset dump goes to LostCrownVR\bindings.json.

#include <map>

namespace vrkeys {

// Pad controls the VR pad can produce.
enum Ctl { South, East, West, North, LB, RB, LT, RT, Start, Select, LS, RS,
           DUp, DDown, DLeft, DRight, LUp, LDown, LLeft, LRight, RUp, RDown, RLeft, RRight, CtlCount };
static const char* const kCtlNames[CtlCount] = {"A", "B", "X", "Y", "LB", "RB", "LT", "RT", "Start", "Back", "L3", "R3",
    "Dpad up", "Dpad down", "Dpad left", "Dpad right", "Left stick up", "Left stick down", "Left stick left", "Left stick right",
    "Right stick up", "Right stick down", "Right stick left", "Right stick right"};

struct Tie { std::string map, action; WORD vk; std::string key; };
static std::vector<Tie> g_ties[CtlCount];
static bool g_ready = false; static double g_nextTry = 0; static int g_tries = 0;
static std::set<std::string> g_enabled;  // "map/action" of the game's enabled actions
static bool g_down[256];                 // keys this module holds down
static MethodInfo *mActName, *mActMap, *mMapName;

// In play (the game's Gameplay action map) each VR button can do another pad button's job: [Controls] in
// LostCrownVR.ini, e.g. B=X means the VR B button does what the pad's X does in play. Menus keep the pad's own layout
// (B goes back). Defaults (the player's layout from headset tests, 2026-12-01): A jumps, B swings the sword (pad X),
// X shoots (pad Y), Y uses the space powers (pad LB), left grip drinks a potion (pad dpad up, Q), right grip dodges / slides
// (pad RT, Shift), left trigger warps (pad B), right trigger guards (pad LT).
static int g_play[CtlCount];
// The VR buttons that can be given another job (A B X Y, grips, triggers), and the pad jobs they can take: the 8 above
// plus the dpad, which the Touch controllers do not have (potion, vision...).
static const int kRemappable[] = {South, East, West, North, LB, RB, LT, RT};
static const char* const kIniNames[] = {"A", "B", "X", "Y", "LB", "RB", "LT", "RT"};
static const int kRoleCtls[] = {South, East, West, North, LB, RB, LT, RT, DUp, DDown, DLeft, DRight};
static const char* const kRoleNames[] = {"A", "B", "X", "Y", "LB", "RB", "LT", "RT", "DUP", "DDOWN", "DLEFT", "DRIGHT"};
static const int kRoles = 12;
static const char* const kDefaults[] = {"A", "X", "Y", "LB", "DUP", "RT", "B", "LT"};
static bool g_remapLoaded = false;
static void LoadRemap() {
    g_remapLoaded = true;
    for (int c = 0; c < CtlCount; c++) g_play[c] = c;
    std::wstring ini = IniPath(); std::string list;
    for (int i = 0; i < 8; i++) {
        wchar_t key[8], def[8], val[16]; swprintf_s(key, L"%hs", kIniNames[i]); swprintf_s(def, L"%hs", kDefaults[i]);
        GetPrivateProfileStringW(L"Controls", key, def, val, 16, ini.c_str());
        WritePrivateProfileStringW(L"Controls", key, val, ini.c_str());  // written back so the player sees and can change them
        char v[16]; WideCharToMultiByte(CP_ACP, 0, val, -1, v, 16, nullptr, nullptr);
        for (int j = 0; j < kRoles; j++) if (!_stricmp(v, kRoleNames[j])) g_play[kRemappable[i]] = kRoleCtls[j];
        list += std::string(" ") + kIniNames[i] + "=" + kCtlNames[g_play[kRemappable[i]]];
    }
    Log("KEYS in play the VR buttons do the pad's:%s ([Controls] in LostCrownVR.ini)", list.c_str());
}

// For the mod menu's VR CONTROLS tab (Menu.inc). i and j index kIniNames: the VR button, and the pad button whose job
// it does in play.
static int RoleCount() { return kRoles; }
static bool g_iconsDirty = false;  // the game's button prompts must be redrawn (the layout changed)
// The VR button that does a pad job in play (for the game's prompts): face buttons first, -1 if none does it.
static int VrButtonFor(int roleCtl) {
    if (!g_remapLoaded) LoadRemap();
    for (int i = 0; i < 8; i++) if (g_play[kRemappable[i]] == roleCtl) return kRemappable[i];
    return -1;
}
static int PlayRole(int i) {
    if (!g_remapLoaded) LoadRemap();
    for (int j = 0; j < kRoles; j++) if (g_play[kRemappable[i]] == kRoleCtls[j]) return j;
    return i;
}
static void SetPlayRole(int i, int j) {
    if (!g_remapLoaded) LoadRemap();
    g_play[kRemappable[i]] = kRoleCtls[j];
    wchar_t key[8], val[8]; swprintf_s(key, L"%hs", kIniNames[i]); swprintf_s(val, L"%hs", kRoleNames[j]);
    WritePrivateProfileStringW(L"Controls", key, val, IniPath().c_str());
    Log("KEYS menu: in play the VR %s button now does the pad's %s", kIniNames[i], kRoleNames[j]);
    g_iconsDirty = true;
}
static void ResetRemap() {
    for (int i = 0; i < 8; i++) {
        wchar_t key[8], val[8]; swprintf_s(key, L"%hs", kIniNames[i]); swprintf_s(val, L"%hs", kDefaults[i]);
        WritePrivateProfileStringW(L"Controls", key, val, IniPath().c_str());
    }
    LoadRemap();
    g_iconsDirty = true;
}
// The job: the game's own action names for that pad button in play, once its bindings are read.
static void RoleText(int j, char* out, size_t n) {
    static const struct { const char* en; const char* es; } names[] = {
        {"Jump", "Saltar"}, {"Attack", "Espada"}, {"RangedAttack", "Disparo"}, {"Guard", "Bloquear"}, {"Dodge", "Deslizar"},
        {"Warp", "Teletransporte"}, {"Potion", "Poción"}, {"Vision", "Visión"}, {"SpacePowers", "Poderes"}, {"OpenMenu", "Menú"},
        {"OpenMap", "Mapa"}, {"Clairvoyance", "Clarividencia"}, {"ToggleHighContrast", "Alto contraste"},
    };
    std::string acts;
    for (auto& t : g_ties[kRoleCtls[j]]) {
        if (t.map != "Gameplay" || t.action.rfind("Focus", 0) == 0) continue;
        std::string a = t.action;
        if (g_set.lang == 1) for (auto& e : names) if (a == e.en) a = e.es;
        if (acts.find(a) != std::string::npos) continue;
        if (!acts.empty()) acts += ", ";
        acts += a;
    }
    if (acts.size() > 26) acts = acts.substr(0, 24) + "..";
    static const char* const shown[] = {"A", "B", "X", "Y", "LB", "RB", "LT", "RT", "dpad up", "dpad down", "dpad left", "dpad right"};
    static const char* const shownEs[] = {"A", "B", "X", "Y", "LB", "RB", "LT", "RT", "cruceta arriba", "cruceta abajo", "cruceta izq.", "cruceta der."};
    const char* pad = g_set.lang == 1 ? "mando" : "pad"; const char* b = g_set.lang == 1 ? shownEs[j] : shown[j];
    if (acts.empty()) sprintf_s(out, n, "%s %s", pad, b);
    else sprintf_s(out, n, "%s (%s %s)", acts.c_str(), pad, b);
}

// Unity key control names (<Keyboard>/...) to virtual keys.
static WORD Vk(const std::string& k) {
    if (k == "mouse:leftButton") return VK_LBUTTON;
    if (k == "mouse:rightButton") return VK_RBUTTON;
    if (k == "mouse:middleButton") return VK_MBUTTON;
    if (k.size() == 1 && isalpha((unsigned char)k[0])) return (WORD)toupper((unsigned char)k[0]);
    if (k.size() == 1 && isdigit((unsigned char)k[0])) return (WORD)k[0];
    if (k.size() >= 2 && k[0] == 'f' && isdigit((unsigned char)k[1])) { int n = atoi(k.c_str() + 1); if (n >= 1 && n <= 12) return (WORD)(VK_F1 + n - 1); }
    if (k.rfind("numpad", 0) == 0 && k.size() == 7 && isdigit((unsigned char)k[6])) return (WORD)(VK_NUMPAD0 + k[6] - '0');
    static const struct { const char* n; WORD vk; } t[] = {
        {"space", VK_SPACE}, {"enter", VK_RETURN}, {"numpadEnter", VK_RETURN}, {"escape", VK_ESCAPE}, {"tab", VK_TAB}, {"backspace", VK_BACK},
        {"leftShift", VK_LSHIFT}, {"rightShift", VK_RSHIFT}, {"shift", VK_LSHIFT}, {"leftCtrl", VK_LCONTROL}, {"rightCtrl", VK_RCONTROL}, {"ctrl", VK_LCONTROL},
        {"leftAlt", VK_LMENU}, {"rightAlt", VK_RMENU}, {"alt", VK_LMENU}, {"upArrow", VK_UP}, {"downArrow", VK_DOWN}, {"leftArrow", VK_LEFT},
        {"rightArrow", VK_RIGHT}, {"insert", VK_INSERT}, {"delete", VK_DELETE}, {"home", VK_HOME}, {"end", VK_END}, {"pageUp", VK_PRIOR},
        {"pageDown", VK_NEXT}, {"capsLock", VK_CAPITAL}, {"comma", VK_OEM_COMMA}, {"period", VK_OEM_PERIOD}, {"slash", VK_OEM_2},
        {"semicolon", VK_OEM_1}, {"quote", VK_OEM_7}, {"leftBracket", VK_OEM_4}, {"rightBracket", VK_OEM_6}, {"backslash", VK_OEM_5},
        {"minus", VK_OEM_MINUS}, {"equals", VK_OEM_PLUS}, {"backquote", VK_OEM_3},
    };
    for (auto& e : t) if (k == e.n) return e.vk;
    return 0;
}

// A pad binding path (any pad layout) to the controls it stands for; part = composite part name of the keyboard side.
static void PadCtls(std::string p, std::vector<Ctl>& out) {
    size_t gt = p.find('>');
    if (p.empty() || p[0] != '<' || gt == std::string::npos) return;
    std::string dev = p.substr(1, gt - 1);
    if (dev.find("Gamepad") == std::string::npos && dev.find("XInput") == std::string::npos) return;
    p = p.substr(gt + 2);
    static const struct { const char* path; Ctl c; } t[] = {
        {"buttonSouth", South}, {"buttonEast", East}, {"buttonWest", West}, {"buttonNorth", North}, {"a", South}, {"b", East}, {"x", West}, {"y", North},
        {"leftShoulder", LB}, {"rightShoulder", RB}, {"leftTrigger", LT}, {"rightTrigger", RT}, {"start", Start}, {"select", Select},
        {"leftStickPress", LS}, {"rightStickPress", RS}, {"dpad/up", DUp}, {"dpad/down", DDown}, {"dpad/left", DLeft}, {"dpad/right", DRight},
        {"leftStick/up", LUp}, {"leftStick/down", LDown}, {"leftStick/left", LLeft}, {"leftStick/right", LRight},
        {"rightStick/up", RUp}, {"rightStick/down", RDown}, {"rightStick/left", RLeft}, {"rightStick/right", RRight},
    };
    for (auto& e : t) if (p == e.path) { out.push_back(e.c); return; }
}
// Whole sticks and the dpad: which control each keyboard composite part goes with.
static int StickPart(const std::string& padPath, const std::string& part) {
    bool left = padPath.find("leftStick") != std::string::npos, right = padPath.find("rightStick") != std::string::npos, dpad = padPath.find("dpad") != std::string::npos;
    if (!left && !right && !dpad) return -1;
    Ctl up = left ? LUp : right ? RUp : DUp, down = left ? LDown : right ? RDown : DDown, l = left ? LLeft : right ? RLeft : DLeft, r = left ? LRight : right ? RRight : DRight;
    bool x = padPath.size() > 2 && padPath.compare(padPath.size() - 2, 2, "/x") == 0, y = padPath.size() > 2 && padPath.compare(padPath.size() - 2, 2, "/y") == 0;
    if (part == "up") return up; if (part == "down") return down; if (part == "left") return l; if (part == "right") return r;
    if (part == "negative") return y ? down : x ? l : -1;
    if (part == "positive") return y ? up : x ? r : -1;
    return -1;
}

// Minimal reading of the action asset JSON: "maps":[{"name":..., "bindings":[{...}, ...]}]. Binding objects hold no
// nested objects, so each runs from '{' to the next '}'.
static std::string Field(const std::string& obj, const char* name) {
    std::string k = std::string("\"") + name + "\"";
    size_t at = obj.find(k); if (at == std::string::npos) return "";
    at = obj.find(':', at); if (at == std::string::npos) return "";
    at = obj.find_first_not_of(" \t\r\n", at + 1); if (at == std::string::npos) return "";
    if (obj[at] == '"') { size_t e = obj.find('"', at + 1); return e == std::string::npos ? "" : obj.substr(at + 1, e - at - 1); }
    size_t e = obj.find_first_of(",}\r\n", at); return obj.substr(at, e - at);
}
struct Bin { std::string path, action, name; bool composite, part; };
static int ReadAsset(const std::string& js) {
    int ties = 0;
    for (size_t m = js.find("\"bindings\""); m != std::string::npos; m = js.find("\"bindings\"", m + 1)) {
        // The map's name: the last "name" before this "bindings" at map level (maps list actions first, then bindings).
        size_t mapStart = js.rfind("\"actions\"", m);
        std::string mapName = "?";
        if (mapStart != std::string::npos) { size_t nb = js.rfind("\"name\"", mapStart); if (nb != std::string::npos) mapName = Field(js.substr(nb, 200), "name"); }
        size_t open = js.find('[', m), close = open == std::string::npos ? std::string::npos : js.find(']', open);
        if (close == std::string::npos) break;
        std::vector<Bin> bins;
        for (size_t o = js.find('{', open); o != std::string::npos && o < close; o = js.find('{', o + 1)) {
            size_t e = js.find('}', o); if (e == std::string::npos || e > close) break;
            std::string ob = js.substr(o, e - o + 1);
            bins.push_back({Field(ob, "path"), Field(ob, "action"), Field(ob, "name"), Field(ob, "isComposite") == "true", Field(ob, "isPartOfComposite") == "true"});
        }
        // Per action: its pad paths, its plain keys, and its keyboard composite parts.
        std::map<std::string, std::vector<std::string>> pads, keys;
        std::map<std::string, std::vector<std::pair<std::string, std::string>>> parts;
        for (auto& b : bins) {
            if (b.composite) continue;
            bool mouse = b.path.rfind("<Mouse>/", 0) == 0 && b.path.find("Button") != std::string::npos;
            if (b.path.rfind("<Keyboard>/", 0) == 0 || mouse) {
                std::string k = mouse ? "mouse:" + b.path.substr(8) : b.path.substr(11);
                if (b.part) parts[b.action].push_back({b.name, k}); else keys[b.action].push_back(k);
            } else if (!b.part) pads[b.action].push_back(b.path);
        }
        for (auto& [act, list] : pads) {
            for (auto& pp : list) {
                std::vector<Ctl> cs; PadCtls(pp, cs);
                auto tie = [&](int c, const std::string& key) {
                    WORD vk = Vk(key); if (!vk || c < 0) return;
                    for (auto& t : g_ties[c]) if (t.map == mapName && t.action == act && t.vk == vk) return;
                    g_ties[c].push_back({mapName, act, vk, key}); ties++;
                };
                if (!cs.empty() && !keys[act].empty()) for (Ctl c : cs) tie(c, keys[act][0]);
                for (auto& [part, key] : parts[act]) tie(StickPart(pp, part), key);
            }
        }
        m = close;
    }
    return ties;
}

static void Load() {
    void* kAsset = FindClass("UnityEngine.InputSystem", "InputActionAsset");
    MethodInfo* mAll = FindMethod(FindClass("UnityEngine", "Resources"), "FindObjectsOfTypeAll", 1, "System.Type");
    MethodInfo* mJson = kAsset ? FindMethod(kAsset, "ToJson", 0) : nullptr;
    void* kAct = FindClass("UnityEngine.InputSystem", "InputAction");
    void* kMap = FindClass("UnityEngine.InputSystem", "InputActionMap");
    mActName = kAct ? FindMethod(kAct, "get_name", 0) : nullptr;
    mActMap = kAct ? FindMethod(kAct, "get_actionMap", 0) : nullptr;
    mMapName = kMap ? FindMethod(kMap, "get_name", 0) : nullptr;
    if (!kAsset || !mAll || !mJson || !mActName || !mActMap || !mMapName) { Log("KEYS game bindings not readable: VR controllers reach the mod menu only"); g_tries = 99; return; }
    Il2CppArray* all = P<Il2CppArray* (*)(Il2CppObject*, MethodInfo*)>(mAll)(TypeOf(kAsset), mAll);
    for (auto& t : g_ties) t.clear();
    std::string dump = "[\n";
    int ties = 0, assets = all ? (int)all->max_length : 0;
    for (int i = 0; i < assets; i++) {
        Il2CppStr* st = (Il2CppStr*)GetObj(mJson, (Il2CppObject*)all->data[i]);
        std::string js; for (int k = 0; st && k < st->len; k++) js += st->c[k] < 128 ? (char)st->c[k] : '?';
        ties += ReadAsset(js);
        dump += (i ? ",\n" : "") + js;
    }
    dump += "\n]\n";
    if (FILE* f = _wfopen((g_gameDir + L"LostCrownVR\\bindings.json").c_str(), L"wb")) { fwrite(dump.data(), 1, dump.size(), f); fclose(f); }
    Log("KEYS %d action asset(s) read (saved to LostCrownVR\\bindings.json), %d pad-to-key ties", assets, ties);
    for (int c = 0; c < CtlCount; c++) {
        std::string l; for (auto& t : g_ties[c]) l += " " + t.map + "/" + t.action + "=" + t.key;
        if (!l.empty()) Log("KEYS %-17s ->%s", kCtlNames[c], l.c_str());
    }
    g_ready = ties > 0;
    LoadRemap();
}

static void ReadEnabled() {
    g_enabled.clear();
    if (!mListEnabledActions) return;
    Il2CppObject* list = P<Il2CppObject* (*)(MethodInfo*)>(mListEnabledActions)(mListEnabledActions);
    if (!list) return;
    Il2CppArray* items = Fld<Il2CppArray*>(list, oListItems); int n = Fld<int>(list, oListSize);
    for (int i = 0; i < n; i++) {
        Il2CppObject* a = (Il2CppObject*)items->data[i];
        Il2CppObject* map = GetObj(mActMap, a);
        g_enabled.insert((map ? Str(GetObj(mMapName, map)) : std::string("?")) + "/" + Str(GetObj(mActName, a)));
    }
}

// A mouse button goes to the window under the cursor: pressed only when that is the game's, released always.
static bool CursorOnGame() {
    POINT pt; if (!GetCursorPos(&pt)) return false;
    HWND w = WindowFromPoint(pt); DWORD pid = 0; if (w) GetWindowThreadProcessId(w, &pid);
    return pid == GetCurrentProcessId();
}
static void Key(WORD vk, bool down) {
    if (g_down[vk] == down) return;
    if (vk == VK_LBUTTON || vk == VK_RBUTTON || vk == VK_MBUTTON) {
        if (down && !CursorOnGame()) { static int warned = 0; if (warned++ < 3) Log("KEYS mouse button not pressed: the cursor is not over the game window"); return; }
        g_down[vk] = down;
        INPUT in{}; in.type = INPUT_MOUSE;
        in.mi.dwFlags = vk == VK_LBUTTON ? (down ? MOUSEEVENTF_LEFTDOWN : MOUSEEVENTF_LEFTUP) : vk == VK_RBUTTON ? (down ? MOUSEEVENTF_RIGHTDOWN : MOUSEEVENTF_RIGHTUP)
                                         : (down ? MOUSEEVENTF_MIDDLEDOWN : MOUSEEVENTF_MIDDLEUP);
        SendInput(1, &in, sizeof in);
        return;
    }
    g_down[vk] = down;
    INPUT in{}; in.type = INPUT_KEYBOARD; in.ki.wVk = vk; in.ki.wScan = (WORD)MapVirtualKeyW(vk, MAPVK_VK_TO_VSC);
    in.ki.dwFlags = (down ? 0 : KEYEVENTF_KEYUP);
    switch (vk) { case VK_UP: case VK_DOWN: case VK_LEFT: case VK_RIGHT: case VK_INSERT: case VK_DELETE: case VK_HOME: case VK_END:
                  case VK_PRIOR: case VK_NEXT: case VK_RCONTROL: case VK_RMENU: in.ki.dwFlags |= KEYEVENTF_EXTENDEDKEY; }
    SendInput(1, &in, sizeof in);
}
static void ReleaseAll() { for (int k = 0; k < 256; k++) if (g_down[k]) Key((WORD)k, false); }

// Main thread, once a frame.
static void Update(double now) {
    if (g_set.controllers != 1) return;
    lcxr::Pad p;
    if (!lcxr::GetPad(&p)) return;
    if (!g_ready) {
        if (g_tries >= 6 || now < g_nextTry) return;
        g_tries++; g_nextTry = now + 10; Load();  // assets may load late: tried again every 10 s, 6 times
        if (!g_ready) return;
    }
    if (menu::g_open || menu::g_block || !p.active || !menu::OurWindowFocused()) { ReleaseAll(); return; }
    static uint32_t frame = 0;
    if ((frame++ % 10) == 0) ReadEnabled();
    // Pad state to controls, sticks with a little hysteresis so a stick near the threshold does not flicker.
    static bool held[CtlCount];
    auto axis = [](int v, bool was) { return was ? v > 11000 : v > 16000; };
    bool now_[CtlCount] = {};
    uint16_t b = p.buttons;
    now_[South] = b & 0x1000; now_[East] = b & 0x2000; now_[West] = b & 0x4000; now_[North] = b & 0x8000;
    now_[LB] = b & 0x0100; now_[RB] = b & 0x0200; now_[Start] = b & 0x0010; now_[Select] = b & 0x0020;
    now_[LS] = b & 0x0040; now_[RS] = b & 0x0080; now_[DUp] = b & 0x0001; now_[DDown] = b & 0x0002; now_[DLeft] = b & 0x0004; now_[DRight] = b & 0x0008;
    now_[LT] = p.lt > (held[LT] ? 64 : 128); now_[RT] = p.rt > (held[RT] ? 64 : 128);
    now_[LUp] = axis(p.ly, held[LUp]); now_[LDown] = axis(-p.ly, held[LDown]); now_[LLeft] = axis(-p.lx, held[LLeft]); now_[LRight] = axis(p.lx, held[LRight]);
    now_[RUp] = axis(p.ry, held[RUp]); now_[RDown] = axis(-p.ry, held[RDown]); now_[RLeft] = axis(-p.rx, held[RLeft]); now_[RRight] = axis(p.rx, held[RRight]);
    // Keys of the enabled Gameplay actions: another map (Menu, enabled in play too) must not press one of these for a
    // different job (the Menu map ties the left stick to the arrows too, which turn the camera in play, 2026-12-01).
    bool gpKey[256] = {};
    for (int c = 0; c < CtlCount; c++) for (auto& t : g_ties[c]) if (t.map == "Gameplay" && g_enabled.count(t.map + "/" + t.action)) gpKey[t.vk] = true;
    bool want[256] = {}, wantGp[256] = {};
    for (int c = 0; c < CtlCount; c++) {
        held[c] = now_[c];
        if (!now_[c]) continue;
        for (auto& t : g_ties[g_play[c]]) if (t.map == "Gameplay" && g_enabled.count(t.map + "/" + t.action)) want[t.vk] = wantGp[t.vk] = true;
    }
    for (int c = 0; c < CtlCount; c++) {
        if (!now_[c]) continue;
        for (auto& t : g_ties[c]) if (t.map != "Gameplay" && g_enabled.count(t.map + "/" + t.action) && (!gpKey[t.vk] || wantGp[t.vk])) want[t.vk] = true;
    }
    for (int k = 1; k < 256; k++) if (want[k] != g_down[k]) Key((WORD)k, want[k]);
}

}  // namespace vrkeys
