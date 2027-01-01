#pragma once
namespace tests {
using namespace studio;
constexpr float begin = 0, duration = 15, tourEnd = 15;
constexpr int end = 132;
inline float tourStamp(float t) { return t; }
inline bool snapshot(int f) { return f % 60 == 30; }
inline void mouse(ImGuiIO &io, float x, float y, bool click = false) {
    io.AddMousePosEvent(x, y);
    io.AddMouseButtonEvent(0, click);
}
// Normalized fifth-order easing with a 200 ms pause at each target.
template <size_t N> V tourPoint(const V (&points)[N], float t) {
    const float u = std::clamp(t - .6f, 0.f, float(N - 1));
    size_t i = size_t(u);
    if (i + 1 >= N)
        return points[N - 1];
    const V a = points[i], b = points[i + 1];
    float z = (u - float(i)) / .8f;
    if (z >= 1)
        return b;
    float e = z * z * z * (10 + z * (-15 + 6 * z)), bend = .06f * ((i & 1) ? -1 : 1) * sinf(pi * e);
    float dx = b.x - a.x, dy = b.y - a.y;
    return {a.x + dx * e - dy * bend, a.y + dy * e + dx * bend};
}
inline bool movementTest() {
    const V track[] = {{45, 64}, {321, 230}, {66, 269}, {311, 97}};
    V prev = track[0];
    for (int f = 0; f <= 240; f++) {
        V p = tourPoint(track, f / 60.f);
        if (!std::isfinite(p.x + p.y) || hypotf(p.x - prev.x, p.y - prev.y) > 15)
            return false;
        if (f % 60 == 30 && hypotf(p.x - track[f / 60].x, p.y - track[f / 60].y) > .01f)
            return false;
        prev = p;
    }
    return true;
}
inline void sequence(Screen &s, float t, ImGuiIO &io) {
    s.login = t < 109;
    s.signing = t < 105 ? 0 : std::max(0.f, (t - 105) * .44f);
    int p = 5, q = 0;
    if (t > 138.23f && t < 203.87f) {
        p = 1;
        q = t < 150.6f ? 1 : t < 194 ? 2 : t < 199.5f ? 1 : 0;
    } else if (t >= 203.87f && t < 207.7f)
        p = 2;
    else if (t >= 207.7f && t < 217.53f)
        p = 0;
    else if (t >= 217.53f && t < 219.2f)
        p = 2;
    else if (t >= 219.2f && t < 237)
        p = 3;
    else if (t >= 237 && t < 245.47f)
        p = 4;
    else if (t >= 245.47f && t < 247.37f)
        p = 3;
    else if (t >= 263.4f && t < 323.27f)
        p = 3;
    else if (t >= 323.27f && t < 324)
        p = 4;
    s.expanded = t >= 156.7f;
    if (s.page != p || s.tab != q)
        s.select(p, q);
    if (p == 3 && t >= 230)
        s.goal[1] = 412;
    if (p == 1 && q == 2) {
        bool normal = t >= 173.2f;
        if (s.val(93) != float(normal))
            s.shelfAge = 0;
        s.val(93) = float(normal);
        s.card = normal ? 15 : 0;
        s.shift = t >= 169.4f && !normal ? 9 : 0;
    }
    mouse(io, s.x + 285 + 204 * sinf(t * 1.9f), s.y + 211 + 123 * cosf(t * 1.5f));
}
inline void match(Screen &s, float t, ImGuiIO &io) {
    const float at[] = {117, 104, 106, 120, 142, 154, 170, 196, 201, 206, 209, 221, 233, 240, 247.5f};
    float clip = at[int(t) % 15] + .4f * fmodf(t, 1);
    sequence(s, clip, io);
    const V targets[] = {{48, 39},   {326, 283}, {382, 294}, {38, 167},  {459, 33},
                         {607, 266}, {562, 155}, {452, 335}, {518, 290}, {41, 109},
                         {261, 150}, {469, 262}, {553, 390}, {167, 231}, {458, 227}};
    V p = tourPoint(targets, t);
    mouse(io, s.x + p.x, s.y + p.y);
}
inline void reference(Screen &s, float t, ImGuiIO &io) { sequence(s, t, io); }
inline void route(Screen &s, ImGuiIO &io, int f) {
    const V path[] = {{40, 168}, {275, 39}, {210, 187}, {415, 32}, {606, 262}, {573, 157}, {296, 276}};
    V p = path[std::min(f / 18, 6)];
    mouse(io, s.x + p.x, s.y + p.y, f % 18 == 5 && f < 121);
}
inline bool check(Screen &s) {
    return s.page == 1 && s.tab == 2 && s.expanded && s.actions >= 7 && !s.trail.empty() && s.card == 17 &&
           s.val(93) == 1;
}

} // namespace tests
