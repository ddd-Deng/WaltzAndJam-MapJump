#pragma once
#include "landing.hpp"
#include "hint.hpp"
struct Request {
    Target target, origin;
    ULONGLONG expires, after;
    bool changing = false, restore = false;
};
static optional<Request> pending;
static optional<Target> back;
static int backSlot = -1;
static bool enabled = false;
void initJump() {
    loadAtlas();
    enabled = true;
}
void onError() {
    pending.reset();
    hint(tr(L"传送未完成，请查看 MapJump.log", L"Jump failed. See MapJump.log."));
}
int levelID(Obj gm) {
    return field<int>(call(gm, "get__MainLevel"), "LevelID");
}
void switchRoom(Obj room, int on) {
    call(room, "SetReservedTurnOnOff", {&on});
    call(room, "ProcessReservedTurnOnOff");
}
Obj resolveRoom(Obj gm, const string& id) {
    Obj room = call(gm, "GetSubLevel", {string_new(id.c_str())});
    if (room)
        return room;
    // Some map pieces use the name of a marker nested inside the room.
    Obj root = call(call(gm, "get__MainLevel"), "get_gameObject");
    bool include = true;
    Obj t = type_get_object(class_get_type(cls("GMapPiece")));
    Obj list = invoke(core("GameObject"), root, "GetComponentsInChildren", {t, &include}, "Type");
    for (size_t i = 0; list && i < array_length(list); i++) {
        Obj marker = static_cast<Obj*>(list)[4 + i];
        if (str(call(marker, "get_MapPieceID")) != id)
            continue;
        Obj subType = type_get_object(class_get_type(cls("SubLevel")));
        return invoke(core("Component"), marker, "GetComponentInParent", {subType, &include}, "Type");
    }
    return nullptr;
}
// Work in each room's local UI coordinates so dragging, zoom and rotation are accounted for.
optional<Target> pick(Obj ui, const string& home, V3 current, bool cycle = false) {
    if (!get(ui, "IsShowingMenu"))
        return {};
    Obj tab = call(ui, "GetCurrentMenuTab");
    if (strcmp(typeName(tab), "UI_MapTab"))
        return {};
    Obj view = field(tab, "_mapChapterView");
    if (!get(view, "IsFocusedTabView") || get(view, "IsZomming"))
        return {};
    Obj chapter = field(view, "_currentFocusedMapChapterUI");
    if (!chapter)
        return {};
    auto cursor = get<V3>(field(view, "_cursorRectTransform"), "get_position");
    auto list = field(chapter, "_mapPieceInfoList");
    int area = get<int>(chapter, "get_CurrentAreaID"), count = get<int>(list, "get_Count");
    vector<pair<float, Target>> options;
    for (int i = 0; i < count; i++) {
        Obj info = call(list, "get_Item", {&i});
        if (!info || get<int>(info, "get_MapAreaID") != area)
            continue;
        Obj piece = call(info, "get_MapPiece");
        if (!piece || !get(piece, "get_isActiveAndEnabled"))
            continue;
        Obj tr = call(piece, "get_transform");
        V2 size = get<V2>(tr, "get_sizeDelta");
        if (size.x <= 0 || size.y <= 0)
            continue;
        V3 local = get<V3>(tr, "InverseTransformPoint", {&cursor});
        float u = local.x / size.x, v = local.y / size.y;
        if (abs(u) > .5f || abs(v) > .5f)
            continue;
        auto it = pieces.find(str(call(piece, "get_MapPieceID")));
        if (it == pieces.end())
            continue;
        auto& p = it->second;
        V3 q = projectBack(p, u, v);
        float distanceHome = hypotf(q.x - current.x, q.z - current.z);
        if (p.side)
            distanceHome = hypotf(distanceHome, q.y - current.y);
        float score = (p.id == home && distanceHome < 28.f) ? -1.f : u * u + v * v;
        options.push_back({score, {p, q}});
    }
    if (options.empty())
        return {};
    stable_sort(options.begin(), options.end(), [](auto& a, auto& b) { return a.first < b.first; });
    static string chosen;
    static ULONGLONG until = 0;
    size_t index = 0;
    if (GetTickCount64() < until)
        for (size_t i = 0; i < options.size(); i++)
            if (options[i].second.piece.id == chosen)
                index = i;
    if (cycle) {
        index = (index + 1) % options.size();
        chosen = options[index].second.piece.id;
        until = GetTickCount64() + 6000;
        auto name = chosen.substr(chosen.find('_') + 1);
        wstring label = to_wstring(index + 1) + L"/" + to_wstring(options.size()) + L"   " +
                        wstring(name.begin(), name.end()) +
                        tr(L"    F6 传送  ·  F8 切换", L"    F6 Jump  /  F8 Cycle");
        hint(label.c_str());
    } else
        until = 0;
    trace("map candidates=%zu selected=%s", options.size(), options[index].second.piece.id.c_str());
    return options[index].second;
}
void requestJump(Obj mc, bool restore, bool cycle = false) {
    Obj gm = call(mc, "get_GameManager"), ui = call(mc, "get_UIManager");
    Obj player = call(gm, "get_PlayerObject");
    if (!player || !call(gm, "get__MainLevel") || get(gm, "get_IsCutscenePlaying") ||
        get(gm, "get_IsWarping")) {
        hint(tr(L"请在正常探索时使用传送", L"Wait until normal gameplay resumes."));
        return;
    }
    int slot = field<int>(call(gm, "get_PlayerData"), "curSaveSlotID");
    if (slot != backSlot)
        back.reset();
    backSlot = slot;
    auto pos = position(player);
    Obj name = nullptr;
    get(call(mc, "get_MapManager"), "TryGetCurrentMapPieceID", {&name});
    auto id = str(name);
    if (id.empty())
        id = unityName(call(gm, "get_CurSubLevel"));
    auto selected = restore ? back : pick(ui, id, pos, cycle);
    if (!selected) {
        hint(restore ? tr(L"本次游戏还没有可返回的位置", L"No return point in this session.")
                     : tr(L"请在区域地图上将光标移到房间内，再按 F6",
                          L"Point to a room on the area map and press F6."));
        return;
    }
    if (cycle)
        return;
    if (!restore && (id == "-" || id.empty())) {
        hint(tr(L"请等角色进入房间后再试", L"Wait until you enter a room."));
        return;
    }
    int level = levelID(gm);
    Piece home{};
    home.id = id;
    home.level = level;
    if (pieces.count(id))
        home = pieces.at(id);
    if (home.level != level || (!gateFor(level, {}) && level != selected->piece.level)) {
        hint(tr(L"当前区域暂不支持跨区传送", L"Cannot travel across regions from here."));
        return;
    }
    if (get(ui, "IsShowingMenu") && !get(ui, "HideMenu")) {
        hint(tr(L"请等菜单动画结束后再试", L"Wait for the menu animation to finish."));
        return;
    }
    auto now = GetTickCount64();
    pending = Request{*selected, {home, pos}, now + 5500, now + 350, false, restore};
    auto q = selected->pos;
    trace("request %s (%f,%f,%f) -> %s (%f,%f,%f) restore=%d", id.c_str(), pos.x, pos.y, pos.z,
          selected->piece.id.c_str(), q.x, q.y, q.z, restore);
}
// Resume on a later tick. Never block the Unity thread while the native warp loads.
void advance(ULONGLONG now) {
    auto& r = *pending;
    if (now >= r.expires) {
        pending.reset();
        trace("timeout");
        hint(tr(L"等待游戏加载超时，已取消传送", L"Loading timed out. Jump cancelled."));
        return;
    }
    if (now < r.after)
        return;
    r.after = now + 120;
    Obj mc = manager();
    if (!mc)
        return;
    Obj gm = call(mc, "get_GameManager");
    if (!gm || !call(gm, "get__MainLevel") || get(gm, "get_IsWarping") || get(gm, "get_IsPausedGame") ||
        get(gm, "get_IsCutscenePlaying") || get(call(mc, "get_UIManager"), "IsShowingMenu"))
        return;
    Obj player = call(gm, "get_PlayerObject");
    if (!player || get(player, "get_IsFreeze"))
        return;
    auto& dest = r.target;
    auto& piece = dest.piece;
    int level = levelID(gm);
    if (level != piece.level) {
        if (r.changing)
            return;
        int from = gateFor(level, r.origin.pos), to = gateFor(piece.level, dest.pos);
        if (!from || !to || level != r.origin.piece.level)
            throw runtime_error("no route");
        trace("native warp %d -> %d", from, to);
        r.changing = true;
        r.after = now + 2000;
        r.expires = now + 60000;
        back = r.origin;
        call(gm, "Warp", {&from, &to});
        hint(tr(L"正在加载目标区域…", L"Loading region..."));
        return;
    }
    Obj sub = resolveRoom(gm, piece.id);
    if (!sub) {
        trace("missing room %s", piece.id.c_str());
        hint(tr(L"目标房间尚未加载，请换一个位置", L"Room unavailable. Pick another spot."));
        pending.reset();
        return;
    }
    bool wake = !get(call(sub, "get_gameObject"), "get_activeInHierarchy");
    trace("target sublevel %s active=%d", unityName(sub).c_str(), !wake);
    if (wake) {
        switchRoom(sub, 1);
        if (!get(call(sub, "get_gameObject"), "get_activeInHierarchy")) {
            switchRoom(sub, 0);
            pending.reset();
            hint(tr(L"目标房间尚未开放，已取消传送", L"Room inactive. Jump cancelled."));
            return;
        }
    }
    auto q = dest.pos;
    if (!r.restore) {
        auto hit = Floor(player).scan(dest, position(player), field(sub, "_CombinedCollider"));
        if (!hit) {
            if (wake)
                switchRoom(sub, 0);
            trace("no floor");
            hint(r.changing
                     ? tr(L"目标附近没有合适落点，已停在传送站。F7 返回",
                          L"No landing. At warp station. F7 to return.")
                     : tr(L"目标附近没有合适落点，请换一个位置", L"No landing here. Pick another spot."));
            pending.reset();
            return;
        }
        q = *hit;
    }
    auto forward = get<V3>(player, "get_CurrentDirection");
    bool yes = true;
    trace("teleport to %.3f %.3f %.3f", q.x, q.y, q.z);
    call(player, "Teleport", {&q, &forward, &yes, &yes});
    if (!r.origin.piece.id.empty() && r.origin.piece.id != "-")
        back = r.origin;
    else
        back.reset();
    pending.reset();
    auto actual = position(player);
    trace("result %.3f %.3f %.3f", actual.x, actual.y, actual.z);
    hint(tr(L"已传送    ·    F7 返回出发位置", L"Jump complete. F7 to return."));
}
void tick(ULONGLONG now) {
    if (!enabled)
        return;
    auto window = gameWindow();
    if (hintWindow && hintUntil && (now > hintUntil || !window)) {
        ShowWindow(hintWindow, SW_HIDE);
        hintUntil = 0;
    }
    static bool held = false;
    bool go = GetAsyncKeyState(VK_F6) & 0x8000, undo = GetAsyncKeyState(VK_F7) & 0x8000;
    bool cycle = GetAsyncKeyState(VK_F8) & 0x8000;
    bool pressed = !held && (go || undo || cycle);
    held = go || undo || cycle;
    if (pressed && window && !pending) {
        Obj mc = manager();
        if (mc && get(mc, "get_IsInitialized"))
            requestJump(mc, undo, cycle);
    }
    if (pending)
        advance(now);
}
