// bake.cpp: the light on the models of a level, worked out beforehand: lamps with soft shadows, two bounces, corners and grooves that get less.
// bake light|touch|see <in> <out>. vortex.py compiles it, writes what it reads and starts it
// touch: how much each lamp that changes gives to each chart. see: which models are in sight from each cube of the level that one can get to
#include <cstdio>
#include <string>
#include <cstdlib>
#include <cmath>
#include <cstdint>
#include <vector>
#include <thread>
#include <atomic>
#include <mutex>
#include <algorithm>
#include <unordered_map>
#include <chrono>
struct V { float x = 0, y = 0, z = 0; float& operator[](int i) { return (&x)[i]; } float operator[](int i) const { return (&x)[i]; } };
static V operator+(V a, V b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
static V operator-(V a, V b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
static V operator*(V a, float s) { return { a.x * s, a.y * s, a.z * s }; }
static V operator*(V a, V b) { return { a.x * b.x, a.y * b.y, a.z * b.z }; }
static float dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static V cross(V a, V b) { return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }
static float length(V a) { return std::sqrt(dot(a, a)); }
static V unit(V a) { return a * (1.0f / std::max(length(a), 1e-9f)); }
static float clamp01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
static float ramp(float a, float b, float v) { v = clamp01((v - a) / (b - a)); return v * v * (3 - 2 * v); }

struct Solid { V p[3], albedo, glow; int32_t of; }; // what stops light; of: which model
struct Lamp { V at, colour; float radius, size; int32_t effect, group; }; // group: -1 steady, else which of those that change
struct Corner { float u, v; V p, n; float h; };     // u, v: dots in its chart. h: how far it stands out
struct Face { Corner c[3]; float glow; };
struct Chart { int32_t atlas, x, y, w, h, first, count, unlit; float step; int32_t relief; float m[6]; V X, Y; }; // step: units from dot to dot. relief: which of those below, or -1; m: from the dots to its places; X, Y: the axes of the dots
struct Relief { int32_t w, h, first; }; // a normal map, made of a texture: how steep it is at each place, across and down, and how smooth
struct Atlas { int32_t w, h, frames, groups, group[6]; float weight[16][6]; }; // frames: so many pictures, with so much of each of the lamps that change

struct Bvh // boxes in boxes around the triangles
{
	struct Node { V lo, hi; int32_t a, n; }; // n > 0: triangles from a; else its two parts at a and a + 1
	std::vector<Node> nodes; std::vector<int> order; std::vector<V> t0, e1, e2; const std::vector<Solid>& s;
	Bvh(const std::vector<Solid>& solids) : s(solids)
	{
		order.resize(s.size()); std::vector<V> mid(s.size()); for (size_t i = 0; i < s.size(); i++) { order[i] = (int)i; mid[i] = (s[i].p[0] + s[i].p[1] + s[i].p[2]) * (1 / 3.0f); }
		nodes.reserve(s.size() * 2); nodes.push_back({}); split(0, 0, (int)s.size(), mid);
		for (int i : order) { t0.push_back(s[i].p[0]); e1.push_back(s[i].p[1] - s[i].p[0]); e2.push_back(s[i].p[2] - s[i].p[0]); }
	}
	static void grow(V& lo, V& hi, V p) { for (int k = 0; k < 3; k++) { lo[k] = std::min(lo[k], p[k]); hi[k] = std::max(hi[k], p[k]); } }
	void split(int n, int a, int b, const std::vector<V>& mid)
	{
		V lo{ 1e9f, 1e9f, 1e9f }, hi{ -1e9f, -1e9f, -1e9f }, ml = lo, mh = hi;
		for (int i = a; i < b; i++) { for (V p : s[order[i]].p) grow(lo, hi, p); grow(ml, mh, mid[order[i]]); }
		nodes[n] = { lo - V{ .01f, .01f, .01f }, hi + V{ .01f, .01f, .01f }, a, b - a }; if (b - a <= 4) return;
		float best = 1e30f; int axis = -1; float at = 0;
		for (int k = 0; k < 3; k++)
		{
			const int bins = 16; if (mh[k] - ml[k] < 1e-3f) continue; V bl[bins], bh[bins]; int c[bins] = {};
			for (int i = 0; i < bins; i++) bl[i] = { 1e9f, 1e9f, 1e9f }, bh[i] = { -1e9f, -1e9f, -1e9f };
			for (int i = a; i < b; i++) { int q = std::min(bins - 1, (int)((mid[order[i]][k] - ml[k]) / (mh[k] - ml[k]) * bins)); c[q]++; for (V p : s[order[i]].p) grow(bl[q], bh[q], p); }
			auto area = [](V l, V h) { V d = h - l; return d.x * d.y + d.y * d.z + d.z * d.x; };
			for (int q = 1; q < bins; q++)
			{
				V l1{ 1e9f, 1e9f, 1e9f }, h1{ -1e9f, -1e9f, -1e9f }, l2 = l1, h2 = h1; int c1 = 0, c2 = 0;
				for (int i = 0; i < bins; i++) if (c[i]) { if (i < q) { grow(l1, h1, bl[i]); grow(l1, h1, bh[i]); c1 += c[i]; } else { grow(l2, h2, bl[i]); grow(l2, h2, bh[i]); c2 += c[i]; } }
				if (c1 && c2) { float cost = area(l1, h1) * c1 + area(l2, h2) * c2; if (cost < best) { best = cost; axis = k; at = ml[k] + (mh[k] - ml[k]) * q / bins; } }
			}
		}
		if (axis < 0) return;
		int m = (int)(std::partition(order.begin() + a, order.begin() + b, [&](int i) { return mid[i][axis] < at; }) - order.begin()); if (m == a || m == b) m = (a + b) / 2;
		int c = (int)nodes.size(); nodes.push_back({}); nodes.push_back({}); nodes[n].a = c; nodes[n].n = 0; split(c, a, m, mid); split(c + 1, m, b, mid);
	}
	int hit(V o, V d, float& far, bool any) const // which triangle, or -1; far: how far off
	{
		V inv{ 1 / (std::abs(d.x) < 1e-9f ? 1e-9f : d.x), 1 / (std::abs(d.y) < 1e-9f ? 1e-9f : d.y), 1 / (std::abs(d.z) < 1e-9f ? 1e-9f : d.z) }; int stack[64], top = 0, found = -1; stack[top++] = 0;
		auto enter = [&](const Node& n) { float a = 0, b = far; for (int k = 0; k < 3; k++) { float p = (n.lo[k] - o[k]) * inv[k], q = (n.hi[k] - o[k]) * inv[k]; if (p > q) std::swap(p, q); a = std::max(a, p); b = std::min(b, q); } return a <= b ? a : 1e30f; };
		while (top)
		{
			const Node& n = nodes[stack[--top]];
			if (n.n) { for (int i = n.a; i < n.a + n.n; i++)
			{
				V p = cross(d, e2[i]); float det = dot(e1[i], p); if (std::abs(det) < 1e-9f) continue; float f = 1 / det; V q = o - t0[i]; float u = dot(q, p) * f; if (u < -1e-5f || u > 1.00001f) continue;
				V r = cross(q, e1[i]); float v = dot(d, r) * f; if (v < -1e-5f || u + v > 1.00001f) continue; float t = dot(e2[i], r) * f; if (t > 1e-3f && t < far) { far = t; found = order[i]; if (any) return found; }
			} continue; }
			float a = enter(nodes[n.a]), b = enter(nodes[n.a + 1]); int c = n.a, e = n.a + 1; if (a > b) { std::swap(a, b); std::swap(c, e); }
			if (b < 1e29f) stack[top++] = e; if (a < 1e29f) stack[top++] = c;
		}
		return found;
	}
};
template<class F> static void each(int n, F f) { std::atomic<int> next{ 0 }; std::vector<std::thread> t; for (unsigned i = 0; i < std::max(1u, std::thread::hardware_concurrency() - 2); i++) t.emplace_back([&] { for (int k; (k = next++) < n;) f(k); }); for (auto& x : t) x.join(); }
template<class T> static void load(FILE* f, std::vector<T>& v) { int32_t n; if (fread(&n, 4, 1, f) != 1) exit(1); v.resize(n); if (n && fread(v.data(), sizeof(T), n, f) != (size_t)n) exit(1); }

static float falloff(const Lamp& l, float d) { float v = std::sqrt(d * d / (l.radius * l.radius) + 1e-4f); return std::min((1 + 2 * v * v * v - 3 * v * v) / v, 1.0f); } // the engine's own
static float amount(const Lamp& l, V p, V n) // without what stands in between
{
	V to = l.at - p; float d = length(to); if (d >= l.radius || d < .01f) return 0;
	if (l.effect == 17) return std::max(1 - (to.x * to.x + to.y * to.y) / (l.radius * l.radius), 0.0f) * ramp(1, .6f, d / l.radius);
	return falloff(l, d) * std::max(dot(to, n) / d, 0.0f);
}
static float gloss(const Lamp& l, V p, V n, V flat, float smooth) // what it throws back towards who stands before it: a small bright spot where it is smooth, a wide faint one where it is rough
{
	V to = l.at - p; float d = length(to); if (smooth <= 0 || l.effect == 17 || d >= l.radius || d < .01f) return 0;
	to = to * (1 / d); const float s = 5 + 40 * smooth * smooth; return falloff(l, d) * ramp(0, .3f, dot(to, flat)) * smooth * .06f * (s + 8) / 8 * std::pow(std::max(dot(n, unit(to + flat)), 0.0f), s);
}
static float seen(const Bvh& b, const Lamp& l, V p, V N, int rays)
{
	float s = 0; V z = unit(l.at - p), x = unit(cross(z, std::abs(z.z) < .9f ? V{ 0, 0, 1 } : V{ 1, 0, 0 })), y = cross(z, x); V from = p + N * .8f + z * .3f;
	for (int i = 0; i < rays; i++)
	{
		float r = l.size * std::sqrt((i + .5f) / rays), a = i * 2.3999632f; V to = l.at + x * (r * std::cos(a)) + y * (r * std::sin(a)) - from; float d = length(to), far = d - l.size - 2; 
		if (far <= 0 || b.hit(from, to * (1 / d), far, true) < 0) s++;
	}
	return s / rays;
}
// Cubes that one can get to from where the players start; from some places in each, which models are in sight
static int see(const Bvh& tree, const std::vector<Solid>& solids, const std::vector<float>& knobs, const std::vector<V>& starts, const char* path)
{
	const V lo{ knobs[3], knobs[4], knobs[5] }; const float cube = knobs[6]; const int nx = (int)knobs[7], ny = (int)knobs[8], nz = (int)knobs[9], models = (int)knobs[10], Places = 27, Looks = 3000;
	std::vector<V> at(nx * ny * nz * Places); std::vector<uint8_t> open(at.size()), been(at.size());
	auto place = [&](int c, int k) { return lo + V{ c % nx + (k % 3 * 2 + 1) / 6.0f, c / nx % ny + (k / 3 % 3 * 2 + 1) / 6.0f, c / nx / ny + (k / 9 * 2 + 1) / 6.0f } * cube + V{ .37f, .21f, .43f }; };
	auto free = [&](V p) { int good = 0; for (int i = 0; i < 6; i++) { V d; d[i / 2] = i & 1 ? 1.0f : -1.0f; d = unit(d + V{ .013f, .017f, .011f }); float far = 1e5f; int t = tree.hit(p, d, far, false); if (t < 0) return false; good += dot(cross(solids[t].p[1] - solids[t].p[0], solids[t].p[2] - solids[t].p[0]), d) < 0; } return good >= 5; }; // what it meets faces it
	each(nx * ny * nz, [&](int c) { for (int k = 0; k < Places; k++) { at[c * Places + k] = place(c, k); open[c * Places + k] = free(at[c * Places + k]); } });
	std::vector<int> todo; auto link = [&](V a, V b) { V d = b - a; float far = length(d); return tree.hit(a, d * (1 / far), far, true) < 0; };
	auto index = [&](int x, int y, int z, int k) { return ((z * ny + y) * nx + x) * Places + k; };
	for (size_t i = 0; i < at.size(); i++) if (open[i]) for (V s : starts) if (!been[i] && length(s - at[i]) < cube * .75f && link(s, at[i])) { been[i] = 1; todo.push_back((int)i); }
	while (!todo.empty())
	{
		int i = todo.back(); todo.pop_back(); int c = i / Places, k = i % Places, X = c % nx * 3 + k % 3, Y = c / nx % ny * 3 + k / 3 % 3, Z = c / nx / ny * 3 + k / 9;
		for (int q = 0; q < 6; q++) { int x = X + (q == 0) - (q == 1), y = Y + (q == 2) - (q == 3), z = Z + (q == 4) - (q == 5); if (x < 0 || y < 0 || z < 0 || x >= nx * 3 || y >= ny * 3 || z >= nz * 3) continue; int j = index(x / 3, y / 3, z / 3, x % 3 + y % 3 * 3 + z % 3 * 9); if (open[j] && !been[j] && link(at[i], at[j])) { been[j] = 1; todo.push_back(j); } }
	}
	std::vector<std::vector<uint8_t>> sets(nx * ny * nz); int known = 0;
	each(nx * ny * nz, [&](int c)
	{
		auto& s = sets[c]; for (int k = 0; k < Places; k++) if (been[c * Places + k]) { if (s.empty()) s.assign(models, 0); for (int i = 0; i < Looks; i++) { float z = 1 - (2 * i + 1) / (float)Looks, r = std::sqrt(1 - z * z), a = i * 2.3999632f + k, far = 1e5f; int t = tree.hit(at[c * Places + k], unit({ r * std::cos(a), r * std::sin(a), z }), far, false); if (t >= 0) s[solids[t].of] = 1; } }
	});
	std::vector<uint8_t> all(sets.size() * (models + 1)); // what the cubes around see too: one may look through a slit just there
	each((int)sets.size(), [&](int c) { int x = c % nx, y = c / nx % ny, z = c / nx / ny; uint8_t* o = &all[(size_t)c * (models + 1)]; for (int dz = -1; dz <= 1; dz++) for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) { int X = x + dx, Y = y + dy, Z = z + dz; if (std::abs(dx) + std::abs(dy) + std::abs(dz) > 1 && !sets[c].empty() || X < 0 || Y < 0 || Z < 0 || X >= nx || Y >= ny || Z >= nz) continue; auto& s = sets[(Z * ny + Y) * nx + X]; if (s.empty()) continue; o[0] = 1; for (int m = 0; m < models; m++) o[m + 1] |= s[m]; } });
	for (auto& s : sets) known += !s.empty(); fprintf(stderr, "%d cubes of %zu can be reached\n", known, sets.size());
	FILE* f = fopen(path, "wb"); fwrite(all.data(), 1, all.size(), f); fclose(f); return 0;
}
int main(int argc, char** argv)
{
	auto start = std::chrono::steady_clock::now(); auto say = [&](const char* w) { fprintf(stderr, "%s after %.1f s\n", w, std::chrono::duration<float>(std::chrono::steady_clock::now() - start).count()); };
	const std::string what = argv[1]; FILE* f = fopen(argv[2], "rb"); if (!f) return 1;
	std::vector<Solid> solids; std::vector<Lamp> lamps; std::vector<Face> faces; std::vector<Chart> charts; std::vector<Atlas> atlases; std::vector<float> knobs; std::vector<V> starts;
	load(f, solids); load(f, lamps); load(f, faces); load(f, charts); load(f, atlases); load(f, knobs); load(f, starts); std::vector<Relief> reliefs; std::vector<float> steep; load(f, reliefs); load(f, steep); fclose(f);
	const float Bounce = knobs[0], Gain = knobs[1], Dim = knobs[2]; Bvh tree(solids); say("tree");
	if (what == "see") return see(tree, solids, knobs, starts, argv[3]);

	// Every chart as dots: where each is, and how it faces
	struct Dot { V p, n; float h, glow, smooth; V flat; }; struct Sheet { std::vector<Dot> dot; std::vector<uint8_t> on; std::vector<V> around; int cw, ch; };
	std::vector<Sheet> sheets(charts.size()); const int Coarse = 10; 
	each((int)charts.size(), [&](int i)
	{
		const Chart& c = charts[i]; Sheet& s = sheets[i]; s.dot.assign(c.w * c.h, {}); s.on.assign(c.w * c.h, 0); std::vector<float> deep(c.w * c.h * 4, -1e9f), part(c.w * c.h, 0); std::vector<Dot> fine(c.w * c.h * 4);
		for (int k = c.first; k < c.first + c.count; k++)
		{
			const Face& t = faces[k]; auto X = [&](int q) { return t.c[q].u * 2 - .5f; }; auto Y = [&](int q) { return t.c[q].v * 2 - .5f; };
			float det = (X(1) - X(0)) * (Y(2) - Y(0)) - (X(2) - X(0)) * (Y(1) - Y(0)); if (std::abs(det) < 1e-7f) continue;
			int x0 = std::max(0, (int)std::floor(std::min({ X(0), X(1), X(2) }))), x1 = std::min(c.w * 2 - 1, (int)std::ceil(std::max({ X(0), X(1), X(2) }))), y0 = std::max(0, (int)std::floor(std::min({ Y(0), Y(1), Y(2) }))), y1 = std::min(c.h * 2 - 1, (int)std::ceil(std::max({ Y(0), Y(1), Y(2) })));
			for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++)
			{
				float b = ((x - X(0)) * (Y(2) - Y(0)) - (X(2) - X(0)) * (y - Y(0))) / det, g = ((X(1) - X(0)) * (y - Y(0)) - (x - X(0)) * (Y(1) - Y(0))) / det, a = 1 - b - g; if (a < -1e-4f || b < -1e-4f || g < -1e-4f) continue;
				float h = t.c[0].h * a + t.c[1].h * b + t.c[2].h * g; int q = y * c.w * 2 + x; if (h <= deep[q]) continue; deep[q] = h;
				fine[q] = { t.c[0].p * a + t.c[1].p * b + t.c[2].p * g, t.c[0].n * a + t.c[1].n * b + t.c[2].n * g, h, t.glow, 0, {} };
			}
		}
		for (int y = 0; y < c.h; y++) for (int x = 0; x < c.w; x++)
		{
			Dot d{}; int n = 0; for (int q : { 0, 1 }) for (int r : { 0, 1 }) { int k = (y * 2 + q) * c.w * 2 + x * 2 + r; if (deep[k] > -1e8f) { d.p = d.p + fine[k].p; d.n = d.n + fine[k].n; d.h += fine[k].h; d.glow += fine[k].glow; n++; } }
			if (n) { float m = 1.0f / n; d.p = d.p * m; d.n = unit(d.n); d.h *= m; d.glow *= m; s.dot[y * c.w + x] = d; s.on[y * c.w + x] = 1; }
		}
		if (c.relief >= 0) for (int y = 0; y < c.h; y++) for (int x = 0; x < c.w; x++) // the normal leans as the picture is carved there
		{
			if (!s.on[y * c.w + x]) continue; const Relief& r = reliefs[c.relief]; const float i = x + .5f, j = y + .5f, u = c.m[0] * i + c.m[1] * j + c.m[2] - .5f, v = c.m[3] * i + c.m[4] * j + c.m[5] - .5f; const int U = (int)std::floor(u), W = (int)std::floor(v); float a = 0, b = 0, e = 0;
			for (int q : { 0, 1 }) for (int p : { 0, 1 }) { const float* g = &steep[(r.first + (size_t)(((W + q) % r.h + r.h) % r.h) * r.w + ((U + p) % r.w + r.w) % r.w) * 3]; const float k = (p ? u - U : 1 - u + U) * (q ? v - W : 1 - v + W); a += g[0] * k; b += g[1] * k; e += g[2] * k; }
			V& n = s.dot[y * c.w + x].n; s.dot[y * c.w + x].flat = n; s.dot[y * c.w + x].smooth = e; n = unit(n - c.X * ((a * c.m[0] + b * c.m[3]) / c.step) - c.Y * ((a * c.m[1] + b * c.m[4]) / c.step));
		}
		s.cw = c.w / Coarse + 2; s.ch = c.h / Coarse + 2;
	});
	say("dots");
	auto nearest = [&](const Chart& c, const Sheet& s, int x, int y, int reach) { int best = -1, far = reach * reach + 1; for (int j = std::max(0, y - reach); j <= std::min(c.h - 1, y + reach); j++) for (int i = std::max(0, x - reach); i <= std::min(c.w - 1, x + reach); i++) { int d = (i - x) * (i - x) + (j - y) * (j - y); if (d < far && s.on[j * c.w + i]) { far = d; best = j * c.w + i; } } return best; };

	// Light that comes back from the walls: kept in small cubes, by the way the wall faces
	struct Probe { int chart, at; V direct, around; float open; }; std::vector<Probe> probes; std::vector<std::vector<int>> index(charts.size());
	for (size_t i = 0; i < charts.size(); i++) { const Sheet& s = sheets[i]; index[i].assign(s.cw * s.ch, -1); for (int y = 0; y < s.ch; y++) for (int x = 0; x < s.cw; x++) { int d = nearest(charts[i], s, x * Coarse, y * Coarse, Coarse * 3 / 4); if (d >= 0) { index[i][y * s.cw + x] = (int)probes.size(); probes.push_back({ (int)i, d, {}, {}, 0 }); } } }
	auto key = [](V p, V n) { int a = std::abs(n.x) > std::abs(n.y) ? (std::abs(n.x) > std::abs(n.z) ? 0 : 2) : std::abs(n.y) > std::abs(n.z) ? 1 : 2; int s = n[a] > 0; auto q = [](float v) { return (uint64_t)((int)std::floor(v / 24) + 4096); }; return q(p.x) | q(p.y) << 16 | q(p.z) << 32 | (uint64_t)(a * 2 + s) << 48; };
	if (what == "touch")
	{
		int groups = 0; for (auto& l : lamps) groups = std::max(groups, l.group + 1); std::vector<float> most(charts.size() * groups); std::mutex lock;
		each((int)probes.size(), [&](int i) { const Probe& b = probes[i]; if (charts[b.chart].unlit) return; const Dot& d = sheets[b.chart].dot[b.at]; for (const Lamp& l : lamps) if (l.group >= 0) { float a = amount(l, d.p, d.n) * std::max({ l.colour.x, l.colour.y, l.colour.z }); if (a > .01f) { if (l.effect != 17) a *= seen(tree, l, d.p, d.n, 4); std::lock_guard<std::mutex> g(lock); float& m = most[b.chart * groups + l.group]; m = std::max(m, a); } } });
		f = fopen(argv[3], "wb"); fwrite(most.data(), 4, most.size(), f); fclose(f); return 0;
	}
	each((int)probes.size(), [&](int i) { Probe& b = probes[i]; if (charts[b.chart].unlit) return; const Dot& d = sheets[b.chart].dot[b.at]; for (const Lamp& l : lamps) { float a = amount(l, d.p, d.n); if (a > .004f) b.direct = b.direct + l.colour * (a * (l.group < 0 ? 1 : .6f) * (l.effect == 17 ? 1 : seen(tree, l, d.p, d.n, 4))); } });
	say("lamps on the probes");
	const int Rays = 160; std::vector<V> there(starts.size()); // how light it is in some places in the open
	for (int round = 0; round < 2; round++)
	{
		std::unordered_map<uint64_t, std::pair<V, float>> back; for (const Probe& b : probes) { const Dot& d = sheets[b.chart].dot[b.at]; auto& e = back[key(d.p, d.n)]; e.first = e.first + b.direct + b.around; e.second++; }
		each((int)probes.size(), [&](int i)
		{
			Probe& b = probes[i]; const Dot& d = sheets[b.chart].dot[b.at]; V x = unit(cross(d.n, std::abs(d.n.z) < .9f ? V{ 0, 0, 1 } : V{ 1, 0, 0 })), y = cross(d.n, x), sum; float open = 0;
			for (int k = 0; k < Rays; k++)
			{
				float r = std::sqrt((k + .5f) / Rays), a = k * 2.3999632f, far = 1e5f; V way = unit(x * (r * std::cos(a)) + y * (r * std::sin(a)) + d.n * std::sqrt(1 - r * r)); int t = tree.hit(d.p + d.n * .8f, way, far, false);
				if (t < 0) { open++; continue; } open += std::min(far / 40, 1.0f); V p = d.p + way * far; V n = unit(cross(solids[t].p[1] - solids[t].p[0], solids[t].p[2] - solids[t].p[0])); if (dot(n, way) > 0) n = n * -1;
				auto e = back.find(key(p + n * .5f, n)); if (e != back.end()) sum = sum + solids[t].albedo * e->second.first * (1 / e->second.second); sum = sum + solids[t].glow;
			}
			b.open = open / Rays; b.around = sum * (Bounce / Rays);
		});
		if (round == 1) each((int)starts.size(), [&](int i)
		{
			V p = starts[i], sum, direct; int good = 0; for (int k = 0; k < 6; k++) { V d; d[k / 2] = k & 1 ? 1.0f : -1.0f; d = unit(d + V{ .013f, .017f, .011f }); float far = 1e5f; int t = tree.hit(p, d, far, false); if (t < 0) return; good += dot(cross(solids[t].p[1] - solids[t].p[0], solids[t].p[2] - solids[t].p[0]), d) < 0; }
			if (good < 5) return; // in a wall
			for (const Lamp& l : lamps) { V to = l.at - p; float d = length(to); if (d >= l.radius || d < 1) continue; float a = l.effect == 17 ? amount(l, p, V{}) : falloff(l, d) * .5f * seen(tree, l, p, to * (1 / d), 4); direct = direct + l.colour * (a * (l.group < 0 ? 1 : .6f)); }
			for (int k = 0; k < Rays; k++) { float z = 1 - (2 * k + 1) / (float)Rays, r = std::sqrt(1 - z * z), a = k * 2.3999632f, far = 1e5f; V way{ r * std::cos(a), r * std::sin(a), z }; int t = tree.hit(p, way, far, false); if (t < 0) continue; V q = p + way * far, n = unit(cross(solids[t].p[1] - solids[t].p[0], solids[t].p[2] - solids[t].p[0])); if (dot(n, way) > 0) n = n * -1; auto e = back.find(key(q + n * .5f, n)); if (e != back.end()) sum = sum + solids[t].albedo * e->second.first * (1 / e->second.second); sum = sum + solids[t].glow; }
			there[i] = direct + sum * (Bounce / Rays) + V{ Dim, Dim, Dim };
		});
		say("bounce");
	}
	std::vector<std::vector<std::vector<V>>> out(atlases.size()); for (size_t a = 0; a < atlases.size(); a++) out[a].assign(1 + atlases[a].groups, {}); std::vector<std::vector<uint8_t>> mask(atlases.size());
	for (size_t a = 0; a < atlases.size(); a++) { for (auto& o : out[a]) o.assign(atlases[a].w * atlases[a].h, {}); mask[a].assign(atlases[a].w * atlases[a].h, 0); }
	each((int)charts.size(), [&](int i)
	{
		const Chart& c = charts[i]; Sheet& s = sheets[i]; const Atlas& A = atlases[c.atlas]; const int W = c.w, H = c.h; auto dotAt = [&](int x, int y) { return (size_t)(c.y + y) * A.w + c.x + x; };
		std::vector<float> h(W * H), low(W * H); for (int k = 0; k < W * H; k++) h[k] = s.on[k] ? s.dot[k].h : 0; // how deep each dot lies among those around it
		const int R = std::max(1, (int)std::lround(2.5f / c.step)); { std::vector<float> t(W * H); auto pass = [&](const std::vector<float>& a, std::vector<float>& b, int dx, int dy) { for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { float sum = 0; int n = 0; for (int k = -R; k <= R; k++) { int X = x + dx * k, Y = y + dy * k; if (X >= 0 && Y >= 0 && X < W && Y < H && s.on[Y * W + X]) { sum += a[Y * W + X]; n++; } } b[y * W + x] = n ? sum / n : 0; } }; pass(h, t, 1, 0); pass(t, low, 0, 1); }
		std::vector<V> lit[7]; for (int g = 0; g <= A.groups; g++) lit[g].assign(W * H, {});
		if (!c.unlit)
		{
			V lo{ 1e9f, 1e9f, 1e9f }, hi = lo * -1; for (int k = 0; k < W * H; k++) if (s.on[k]) Bvh::grow(lo, hi, s.dot[k].p);
			const int B = 4, bw = W / B + 2, bh = H / B + 2; std::vector<int> block(bw * bh); for (int y = 0; y < bh; y++) for (int x = 0; x < bw; x++) block[y * bw + x] = nearest(c, s, x * B, y * B, 3);
			std::vector<float> see(bw * bh);
			for (const Lamp& l : lamps)
			{
				V q; for (int k = 0; k < 3; k++) q[k] = std::min(std::max(l.at[k], lo[k]), hi[k]); if (length(q - l.at) >= l.radius) continue;
				int g = 0; if (l.group >= 0) { for (int k = 0; k < A.groups; k++) if (A.group[k] == l.group) g = k + 1; } float share = l.group >= 0 && !g ? .6f : 1; bool any = false;
				for (int k = 0; k < bw * bh; k++) { see[k] = -1; if (block[k] < 0) continue; const Dot& d = s.dot[block[k]]; V to = l.at - d.p; if (length(to) > l.radius + 8) { see[k] = 0; continue; } see[k] = l.effect == 17 ? 1 : seen(tree, l, d.p, d.n, 16); any |= see[k] > 0; }
				if (!any) continue;
				for (int y = 0; y < H; y++) for (int x = 0; x < W; x++)
				{
					int k = y * W + x; if (!s.on[k]) continue; const Dot& d = s.dot[k]; float a = amount(l, d.p, d.n) + gloss(l, d.p, d.n, d.flat, d.smooth); if (a < .002f) continue;
					int X = x / B, Y = y / B; float u = (x - X * B) / (float)B, v = (y - Y * B) / (float)B, sum = 0, total = 0; for (int q : { 0, 1 }) for (int r : { 0, 1 }) { float e = see[(Y + q) * bw + X + r], m = (q ? v : 1 - v) * (r ? u : 1 - u) + 1e-4f; if (e >= 0) { sum += e * m; total += m; } }
					if (total > 0) lit[g][k] = lit[g][k] + l.colour * (a * share * sum / total);
				}
			}
		}
		for (int y = 0; y < H; y++) for (int x = 0; x < W; x++)
		{
			int k = y * W + x; if (!s.on[k]) continue; const Dot& d = s.dot[k]; mask[c.atlas][dotAt(x, y)] = 1;
			int X = x / Coarse, Y = y / Coarse; float u = (x - X * Coarse) / (float)Coarse, v = (y - Y * Coarse) / (float)Coarse, total = 0, open = 0; V sum; for (int q : { 0, 1 }) for (int r : { 0, 1 }) { int e = index[i][(Y + q) * s.cw + X + r]; float m = (q ? v : 1 - v) * (r ? u : 1 - u) + 1e-4f; if (e >= 0) { sum = sum + probes[e].around * m; open += probes[e].open * m; total += m; } }
			if (total > 0) { sum = sum * (1 / total); open /= total; } float groove = 1 / (1 + .9f * std::max(low[k] - h[k], 0.0f)); groove *= 1 + .12f * std::min(std::max(h[k] - low[k], 0.0f), 1.5f); float corner = .55f + .45f * clamp01(open * 1.25f);
			for (int g = 0; g <= A.groups; g++) { V o = c.unlit ? V{} : lit[g][k] * (corner * groove) + (g ? V{} : sum * (groove * groove) * (.4f + .6f * open) + V{ Dim, Dim, Dim }); o = o * Gain; if (!g && (c.unlit || d.glow > 0)) { float e = c.unlit ? .5f : .9f * d.glow; for (int q = 0; q < 3; q++) o[q] = std::max(o[q], e); } out[c.atlas][g][dotAt(x, y)] = o; }
		}
		s = {};
	});
	say("light");
	f = fopen(argv[3], "wb"); std::vector<std::vector<uint8_t>> bytes(atlases.size());
	each((int)atlases.size(), [&](int a)
	{
		const Atlas& A = atlases[a]; const int W = A.w, H = A.h; auto& m = mask[a];
		for (int round = 0; round < 3; round++) { auto old = m; for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if (!old[y * W + x]) { int n = 0; std::vector<V> sum(1 + A.groups); for (int q = -1; q <= 1; q++) for (int r = -1; r <= 1; r++) { int X = x + r, Y = y + q; if (X >= 0 && Y >= 0 && X < W && Y < H && old[Y * W + X]) { n++; for (int g = 0; g <= A.groups; g++) sum[g] = sum[g] + out[a][g][Y * W + X]; } } if (n) { m[y * W + x] = 1; for (int g = 0; g <= A.groups; g++) out[a][g][y * W + x] = sum[g] * (1.0f / n); } } }
		for (int k = 0; k < A.frames; k++) for (int q = 0; q < W * H; q++) { V v = out[a][0][q]; for (int g = 0; g < A.groups; g++) v = v + out[a][g + 1][q] * A.weight[k][g]; float top = std::max({ v.x, v.y, v.z }), s = top > .6f ? (.6f + .4f * (1 - std::exp(-(top - .6f) / .4f))) / top : 1; for (int e = 0; e < 3; e++) bytes[a].push_back((uint8_t)std::lround(clamp01(v[e] * s) * 255)); }
	});
	for (auto& b : bytes) fwrite(b.data(), 1, b.size(), f); fwrite(there.data(), sizeof(V), there.size(), f); fclose(f); say("written");
}
