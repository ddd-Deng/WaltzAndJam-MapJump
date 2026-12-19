#pragma once
#include <fstream>
#include <map>
#include <limits>
struct Piece {
    string id;
    V3 center, extent;
    int side;
    float angle;
    int level;
};
struct Gate {
    int id, level;
    V3 pos;
};
struct Target {
    Piece piece;
    V3 pos;
};
static map<string, Piece> pieces;
static vector<Gate> gates;

// Read only the two serialized ScriptableObjects of the installed build.
struct Reader {
    string bytes;
    size_t pos = 0;
    explicit Reader(const char* file) {
        ifstream input(file, ios::binary | ios::ate);
        if (!input)
            throw runtime_error(file);
        bytes.resize(input.tellg());
        input.seekg(0);
        if (!input.read(bytes.data(), bytes.size()))
            throw runtime_error(file);
    }
    template <class T> T read() {
        if (pos + sizeof(T) > bytes.size())
            throw runtime_error("invalid settings");
        T v;
        memcpy(&v, bytes.data() + pos, sizeof v);
        pos += sizeof v;
        return v;
    }
    string text() {
        unsigned n = read<unsigned>();
        if (n > 16384 || pos + n > bytes.size())
            throw runtime_error("invalid string");
        auto s = bytes.substr(pos, n);
        pos = (pos + n + 3) & ~size_t(3);
        return s;
    }
    int settings(const char* name) {
        pos = bytes.find(name);
        if (pos == string::npos || pos < 4)
            throw runtime_error(name);
        pos -= 4;
        if (text() != name)
            throw runtime_error(name);
        return read<int>();
    }
};
void loadAtlas() {
    Reader r("MapJump_Data/resources.assets");
    int count = r.settings("GMapSettings");
    vector<vector<string>> groups;
    for (int i = 0; i < count; i++) {
        auto& ids = groups.emplace_back();
        for (int j = r.read<int>(); j > 0; j--) {
            Piece p{};
            p.id = r.text();
            r.pos += 16; // WorldRotation. The game projects along the axes of ColliderBounds.
            p.center = r.read<V3>();
            p.extent = r.read<V3>();
            p.side = r.read<int>();
            p.angle = r.read<float>() * 0.01745329252f;
            for (int k = r.read<int>(); k > 0; k--)
                r.text();
            ids.push_back(p.id);
            pieces.emplace(p.id, p);
        }
    }
    count = r.settings("GWarpSettings");
    for (int i = 0; i < count; i++) {
        Gate g{};
        g.id = r.read<int>();
        g.level = r.read<int>();
        r.text();
        string id = r.text();
        r.text();
        r.pos += 12;
        g.pos = r.read<V3>();
        r.pos += 16;
        gates.push_back(g);
        for (auto& ids : groups)
            if (find(ids.begin(), ids.end(), id) != ids.end())
                for (auto& key : ids)
                    pieces.at(key).level = g.level;
    }
    trace("atlas: %zu groups, %zu pieces, %zu gates", groups.size(), pieces.size(), gates.size());
    if (pieces.empty() || gates.empty())
        throw runtime_error("atlas empty");
    for (auto& [key, p] : pieces)
        if (!p.level || !(p.extent.x > 0 && p.extent.y > 0 && p.extent.z > 0))
            throw runtime_error("invalid level mapping " + key);
}
V3 projectBack(const Piece& p, float u, float v) {
    auto q = p.center;
    float dx = 2 * u * p.extent.x;
    if (!p.side) {
        q.x += dx;
        q.z += 2 * v * p.extent.z;
    } else {
        q.x += dx * cosf(p.angle);
        q.z += dx * sinf(p.angle);
        q.y += 2 * v * p.extent.y;
    }
    return q;
}
int gateFor(int level, V3 pos) {
    float best = numeric_limits<float>::max();
    int result = 0;
    for (auto& g : gates)
        if (g.level == level) {
            auto d = g.pos;
            float dist = hypotf(pos.x - d.x, pos.z - d.z) + abs(pos.y - d.y) * 0.35f;
            if (dist < best) {
                best = dist;
                result = g.id;
            }
        }
    return result;
}
