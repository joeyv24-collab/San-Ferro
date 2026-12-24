// People who never move: the sunbathers, the queue at the cart, the bride. Built into the scenery, so they cost nothing to animate.
// Same proportions as the living ones (src/cast.cpp) at about a fifth of the triangles. The shared pieces of world.cpp's sets and roofs.
enum { MQ_STAND, MQ_CHEER, MQ_SIT, MQ_PHONE, MQ_LIE, MQ_SOAK, MQ_DOG };
static void mannequin(::town::Art &A, M4 M, int pose, RGB sk, RGB hr, RGB top, RGB bot, float k = 1.24f) {   // stands at M's origin, looking along +z
    const float keep = A.iw; A.iw = std::min(keep, 0.06f); M = M * m4scale(pose == MQ_SIT ? 1.06f : k);
    if (pose == MQ_LIE) M = M * m4trans(0, 0.17f, 1.0f) * m4rotx(-PI / 2); else if (pose == MQ_SOAK) M = M * m4trans(0, -0.86f, 0);
    if (pose == MQ_DOG) {   // hands down, tail up, no thoughts
        A.at(M); for (int e = -1; e <= 1; e += 2) { V3 p[2] = {{e * 0.16f, 0.04f, 0.72f}, {e * 0.13f, 0.98f, 0.02f}}; float q[2] = {0.09f, 0.15f}; A.tube(p, q, 2, 4, [&](int, int) { return bot; }, 1, false); V3 a[2] = {{e * 0.32f, 0.05f, -1.12f}, {e * 0.29f, 0.62f, -0.52f}}; float w[2] = {0.07f, 0.10f}; A.tube(a, w, 2, 4, [&](int, int) { return sk; }, 1, false); }
        V3 b[3] = {{0, 0.94f, 0.10f}, {0, 0.90f, -0.14f}, {0, 0.56f, -0.62f}}; float w[3] = {0.24f, 0.25f, 0.24f}; A.tube(b, w, 3, 6, [&](int i, int) { return i ? top : bot; }, 1, true); A.blob({0, 0.36f, -0.72f}, {0.2f, 0.23f, 0.2f}, 6, 4, hr, true); A.iw = keep; A.home(); return;
    }
    A.at(M); const float s = pose == MQ_SIT ? -0.42f : 0; const bool lie = pose == MQ_LIE;
    if (pose != MQ_SOAK) for (int e = -1; e <= 1; e += 2) if (pose == MQ_SIT) { V3 p[3] = {{e * 0.16f, 0.52f, -0.05f}, {e * 0.17f, 0.52f, 0.46f}, {e * 0.17f, 0.04f, 0.50f}}; float q[3] = {0.15f, 0.12f, 0.09f}; A.tube(p, q, 3, 4, [&](int, int) { return bot; }, 1, false); } else { V3 p[2] = {{e * (lie ? 0.21f : 0.15f), 0.02f, 0.02f}, {e * 0.13f, 0.92f, 0}}; float q[2] = {0.10f, 0.15f}; A.tube(p, q, 2, 4, [&](int, int) { return bot; }, 1, lie); }
    { M4 T = m4id(); T.m[0] = 1.28f; T.m[10] = 0.82f; A.at(M * m4trans(0, s, 0) * T); static const float B[4][2] = {{0.22f, 0.84f}, {0.25f, 1.12f}, {0.30f, 1.44f}, {0.13f, 1.66f}}; A.lathe({0, 0, 0}, B, 4, 6, [&](int kk, int) { return kk == 2 ? shade(top, 1.08f) : top; }); A.at(M * m4trans(0, s, 0)); }
    for (int e = -1; e <= 1; e += 2) { const bool ph = pose == MQ_PHONE && e > 0, up = pose == MQ_CHEER, soak = pose == MQ_SOAK; V3 p[3] = {{e * 0.36f, 1.50f, 0}, up ? V3{e * 0.56f, 1.86f, 0.04f} : ph ? V3{0.42f, 1.24f, 0.24f} : soak ? V3{e * 0.62f, 1.36f, -0.10f} : V3{e * 0.46f, 1.20f, 0.02f}, up ? V3{e * 0.60f, 2.30f, 0.06f} : ph ? V3{0.26f, 1.50f, 0.52f} : soak ? V3{e * 0.92f, 1.28f, -0.16f} : lie ? V3{e * 0.62f, 0.94f, 0.04f} : V3{e * 0.46f, 0.92f, pose == MQ_SIT ? 0.30f : 0.12f}}; float q[3] = {0.11f, 0.085f, 0.07f}; A.tube(p, q, 3, 4, [&](int kk, int) { return kk ? sk : top; }, 1, false); if (ph) A.box(0.18f, 1.46f, 0.52f, 0.34f, 1.72f, 0.56f, rgb(40, 40, 54)); }
    A.blob({0, 1.86f, 0.03f}, {0.215f, 0.25f, 0.215f}, 6, 4, sk, false); A.blob({0, lie ? 1.99f : 1.955f, lie ? 0.0f : -0.045f}, {0.255f, 0.235f, 0.245f}, 6, 4, hr, true); A.iw = keep; A.home();
}
