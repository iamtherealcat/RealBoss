#include "headers/screen.hpp"
namespace studio {
void Screen::setup() {
    colors[30] = rgb(0x094edd);
    accent = colors[30];
    keys[52] = "Delete";
}
void Screen::winter(float a, float b, float w, float h, bool compact) {
    C snow = rgb(0xe4f0ff), red = rgb(0xda1323), gold = rgb(0xffbf22);
    auto hat = [&](float x, float y, float s) {
        dot(x, y, 9 * s, red);
        line(x, y - 5 * s, x - 10 * s, y - 1 * s, red, 8 * s);
        line(x - 7 * s, y + 7 * s, x + 13 * s, y + 2 * s, white, 6 * s);
        dot(x - 13 * s, y - 2 * s, 3.8f * s, white);
    };
    for (float dx : {7.f, w - 98}) {
        for (int n = 0; n < 12; n++)
            dot(a + dx + n * 7, b + h + 16 + 1.6f * cosf(.6f * n), 19, snow);
    }
    float u = a + 31, v = b + h - 16;
    dot(u, v, 10, black);
    dot(u, v - 12, 9, black);
    dot(u, v, 7, white);
    for (int j : {-1, 1}) {
        dot(u + j * 4, v + 8, 2, gold);
        dot(u + j * 3, v - 13, 3, white);
        dot(u + j * 3, v - 13, 1.35f, black);
    }
    dot(u, v - 10, 2, gold);
    rect(u - 10, v - 8, 20, 4, red, 2);
    hat(u, v - 22, .85f);
    if (compact) {
        u = a + w - 28;
        v = b + h - 8;
        for (int i = 0; i < 3; i++) {
            float z = 15 - 3 * i;
            dl->AddTriangleFilled({u - z, v - 8 * i}, {u + z, v - 8 * i}, {u, v - 18 - 8 * i}, rgb(0x19753f));
        }
        icon(u, v - 34, 0xf005, 9, gold);
        for (float dir : {1.f, -1.f})
            for (int i = 0; i < 4; i++) {
                float x = dir == 1 ? a + 17 + 16 * i : a + w - 17 - 16 * i;
                float y = b + 16 - i * 3;
                C c = i % 3 == 0 ? red : i % 3 == 1 ? gold : rgb(0x20cafa);
                dot(x, y, 3, c);
                glow(x, y, 4, fade(c, .8f));
            }
        return;
    }
    for (int j = 0; j < 21; j++)
        dot(a + 226 + j * 7, b - 42 - 5 * powf((j - 10) * .10f, 2), 48, snow);
    hat(a + 20, b + 12, 1);
    for (int j : {-1, 1}) {
        icon(a + w - 32 + 7 * j, b + 15, 0xf0f3, 15, gold);
        line(a + w - 32, b + 7, a + w - 32 + 14 * j, b + 2, rgb(0x148447), 5);
    }
    dot(a + w - 32, b + 6, 3, red);
    // Narrow display letters.
    auto word = [&](std::string t, float x, float y, float z, float scale) {
        int from = dl->VtxBuffer.Size;
        text(x, y, t, z, white, 0, 3);
        for (int j = from; j < dl->VtxBuffer.Size; j++) {
            auto &p = dl->VtxBuffer[j].pos;
            p.x = x + (p.x - x) * scale;
        }
    };
    word("REAL", a + 13, b + 43, 29, .58f);
    word("BOSS", a + 46, b + 55, 13, .63f);
    line(a + 5, b + 39, a + 22, b + 30, fade(rgb(0x91ceff), .84f), 1.5f);
}
void Screen::sparkle(float a, float b, float w, float h) {
    if (!val(31, 1))
        return;
    unsigned n = 91910;
    auto rnd = [&]() {
        n = n * 1664525u + 1013904223u;
        return (n >> 8) / 16777216.f;
    };
    for (int j = 0; j < (login ? 28 : 99); j++) {
        float sx = rnd(), sy = rnd(), z = rnd(), phase = rnd() * 6.28f;
        float u = a + w * sx + 9 * sinf(phase + time * .67f),
              v = b + fmodf(sy * (h + 12) + time * (12 + z * 20), h + 12) - 6;
        float opacity = .25f + .18f * sinf(time * 1.3f + phase);
        if (j % 4 == 0) {
            dot(u, v, 1.05f + z * 1.6f, fade(accent, opacity + .26f));
            glow(u, v, 3 + z * 6, fade(accent, .29f));
        } else
            dot(u, v, .6f + z * 1.48f, fade(white, opacity + .06f));
    }
}
void Screen::cursor() {
    bool inside = false;
    for (const auto &r : areas)
        if (over(r.x, r.y, r.w, r.h))
            inside = true;
    if (!val(35, 1) || !inside) {
        ImGui::SetMouseCursor(ImGuiMouseCursor_Arrow);
        trail.clear();
        return;
    }
    ImGui::SetMouseCursor(ImGuiMouseCursor_None);
    if (!trail.empty() && hypotf(mouse.x - trail.back().pos.x, mouse.y - trail.back().pos.y) > 175)
        trail.clear();
    while (!trail.empty() && time - trail.front().stamp > .42f)
        trail.pop_front();
    if (trail.empty() || time - trail.back().stamp > .004f)
        trail.push_back({mouse, time});
    auto pos = [&](int i) { return trail[std::clamp(i, 0, int(trail.size()) - 1)].pos; };
    for (int i = 1; i < int(trail.size()); ++i) {
        auto p0 = pos(i - 2), p1 = pos(i - 1), p2 = pos(i), p3 = pos(i + 1);
        if (hypotf(p1.x - p2.x, p1.y - p2.y) < .22f)
            continue;
        V b1{p1.x + (p2.x - p0.x) / 6, p1.y + (p2.y - p0.y) / 6},
            b2{p2.x - (p3.x - p1.x) / 6, p2.y - (p3.y - p1.y) / 6};
        float f = sat(1.f - (time - trail[i].stamp) / .42f);
        dl->AddBezierCubic(p1, b1, b2, p2, fade(accent, .085f * f), 6 * f, 4);
        dl->AddBezierCubic(p1, b1, b2, p2, fade(accent, .68f * f * f), .35f + 2.7f * f * f, 4);
    }
    glow(mouse.x + 6, mouse.y + 8, 5, fade(accent, .40f));
    float a = mouse.x, b = mouse.y;
    V p[] = {{a, b}, {a + 23, b + 16}, {a + 10, b + 17}, {a + 1, b + 24}};
    dl->AddTriangleFilled(p[0], p[1], p[2], rgb(0x070b15));
    dl->AddTriangleFilled(p[0], p[2], p[3], rgb(0x070b15));
    dl->AddPolyline(p, 4, fade(accent, .24f), ImDrawFlags_Closed, 6);
    dl->AddPolyline(p, 4, accent, ImDrawFlags_Closed, 1.7f);
    line(a + 4, b + 7, a + 12, b + 13, fade(white, .65f), 1);
}
void Screen::portrait(float x, float y, int j, float scale, float reveal) {
    // Separate stylized wardrobe studies. No video or character textures.
    const unsigned cloth[] = {0x151b1c, 0xa6b6bb, 0x1aabc8, 0x22397a, 0xe74078, 0xf2c72d, 0x2d6575,
                              0xbf4a2d, 0x765ad7, 0xdb2b41, 0x41945b, 0x46618a, 0x419593, 0x393e51,
                              0x5b3432, 0x2d495d, 0xab7247, 0x351b42, 0x234960, 0xae4c27};
    const unsigned lower[] = {0xe5e5e9, 0x939ea5, 0x1d4292, 0x172247, 0xa94a68, 0x9a4921, 0x384556, 0x141d2e};
    float old = alpha;
    alpha *= reveal;
    scale *= .96f + .04f * reveal;
    y += 8 * (1 - reveal) + 1.2f * sinf(time * 1.52f + .8f * j);
    const float slim = j % 5 == 0 ? 1.12f : j % 4 == 0 ? .86f : 1;
    auto p = [&](float a, float b) {
        return V(x + (a * slim + (69 - b) * .031f * ((j % 3) - 1)) * scale, y + b * scale);
    };
    auto fill = [&](std::initializer_list<V> pts, C c) {
        V v[16];
        int n = 0;
        for (auto u : pts)
            v[n++] = p(u.x, u.y);
        dl->AddConvexPolyFilled(v, n, al(c));
    };
    auto seg = [&](float u, float v, float l, float h, C c, float w) {
        dl->AddLine(p(u, v), p(l, h), al(c), w * scale);
    };
    auto circle = [&](float u, float v, float r, C c) { dl->AddCircleFilled(p(u, v), r * scale, al(c), 20); };
    C jacket = rgb(cloth[j % 20]), jeans = rgb(lower[j % 8]), skin = rgb(j % 3 == 2 ? 0xc68a62 : 0xd9a180),
      boot = j % 3 == 0 ? rgb(0xdfe3e9) : rgb(0x19191e), hem = mix(jacket, white, .28f);
    auto shade = [&](C c, float amt) { return mix(c, rgb(0x080c14), amt); };
    for (int s : {-1, 1}) {
        float knee = s * (8 + j % 3), ankle = s * (11 + j % 4);
        C pant = s == 1 ? shade(jeans, .22f) : jeans;
        seg(7 * s, 65, knee, 94, pant, 13);
        circle(knee, 94, 6.45f, pant);
        seg(knee, 94, ankle, 124, pant, 10);
        seg(5 * s, 70, knee - 3 * s, 93, mix(pant, black, .22f), 2);
        seg(knee - 3, 93, knee + 3, 91, mix(pant, white, .22f), 1.2f);
        seg(knee + 3 * s, 98, ankle + 3 * s, 121, mix(pant, white, .18f), 1.2f);
        seg(ankle, 121, ankle + s * 3, 128, boot, 9);
        seg(ankle, 128, ankle + s * 10, 128, boot, 5.6f);
        seg(ankle - s * 3, 130, ankle + s * 10, 130, mix(boot, white, .42f), 1.8f);
        float elbow = (19 + (j % 3) * 2) * s, wrist = ((j + s + 1) % 3 == 0 ? 12.f : 21.f) * s;
        seg(13 * s, 32, elbow, 51, shade(jacket, s > 0 ? .25f : 0), 10);
        circle(elbow, 51, 4.9f, jacket);
        seg(elbow, 51, wrist, wrist == 12 * s ? 62 : 69, j % 4 == 0 ? skin : jacket, 7);
        seg(13 * s, 31, elbow, 49, hem, 1.7f);
        circle(wrist, wrist == 12 * s ? 62 : 70, 3.8f, skin);
        if (j % 2)
            seg(16 * s, 39, 19 * s, 45, rgb(0xfaf1d5), 2);
    }
    seg(0, 19, 0, 30, shade(skin, .21f), 11);
    fill({{-17, 31}, {-6, 25}, {6, 25}, {17, 31}, {14, 69}, {-14, 69}}, jacket);
    fill({{8, 28}, {17, 31}, {14, 69}, {3, 69}}, shade(jacket, .26f));
    seg(-15, 33, -12, 64, hem, 1.5f);
    seg(-10, 62, 7, 58, shade(jacket, .23f), 2);
    seg(-6, 26, 0, 33, hem, 2);
    seg(0, 33, 6, 26, hem, 2);
    if (j % 3) {
        seg(0, 34, 0, 68, mix(jacket, white, .56f), 1);
        seg(-12, 46, 12, 43, hem, 4);
    }
    if (j == 5 || j == 7 || j == 13 || j == 16) {
        fill({{-13, 54}, {12, 54}, {19, 109}, {-21, 113}}, jacket);
        fill({{1, 55}, {12, 54}, {19, 109}, {4, 110}}, shade(jacket, .20f));
        seg(2, 54, 4, 110, hem, 2);
    }
    if (j % 2 == 1)
        seg(-12, 66, 13, 66, rgb(0x161926), 4);
    if (j % 3 != 1) {
        circle(-6, 40, 2.2f, rgb(0xe5c197));
        seg(-5, 44, -1, 44, hem, 1);
    }
    circle(0, 14, 9, skin);
    seg(0, 14, 0, 22, skin, 13);
    C hair = j % 5 == 1 ? rgb(0xcfd4d6) : j % 3 == 0 ? rgb(0x211c23) : shade(jacket, .45f);
    circle(0, 10, 9, hair);
    seg(-6, 14, 6, 13, skin, 6);
    seg(-6, 15, -2, 15, rgb(0x271e26), 1.7f);
    seg(2, 15, 5, 14, rgb(0x271e26), 1.7f);
    seg(-1, 17, 1, 18, shade(skin, .28f), 1.3f);
    if (j % 4 == 0) {
        seg(-7, 18, -2, 24, hair, 3);
        seg(-2, 24, 5, 22, hair, 3);
        seg(5, 22, 7, 17, hair, 3);
    }
    if (j % 3 == 1) {
        seg(-10, 10, 12, 10, jacket, 3.5f);
        seg(-7, 6, 7, 6, jacket, 6);
    }
    if (j % 4 == 2) {
        seg(-7, 15, 7, 15, rgb(0x1b252e), 4);
        seg(-5, 14, -2, 14, rgb(0x97eaff), 1);
    }
    alpha = old;
}
void Screen::library(float a, float b) {
    auto names = split("ZELIKA|NORTH|AZURE|KITE|ROSE|SUNSET|OPAL|WINTER|NOVA|ASH|LIME|OCEAN|FROST|VIOLET|"
                       "SAND|SKIN 1|SKIN 2|SKIN 3|SKIN 4|SKIN 5");
    if (!inGallery) {
        shelfAge = 0;
        inGallery = true;
    }
    shelfAge += dt;
    bool standard = val(93) != 0;
    text(a + 4, b + 15, "Presets", 16, white, 0, 2);
    text(a + 4, b + 40, "Browse and apply the textures you like.", 9, rgb(0x95969f));
    rect(a + 296, b + 10, 160, 30, fade(white, .024f), 6);
    bool focus = field(720, a + 303, b + 10, 126, 30, search, 120, "Filter skins...", white, 11);
    edge(a + 296, b + 10, 160, 30, mix(rgb(0x292d34), accent, ease(621, focus)), 6);
    icon(a + 440, b + 24, 0xf002, 12, accent);
    rect(a + 465, b + 10, 84, 30, fade(white, .02f + .065f * warmth(622, hot(a + 465, b + 10, 84, 30))), 7);
    edge(a + 465, b + 10, 84, 30, rgb(0x2c303a), 7);
    icon(a + 488, b + 24, 0xf2f1, 10, white);
    text(a + 515, b + 25, "Refresh", 9, white, .5f);
    if (tap(a + 465, b + 10, 84, 30)) {
        shift = 0;
        card = standard ? 15 : 0;
        search[0] = 0;
        shelfAge = 0;
    }
    rect(a, b + 59, 545, 232, fade(rgb(0x0d0e12), .94f), 10);
    edge(a, b + 59, 545, 232, rgb(0x1e2026), 10);
    text(a + 14, b + 78, "Select Texture", 10, white, 0, 2);
    text(a + 14, b + 94,
         standard ? "Pick a card to preview and apply."
                  : "15 skins  -  scroll, drag or use the arrows to see more.",
         8, rgb(0x92939a));
    for (int i = 0; i < 2; ++i) {
        float u = a + 330 + 102 * i;
        float f = ease(710 + i, standard == (i != 0));
        rect(u, b + 74, 100, 26, mix(rgb(0x0b0c10), rgb(0x0c1a34), f), 6);
        edge(u, b + 74, 100, 26, fade(accent, f), 6);
        text(u + 50, b + 87, i ? "NORMAL SKINS   5" : "SKIN MODS   15", 8.7f, mix(sub(), white, f), .5f, 2);
        if (tap(u, b + 74, 100, 26) && (i != 0) != standard) {
            val(93) = float(i);
            shift = 0;
            card = i ? 15 : 0;
            search[0] = 0;
            shelfAge = 0;
            weights[701] = 0;
            standard = i;
        }
    }
    std::vector<int> match;
    for (int j = standard ? 15 : 0; j < (standard ? 20 : 15); j++)
        if (lower(names[j]).find(lower(search)) != std::string::npos)
            match.push_back(j);
    int limit = std::max(0, int(match.size()) - 6);
    if (hot(a, b + 109, 545, 179) && !ImGui::GetIO().KeyCtrl) {
        float wheel = ImGui::GetIO().MouseWheel;
        if (wheel != 0)
            shift += wheel < 0 ? 1 : -1;
    }
    if (limit > 0) {
        tap(a + 10, b + 280, 522, 11, 41007);
        if (held == 41007)
            shift = int(roundf(limit * sat((mouse.x - a - 10) / 522.f)));
    }
    shift = std::clamp(shift, 0, limit);
    float pos = ease(701, float(shift), 17);
    float arrowL = pos > .08f ? 1.f : 0.f, arrowR = pos < limit - .08f ? 1.f : 0.f;
    for (int dir : {-1, 1}) {
        float cx = dir < 0 ? a + 28 : a + 516;
        if ((dir < 0 ? arrowL : arrowR) && tap(cx - 14, b + 180, 28, 30))
            shift = std::clamp(shift + dir * 6, 0, limit);
    }
    clip(a + 9, b + 103, 526, 179);
    for (int i = 0; i < int(match.size()); i++) {
        int j = match[i];
        float l = a + 12 + (i - pos) * 88;
        if (l < a - 76 || l > a + 535)
            continue;
        bool selected = j == card;
        float f = warmth(3100 + j, hot(l, b + 110, 80, 170)), act = ease(720 + j, selected ? 1.f : 0.f);
        float u = b + 113 - 3 * std::max(f, act);
        rect(l, u, 80, 170, mix(rgb(0x131519), rgb(0x0e1420), act), 9);
        gradient(l + 2, u + 98, 76, 67, fade(accent, 0), fade(accent, .06f + .14f * act));
        rect(l + 1, u + 146, 78, 23, fade(black, .48f), 8, ImDrawFlags_RoundCornersBottom);
        for (int z = 3; z >= 1; --z)
            edge(l - z, u - z, 80 + 2 * z, 170 + 2 * z, fade(accent, .095f * act), 9 + z);
        edge(l, u, 80, 170, mix(rgb(0x27292e), accent, act), 9, 1 + act * .7f);
        float appear = smooth((shelfAge - .067f * (i % 6)) / .24f);
        if (appear < 1)
            icon(l + 40, u + 75, 0xf553, 15, fade(sub(), .36f * (1 - appear)));
        portrait(l + 40, u + 10 - 2 * f, j, 1, appear);
        text(l + 40, u + 158, names[j], 8, white, .5f, 2);
        if (tap(l, u, 80, 170))
            card = j;
    }
    pop();
    if (match.empty())
        text(a + 275, b + 196, "No matching skins", 13, white, .5f);
    if (limit > 0) {
        float handle = 522.f * 6 / match.size();
        rect(a + 11, b + 284, 522, 3, rgb(0x1c1e22), 2);
        rect(a + 11 + (522 - handle) * pos / limit, b + 284, handle, 3, fade(accent, .75f), 2);
        for (int dir : {-1, 1})
            if (dir < 0 ? arrowL : arrowR) {
                float cx = dir < 0 ? a + 28 : a + 516;
                dot(cx, b + 195, 14, fade(rgb(0x071224), .95f));
                ring(cx, b + 195, 14, fade(accent, .65f));
                icon(cx, b + 194, dir > 0 ? 0xf054 : 0xf053, 11, white);
            }
    }
    if (viewed != card) {
        viewed = card;
        display = 0;
    }
    display = std::min(1.f, display + dt * 6.8f);
    rect(a, b + 302, 545, 107, rgb(0x0e1014), 10);
    edge(a, b + 302, 545, 107, rgb(0x1c2026), 10);
    rect(a + 12, b + 312, 66, 87, rgb(0x151822), 7);
    edge(a + 12, b + 312, 66, 87, fade(accent, .54f), 7);
    portrait(a + 45, b + 317, card, .59f, smooth(display));
    text(a + 92, b + 323, names[card], 15, white, 0, 2);
    rect(a + 101 + width(names[card], 15, 2), b + 315, standard ? 51 : 31, 16, fade(accent, .11f), 4);
    text(a + 107 + width(names[card], 15, 2), b + 323, standard ? "NORMAL" : "MOD", 9, accent, 0, 2);
    const char *labels[] = {"REPLACES", "SIZE", "FF VERSION"};
    for (int j = 0; j < 3; j++) {
        float x0 = a + 92 + j * 91;
        text(x0, b + 360, labels[j], 9, rgb(0x909097), 0, 2);
        text(x0, b + 378,
             j == 0   ? (standard ? "Ignis" : "Shirou")
             : j == 1 ? (standard ? "1.70 MB" : "1.35 MB")
                      : "Normal",
             11, white);
    }
    for (int j = 0; j < 2; j++) {
        float u = b + (j ? 363 : 317), h = j ? 28 : 38;
        rect(a + 381, u, 150, h, j ? rgb(0x17181c) : mix(accent, white, .05f), 6);
        edge(a + 381, u, 150, h, fade(white, .098f), 6);
        icon(a + 424, u + h / 2 - 1, j ? 0xf2f5 : 0xf553, 10, white);
        text(a + 465, u + h / 2, j ? "Remove Skin" : "APPLY SKIN", 9, white, .5f);
        if (tap(a + 381, u, 150, h)) {
            val(94) = j ? -1.f : float(card);
            feedback(j ? "Selection cleared" : names[card] + "  /  Selected");
        }
    }
}
void Screen::preview(float a, float b) {
    region(a, b, 270, 410);
    rect(a, b, 270, 410, fade(rgb(0x090c10), .98f), 5);
    rect(a, b, 270, 55, rgb(0x15191d), 5, ImDrawFlags_RoundCornersTop);
    icon(a + 27, b + 26, 0xf0ac, 20, accent);
    text(a + 55, b + 18, "ESP Editor", 12.6f, white);
    text(a + 55, b + 36, "Customize ESP Positions", 12.4f, sub());
    if (tap(a + 212, b + 9, 48, 38))
        val(55) = 0;
    rect(a + 220, b + 17, 30, 20, accent, 11);
    dot(a + 240, b + 27, 5, white);
    rect(a + 13, b + 68, 244, 328, rgb(0x040505), 5);
    edge(a + 13, b + 68, 244, 328, rgb(0x262a34), 5);
    float u = a + 135, v = b + 196;
    auto paint = [&](int row) { return colors.try_emplace(11520 + row, white).first->second; };
    if (val(11528, 1)) {
        for (float d : {1.f, -1.f})
            for (int j = 0; j < 3; j++)
                line(u, v - 82 - j * 3, u + d * (8 + 2 * j), v - 88 - 3 * j,
                     j == 1 ? rgb(0xd19bff) : rgb(0xffcd6f), 2);
        dot(u, v - 87, 3, paint(8));
    }
    if (val(11524, 1))
        text(u, v - 63, "Name", 11, paint(4), .5f, 2);
    if (val(11525, 1))
        text(u, v - 46, "10M", 11, paint(5), .5f, 2);
    if (val(11522, 1)) {
        C c = paint(2);
        if (val(11523) == 1)
            edge(u - 46, v - 33, 92, 168, c, 0, 1.3f);
        else
            for (int s : {-1, 1})
                for (int t : {-1, 1}) {
                    float x0 = u + 46 * s, y0 = v + 51 + 84 * t;
                    line(x0, y0, x0 - 23 * s, y0, c, 1.4f);
                    line(x0, y0, x0, y0 - 42 * t, c, 1.4f);
                }
    }
    if (val(11526, 1)) {
        C c = paint(6);
        ring(u, v, 13, c, 1.4f);
        line(u, v + 13, u, v + 63, c, 1.4f);
        for (int s : {-1, 1}) {
            line(u, v + 20, u + 23 * s, v + 29, c, 1.4f);
            line(u + 23 * s, v + 29, u + 42 * s, v + 66, c, 1.4f);
            line(u, v + 63, u + 14 * s, v + 88, c, 1.4f);
            line(u + 14 * s, v + 88, u + 14 * s, v + 114, c, 1.4f);
        }
    }
    if (val(11527, 1)) {
        for (int k = 4; k > 0; k--)
            rect(u + 53 - k, v + 18, 6 + 2 * k, 116, fade(rgb(0x14e700), .065f), 3);
        rect(u + 53, v + 18, 6, 116, rgb(0x00ff00));
    }
    if (val(11530, 1))
        text(u, v + 147, "AK47", 11, paint(10), .5f, 2);
    if (val(11529, 1)) {
        C c = paint(9);
        rect(u - 19, v + 160, 29, 4, c);
        rect(u + 10, v + 161, 11, 2, c);
        line(u - 6, v + 162, u - 11, v + 170, c, 3);
        line(u + 1, v + 162, u + 7, v + 168, c, 4);
    }
}
void Screen::draw() {
    start();
    accent = colors[30];
    if (stage) {
        region(0, 0, W, H);
        gradient(0, 0, W, H, rgb(0x0c1130), rgb(0x020413));
    }
    if (login) {
        float a = x + 115, b = y + 149;
        areas.clear();
        region(a, b, 420, 200);
        clip(a, b, 420, 200);
        rect(a, b, 420, 200, fade(rgb(0x020409), .965f), 9);
        winter(a, b, 420, 200, true);
        text(a + 210, b + 26, "Welcome Back to Global Launcher", 19, white, .5f, 3);
        text(a + 210, b + 46, "Please Log In to Continue!", 12, rgb(0xbabdc9), .5f);
        rect(a + 60, b + 76, 300, 39, rgb(0x14171c), 6);
        text(a + 72, b + 96, "RealBoss  /  Local preview", 13, white);
        icon(a + 340, b + 95, 0xf084, 14, sub());
        if (tap(a + 60, b + 125, 300, 42) && !signing)
            signing = .01f;
        if (signing > 0) {
            signing += dt;
            if (signing > 1.8f) {
                login = false;
                signing = 0;
                select(5, 0);
            }
        }
        C c = signing > 0 && signing < 1 ? rgb(0x9ca5b2) : accent;
        for (int j = 1; j <= 6; j++)
            rect(a + 60 - j * 2, b + 125 - j * 2, 300 + 4 * j, 42 + 4 * j, fade(c, .05f), 21 + j * 2);
        rect(a + 60, b + 125, 300, 42, c, 21);
        text(a + 210, b + 146,
             signing <= 0  ? "Login"
             : signing < 1 ? "Validating..."
                           : "Login Success!",
             15, white, .5f);
        icon(a + 339, b + 144, 0xf084, 14, white);
        sparkle(a, b, 420, 200);
        pop();
        drag(a, b, 420, 69);
        cursor();
        return;
    }
    C fieldC = fade(rgb(0x0a0d11), .88f), fg = rgb(0xd4d5dc);
    rect(x, y, 650, 498, fade(rgb(0x020408), .955f), 7);
    clip(x, y, 650, 498);
    winter(x, y, 650, 498, false);
    if (tap(x + 5, y + 5, 75, 60)) {
        login = true;
        signing = 0;
    }
    if (can && ImGui::IsKeyPressed(ImGuiKey_F4, false)) {
        expanded = !expanded;
        if (!expanded && page == 4)
            select(5, 0);
    }
    const int ico[] = {0xf135, 0xf06e, 0xf1eb, 0xf1e2, 0xf140, 0xf013};
    const char *tabs[] = {"Aimbot External|Rage V7A",
                          "Chams|ESP|Texture Changer",
                          "Fake Lag",
                          "Exploits",
                          "Aimbot AI|Aimbot Mouse",
                          "Settings"};
    float extra = ease(74, expanded ? 1.f : 0.f, 12);
    for (int i = 0; i < 6; i++) {
        if (i == 4 && extra < .01f)
            continue;
        float u = y + 85 + 60 * i - (i == 5 ? 60 * (1 - extra) : 0);
        float q = ease(10 + i, page == i), f = warmth(10 + i, hot(x + 15, u, 50, 50));
        rect(x + 15, u, 50, 50, fade(rgb(0x12161a), .6f + f * .23f), 5);
        icon(x + 40, u + 24, ico[i], 14, mix(rgb(0xafb2b7), accent, q));
        if (q > .01f) {
            glow(x + 40, u + 46, 10, fade(accent, q * .55f));
            rect(x + 40 - 13 * q, u + 45, 26 * q, 4, accent, 1);
            float age = 1 - enter;
            for (int k = 0; k < 23 && age > .015f; k++) {
                float theta = k * 2.39996f, r = (1 - age) * (27 + k * 1.55f);
                float dx = x + 40 + r * cosf(theta), dy = u + 45 + .65f * r * sinf(theta);
                line(dx, dy, dx + cosf(theta) * 3, dy + sinf(theta) * 3, fade(accent, age * q), 1);
                dot(dx, dy, 1.f, fade(accent, q * age));
            }
        }
        if (tap(x + 15, u, 50, 50))
            select(i, 0);
    }
    auto top = split(tabs[page]);
    for (int i = 0; i < int(top.size()); i++) {
        float l = x + 90 + i * 150, f = ease(25 + i, tab == i), v = warmth(25 + i, hot(l, y + 10, 140, 50));
        rect(l, y + 10, 140, 50, fade(rgb(0x11141b), .63f + .20f * v), 6);
        C c = mix(fg, accent, f);
        text(l + 12, y + 35, top[i], top[i].size() > 12 ? 11.2f : 12.4f, c);
        dot(l + 122, y + 35, 4, c);
        glow(l + 122, y + 35, 3, fade(accent, f));
        if (tap(l, y + 10, 140, 50))
            select(page, i);
    }
    drag(x + 82, y, 568, 66);
    drag(x, y + 389, 80, 100);
    float progress = smooth(enter);
    alpha = .06f + .94f * progress;
    float startY = y + 70 + 48 * (1 - progress);
    if (page != 1 || tab != 2) {
        shelfAge = 0;
        inGallery = false;
    }
    int section = 0;
    auto group = [&](int side, float shift, float h, std::string title, std::string subtitle, int ic,
                     std::string fields) {
        int slot = section++, base = 1000 + page * 1200 + tab * 320 + slot * 64 +
                                     ((page == 1 && tab == 1 && expanded) ? 9000 : 0);
        float l = x + 90 + side * 280, u = startY + shift;
        rect(l, u, 270, h, fieldC, 5);
        edge(l, u, 270, h, fade(white, .045f), 5);
        rect(l, u, 270, 55, fade(rgb(0x16191c), .94f), 5, ImDrawFlags_RoundCornersTop);
        icon(l + 27, u + 26, ic, 20, accent);
        text(l + 55, u + 18, title, 12.6f, white);
        text(l + 55, u + 36, subtitle, 12.4f, fg);
        auto &active = val(base + 60, 1);
        if (tap(l + 212, u + 9, 48, 38))
            active = 1 - active;
        float z = ease(base + 60, active);
        rect(l + 220, u + 17, 30, 20, mix(rgb(0x303342), accent, z), 11);
        dot(l + 230 + 10 * z, u + 27, 5, white);
        float outer = alpha;
        alpha *= .35f + .65f * z;
        bool old = can;
        can = can && active;
        auto list = split(fields);
        auto height = [&](char c) {
            if (page == 4)
                return c == '#' ? 57.f : 31.8f;
            if (page == 1 && tab == 1 && expanded && !side)
                return 29.7f;
            if (page == 1 && tab == 1 && !expanded)
                return c == '~' ? 22.f : c == '>' ? 48.f : c == '?' ? 40.f : 29.f;
            if (c == '%' && (page == 2 || page == 3))
                return !side || page == 2 ? 43.f : 34.f;
            return c == '#' ? 61.f : c == '@' ? 72.f : c == '~' ? 29.f : c == '*' ? 32.5f : 38.f;
        };
        float total = 7;
        for (auto &row : list)
            total += height(row[0]);
        float y0 = pane(slot, l, u + 55, 270, h - 55, total, fade(accent, .55f), 32) + 5;
        for (int j = 0; j < int(list.size()); j++) {
            auto name = list[j];
            char c = name.front();
            if (strchr("!#@*>%~?:", c))
                name.erase(0, 1);
            float rh = height(c), mid = y0 + rh * .5f;
            int id = base + j;
            if (name == "Show Particles")
                id = 31;
            if (name == "Custom Mouse")
                id = 35;
            if (name == "Hide Menu")
                id = 52;
            if (name == "ESP Editor")
                id = 55;
            C col = rgb(0xffffff);
            if (name.find("Chams") != std::string::npos) {
                const unsigned palette[] = {0x0fffea, 0xfa06da, 0x04b6fc, 0x184166, 0xff00ea, 0x9fe0fa};
                col = rgb(palette[j % 6]);
            }
            if (name == "Colors$") {
                const char *names[] = {"Wukong", "Orion", "Ball"};
                const unsigned tints[] = {0x00ff00, 0xff0000, 0xffb400};
                for (int n = 0; n < 3; n++) {
                    float u = l + (n == 0   ? 13.f
                                   : n == 1 ? 116.f
                                            : 201.f),
                          r = l + (n == 0   ? 85.f
                                   : n == 1 ? 170.f
                                            : 242.f);
                    text(u, mid, names[n], 12.2f, fg);
                    C clr = colors.try_emplace(24001 + n, rgb(tints[n])).first->second;
                    glow(r, mid, 9, fade(clr, .56f));
                    rect(r - 9, mid - 9, 18, 18, clr, 3);
                    if (tap(r - 12, mid - 13, 24, 26))
                        open(24001 + n, 1, l + 30, mid + 14, 222);
                }
            } else if (c == '@') {
                text(l + 13, y0 + 16, name, 12.6f, fg);
                rect(l + 13, y0 + 32, 244, 34, rgb(0x14171b), 5);
                dot(l + 30, y0 + 49, 9, accent);
                icon(l + 236, y0 + 48, 0xf53f, 13, fg);
                char buf[12];
                snprintf(buf, 12, "#%02X%02X%02X", accent & 255, (accent >> 8) & 255, (accent >> 16) & 255);
                text(l + 52, y0 + 49, buf, 11.4f, white);
                if (tap(l + 13, y0 + 32, 244, 34))
                    open(30, 1, l + 31, y0 + 68, 220);
            } else if (c == '#') {
                float mx = name == "Range Chams"            ? 12000
                           : name == "Aim Distance"         ? 6000
                           : name == "Aim Fov"              ? 360
                           : name == "Fov Lag"              ? 1000
                           : name == "With Glow"            ? 10
                           : name == "Delay to head"        ? 20
                           : name == "Aimbot Visible Force" ? 100
                                                            : 500;
                float &v = val(id, mx == 12000              ? mx
                                   : name == "Distance ESP" ? 250
                                   : name == "With Glow"    ? 3
                                   : name == "Fov Lag"      ? 200
                                   : name == "Aim Distance" ? 4000
                                   : name == "Aim Fov"      ? 120
                                                            : 2);
                slider(id, l + 40, y0 + 43, 190, v, mx);
                if (tap(l + 12, y0 + 29, 22, 24))
                    v = std::max(0.f, v - 1);
                if (tap(l + 235, y0 + 29, 22, 24))
                    v = std::min(mx, v + 1);
                text(l + 13, y0 + 18, name, 12.5f, fg);
                text(l + 250, y0 + 18,
                     num(v) + (mx > 1000                 ? " m"
                               : name == "With Glow"     ? ".0"
                               : name == "Delay to head" ? " ms"
                               : mx == 1000 || mx == 360 ? " °"
                                                         : ""),
                     12, fg, 1);
                float pos = 190 * ease(id, v / mx, 40);
                rect(l + 38, y0 + 39, 194, 8, rgb(0x16181c), 4);
                rect(l + 38, y0 + 39, pos, 8, accent, 4);
                text(l + 23, y0 + 42, "-", 12, fg, .5f);
                text(l + 246, y0 + 42, "+", 12, fg, .5f);
                rect(l + 31 + pos, y0 + 36, 18, 14, rgb(0xb4b7b7), 3);
                for (int q = -1; q <= 1; q++)
                    line(l + 40 + pos + q * 4, y0 + 38, l + 40 + pos + q * 4, y0 + 48, rgb(0x505253), 1);
            } else if (c == '%') {
                if (name == "Hold Key" && !keys.count(id))
                    keys[id] = "Mouse 1";
                text(l + 12, mid, name, 11.9f, fg);
                float tagX = l + 16 + width(name, 11.9f);
                if (page == 3 && !side)
                    icon(tagX + 9, mid - 1, j < 2 ? 0xf071 : 0xf54c, 13,
                         j < 2 ? rgb(0xffe11b) : rgb(0xec1c19));
                if ((page == 2 && !side && j > 1) || (page == 3 && side && (j == 2 || j >= 5 && j < 10)))
                    text(tagX, mid, "- New", 11.6f, rgb(0x62f46e));
                key(id, l + 150, mid - 13, 79, 26, fg, rgb(0x13161c));
                rect(l + 230, mid - 13, 27, 26, rgb(0x15181e), 3);
                icon(l + 243, mid - 1, 0xf11c, 11, fg);
                if (tap(l + 228, mid - 14, 29, 28))
                    bind = id;
            } else if (c == '?') {
                bool wide = name == "Select Mode";
                auto choices = name == "Target"              ? "Neck|Head|Chest"
                               : name == "ESP Performance"   ? "Complex|Lite|Poor"
                               : name == "Chams Advance"     ? "None|Sky|Outline"
                               : wide                        ? "Aimbot Memory|Aimbot Best|Off"
                               : name == "Notification Type" ? "Out|In|Silent"
                               : name == "ESP Box"           ? "Corner|Full|Outline"
                               : name == "Select Version:"   ? "Normal|Lite|Custom"
                               : name == "Lines Mode"        ? "Top|Middle|Bottom"
                               : name == "Visible Mode"      ? "Hold|Toggle"
                                                             : "Lite|Normal|High";
                text(l + 13, mid, name, 12.2f, fg);
                float w = wide ? 157 : 103, dx = l + 257 - w;
                rect(dx, mid - 14, w, 28, rgb(0x15181c), 3);
                line(l + 229, mid - 13, l + 229, mid + 13, fade(white, .082f));
                text(dx + 9, mid, split(choices)[int(val(id, name == "ESP Performance" ? 1 : 0))],
                     wide ? 10.4f : 11.5f, white);
                icon(l + 242, mid, 0xf078, 10, fg);
                if (tap(dx, mid - 14, w, 28))
                    open(id, 0, l + 103, mid + 16, 154, choices);
            } else if (c == '>') {
                float v = warmth(id, hot(l + 13, mid - 14, 244, 28));
                rect(l + 13, mid - 14, 244, 28, mix(rgb(0x15181a), accent, v), 4);
                text(l + 135, mid, name, 12, white, .5f);
                if (tap(l + 13, mid - 14, 244, 28)) {
                    feedback(name + "  /  Preview");
                    if (name == "Enable Hooks")
                        expanded = !expanded;
                }
            } else if (c == '~') {
                text(l + 12, mid, name, 11.6f, accent);
                text(l + 87, mid, expanded ? "Enabled" : "Disabled", 11.6f,
                     expanded ? rgb(0x4fe160) : rgb(0xe63732));
            } else {
                auto &v = val(id, c == '!' || c == '*');
                auto marker = name.find('$');
                bool pick = marker != std::string::npos;
                if (pick) {
                    name.resize(marker);
                    if (name == "Visible / Not Visible") {
                        col = rgb(0xff0010);
                        name = "Visible | Not Visible";
                    }
                    if (name == "Chams Glow Animado" || name == "Chams Solido" || name == "Chams Black")
                        col = rgb(0xff00ed);
                    if (name == "Chams Outline" || name == "Chams Wireframe")
                        col = rgb(0x9fe0fa);
                    if (name == "Chams Wukong" || name == "Chams Naruto")
                        col = rgb(0x00fefe);
                    auto &color = colors.try_emplace(id, col).first->second;
                    glow(l + 242, mid, 8, fade(color, .47f));
                    rect(l + 233, mid - 9, 18, 18, color, 3);
                    if (tap(l + 229, mid - 12, 26, 24))
                        open(id, 1, l + 33, mid + 16, 222);
                    if (name == "Visible | Not Visible" || name == "Visible / Not Visible") {
                        C &g = colors.try_emplace(24000, rgb(0x00ff32)).first->second;
                        rect(l + 205, mid - 9, 18, 18, g, 3);
                        if (tap(l + 200, mid - 13, 28, 26))
                            open(24000, 1, l + 28, mid + 16, 222);
                    }
                }
                bool row = hot(l + 10, y0, 212, rh);
                if (tap(l + 10, y0, 211, rh))
                    v = 1 - v;
                float f = ease(id, v), hv = warmth(id, row);
                rect(l + 13, mid - 10, 20, 20, mix(mix(rgb(0x14171a), rgb(0x292d32), hv), accent, f), 3);
                checkmark(l + 23, mid, f, white, .8f);
                text(l + 41, mid, name, name.size() > 19 ? 11.1f : 12.3f, fg);
                if ((page == 0 && side) || name == "Aimbot Assist") {
                    bool warn = page == 0 && j >= 3 && j <= 4;
                    icon(l + 56 + width(name, 12.3f), mid, warn ? 0xf54c : 0xf071, 13,
                         warn ? rgb(0xfe1b1b) : rgb(0xffe613));
                }
            }
            if (c != '*' && c != '~' && page != 4 && !(page == 1 && tab == 1 && !side) &&
                !(page == 3 && side))
                line(l + 12, y0 + rh, l + 257, y0 + rh, fade(white, .14f));
            y0 += rh;
        }
        pop();
        can = old;
        alpha = outer;
    };
    if (page == 5) {
        group(0, 0, 410, "Settings", "General Configuration", 0xf013,
              "%Hide Menu|Stream Mode|Kill Emulator|!Show Keybin Tabs|!Discord RPC|Timer Match");
        group(1, 0, 410, "Main UI", "Configure the UI", 0xf013,
              "@Accent Color|!Show Particles|!Notification Sounds|?Notification Type|High "
              "Performance|!Custom Mouse");
    } else if (page == 1) {
        if (tab == 0) {
            group(0, 0, 410, "Visuals - Chams", "Highlight enemies", 0xf06e,
                  "Chams Basic 3D|Chams Glow RGB|Visible / Not Visible$|Chams Celeste$|Chams Glow "
                  "Animado$|Chams Solido$|Chams Outline$|Chams Wireframe$|Chams Black$");
            group(1, 0, 201, "Visuals - Config", "Set the configuration", 0xf013, "#With Glow|#Range Chams");
            group(1, 209, 201, "Chams Advance", "Highlight Special", 0xf06e,
                  "Chams Wukong$|Chams Naruto$|Chams Sky$|?Chams Advance");
        } else if (tab == 1 && expanded) {
            group(0, 0, 410, "Visuals - ESP", "Draw enemies", 0xf0ac,
                  "*ESP Lines$|?Lines Mode|*ESP Box$|?ESP Box|*ESP Name$|*ESP Distance$|*ESP Skeleton|*ESP "
                  "Health Bar|*ESP Rank$|*ESP Weapon Icon$|*ESP Weapon Name$");
            group(1, 0, 410, "ESP Advance", "Customize Advance ESP", 0xf0ac,
                  "?ESP Performance|Colors$|#Distance ESP|!ESP Editor|!Fast Activation");
        } else if (tab == 1) {
            group(0, 0, 410, "Visuals - ESP", "Draw enemies", 0xf0ac,
                  "?Select Version:|>Enable Hooks|Kernel Bridge Mode|!Automatically Open Game|Anti Cheat "
                  "Request|~SDK Hook:|~ESP Hook:|~AC Hook:");
        } else
            library(x + 90, startY);
    } else if (page == 0) {
        group(0, 0, 410, tab ? "Rage V7A" : "Aimbot External", "Read memory and aim", 0xf135,
              "?Select Mode|>Enable Aimbot|%Select Aimbot Key|?Target|#Aim Fov|#Aim Distance|Force Update");
        group(1, 0, 410, "Helper - Functions", "Enable additional options", 0xf7d9,
              "Target Snap|Fast Fire|No Recoil V2|No Hit Delay|Quick Swap|Fast Reload|Switch Gun|Range");
    } else if (page == 2) {
        group(0, 0, 410, "Fake Lag - Conditions", "Freeze enemies", 0xf1eb,
              "%Freeze Automatic|%Freeze Manual|%Fix V2.1|%Fix Break");
        group(1, 0, 410, "Fake Lag - Advance", "Freeze the time", 0xf1eb,
              "%Flush Lag|%Ghost Lag|%Teleport Lag");
    } else if (page == 3) {
        group(0, 0, 410, "Functions - Code", "Read Memory", 0xf1eb,
              "%Speed Code - V1|%Speed Code - V2|%Fast Fire - Code");
        group(1, 0, 410, "Functions - Offsets", "Full Activation", 0xf135,
              "%Teleport Global|%Under Player|%Speed Lite|%Wall Hack V7A|%Invert Player|%TP Wall|%Climb "
              "Up|%Tilt Enemy|%Force Magnet|%Cover Shots|%Back Jump|%Tela Parada|%Climb Structures|%Levitate "
              "Me|%Vision Hack|%Speed Hack|%360 Movement|%No Clip|%Reset Guest");
    } else {
        group(0, 0, 410, tab ? "Aimbot Mouse" : "Aimbot Visible", "Shot Visible Enemies", 0xf135,
              "Aimbot Visible|?Visible Mode|%Hold Key|#Aimbot Visible Force|!Ignore Knocked");
        group(1, 0, 181, "Aimbot Lag", "Freeze Enemies in fov", 0xf2dc, "Aimbot Lag|!Show Fov Lag|#Fov Lag");
        group(1, 189, 221, "Aimbot Assist", "Auto hit the enemy", 0xf185,
              "Aimbot Assist|%Hold Key|#Delay to head|!Ignore Knocked");
    }
    alpha = 1;
    sparkle(x, y, 650, 498);
    pop();
    float show = ease(801, page == 1 && tab == 1 && expanded && val(55, 1) ? 1.f : 0.f, 22);
    if (show > .015f) {
        alpha = show;
        bool left = x + 930 > W - insetX();
        preview((left ? x - 280 : x + 660) + (left ? 1 : -1) * 18 * (1 - show), y + 70);
        alpha = 1;
    }
    finish();
    cursor();
}
} // namespace studio
