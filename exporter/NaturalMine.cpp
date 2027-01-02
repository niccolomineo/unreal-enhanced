#include "NaturalCraft.h"

// The mine: rooms and posts of stone and rusty steel. Nothing is placed by hand: the polygons of the map tell where there is a post, a lamp, a crate, a wall,
// by their textures. Those are a kit that other levels are built with too.

namespace
{
	enum Kind { Rust, Crate, Lit, Brick, Floor, Door, Screen, Vent, Pipes, Other };
	struct Side // one surface of the map: a rectangle, most of the time
	{
		Kind What;
		int Surf;
		vec3 N, X, Y, At, Lo = vec3(1e30f), Hi = vec3(-1e30f); // Y upwards, on what is not level; At its middle, Lo and Hi all around it
		float W, H; // half its size along X and Y
		bool Whole;
		std::vector<std::vector<vec3>> Polygons;
		float Across(const vec3& way) const { return std::abs(dot(way, X)) > 0.7f ? 2.0f * W : 2.0f * H; }
	};
	struct Seam { vec3 A, B; const Side *One, *Two; vec3 In1, In2; bool Out; }; // where two of them meet, and which way each lies from there; Out: a corner that stands out

	bool Touch(const Side& a, const Side& b)
	{
		for (int k = 0; k < 3; k++)
			if (a.Lo[k] > b.Hi[k] + 0.7f || b.Lo[k] > a.Hi[k] + 0.7f) return false;
		return true;
	}
	void Join(const Side& a, const Side& b, std::vector<Seam>& seams)
	{
		const vec3 line = cross(a.N, b.N);
		if (length(line) < 0.25f || !Touch(a, b)) return;
		const vec3 way = Unit(line);
		struct Part { float From, To, Side; };
		vec3 zero;
		bool any = false;
		auto parts = [&](const Side& s, const Side& other)
		{
			std::vector<Part> list;
			const vec3 across = cross(s.N, way);
			for (const auto& polygon : s.Polygons)
				for (size_t i = 0; i < polygon.size(); i++)
				{
					const vec3 p = polygon[i], q = polygon[(i + 1) % polygon.size()];
					if (std::abs(dot(other.N, p - other.At)) > 0.6f || std::abs(dot(other.N, q - other.At)) > 0.6f) continue;
					if (!any) zero = p;
					any = true;
					vec3 middle(0.0f);
					for (const vec3& r : polygon) middle += r * (1.0f / polygon.size());
					const float f = dot(p - zero, way), t = dot(q - zero, way);
					list.push_back({ std::min(f, t), std::max(f, t), dot(middle - p, across) > 0.0f ? 1.0f : -1.0f });
				}
			return list;
		};
		const std::vector<Part> one = parts(a, b), two = parts(b, a);
		if (one.empty() || two.empty()) return;
		std::vector<float> stops;
		for (const auto* list : { &one, &two }) for (const Part& p : *list) { stops.push_back(p.From); stops.push_back(p.To); }
		std::sort(stops.begin(), stops.end());
		auto lies = [](const std::vector<Part>& list, float t) // on which side of it; 0 = on none, or on both
		{
			bool more = false, less = false;
			for (const Part& p : list) if (t > p.From && t < p.To) (p.Side > 0.0f ? more : less) = true;
			return more == less ? 0.0f : more ? 1.0f : -1.0f;
		};
		float from = 0.0f, to = 0.0f, l1 = 0.0f, l2 = 0.0f;
		auto close = [&]
		{
			if (l1 == 0.0f || to - from < 5.0f) return;
			const vec3 in1 = cross(a.N, way) * l1, in2 = cross(b.N, way) * l2;
			seams.push_back({ zero + way * from, zero + way * to, &a, &b, in1, in2, dot(in1, b.N) < 0.0f });
		};
		for (size_t i = 0; i + 1 < stops.size(); i++)
		{
			if (stops[i + 1] - stops[i] < 0.4f) continue;
			const float middle = (stops[i] + stops[i + 1]) * 0.5f, s1 = lies(one, middle), s2 = lies(two, middle), n1 = s1 * s2 == 0.0f ? 0.0f : s1, n2 = s1 * s2 == 0.0f ? 0.0f : s2;
			if (n1 != l1 || n2 != l2) { close(); l1 = n1; l2 = n2; from = stops[i]; }
			to = stops[i + 1];
		}
		close();
	}
}

void NaturalPlants::Works(const TerrainRefine& terrain, Ground& ground, std::vector<Seed>& seeds)
{
	const UModel* model = terrain.Model;
	std::map<int, Side> found;
	UTexture *rust = nullptr, *stones = nullptr, *wood = nullptr;
	for (const BspNode& node : model->Nodes)
	{
		if (node.NumVertices < 3) continue;
		const BspSurface& surface = model->Surfaces[node.Surf];
		if (!surface.Material || (surface.PolyFlags & PF_Invisible)) continue;
		std::string name = surface.Material->Name;
		std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) { return (char)std::tolower(c); });
		if (name == "rotwood2") wood = surface.Material;
		static const std::pair<const char*, Kind> kit[] = { { "rust2", Rust }, { "mmcrate", Crate }, { "mlight3", Lit }, { "mbrk", Brick }, { "mfloor", Floor }, { "mironfx", Floor }, { "floor4", Floor }, { "mdoor", Door }, { "mscreen1", Screen }, { "mvent1", Vent }, { "mpipes5", Pipes }, { "mcmetl", Other }, { "irnwall", Other }, { "ironwalx", Other }, { "ironbar", Other } };
		const auto part = std::find_if(std::begin(kit), std::end(kit), [&](const auto& k) { return name.compare(0, std::char_traits<char>::length(k.first), k.first) == 0; });
		if (part == std::end(kit)) continue;
		if (part->second == Rust) rust = surface.Material;
		if (name == "mbrkwl1a") stones = surface.Material;
		Side& side = found[node.Surf];
		side.What = part->second;
		side.Surf = node.Surf;
		side.N = Unit(model->Vectors[surface.vNormal]);
		std::vector<vec3> points;
		for (int i = 0; i < node.NumVertices; i++) points.push_back(model->Points[model->Vertices[node.VertPool + i]]);
		side.Polygons.push_back(std::move(points));
	}
	if (!rust || !stones || !wood) return;
	std::vector<const Side*> sides;
	for (auto& it : found)
	{
		Side& s = it.second;
		vec3 longest(0.0f);
		float area = 0.0f;
		for (const auto& polygon : s.Polygons)
			for (size_t i = 0; i < polygon.size(); i++)
			{
				const vec3 edge = polygon[(i + 1) % polygon.size()] - polygon[i];
				if (length(edge) > length(longest)) longest = edge;
				if (i + 2 < polygon.size()) area += 0.5f * length(cross(polygon[i + 1] - polygon[0], polygon[i + 2] - polygon[0]));
				for (int k = 0; k < 3; k++) { s.Lo[k] = std::min(s.Lo[k], polygon[i][k]); s.Hi[k] = std::max(s.Hi[k], polygon[i][k]); }
			}
		s.X = Unit(std::abs(s.N.z) > 0.99f ? longest : cross(Up, s.N));
		s.Y = cross(s.N, s.X);
		vec2 lo(1e30f), hi(-1e30f);
		for (const auto& polygon : s.Polygons)
			for (const vec3& p : polygon)
			{
				const vec2 q(dot(p, s.X), dot(p, s.Y));
				lo = vec2(std::min(lo.x, q.x), std::min(lo.y, q.y));
				hi = vec2(std::max(hi.x, q.x), std::max(hi.y, q.y));
			}
		s.W = (hi.x - lo.x) * 0.5f;
		s.H = (hi.y - lo.y) * 0.5f;
		s.At = s.X * (lo.x + s.W) + s.Y * (lo.y + s.H) + s.N * dot(s.N, s.Polygons[0][0]);
		s.Whole = area > 0.96f * 4.0f * s.W * s.H;
		sides.push_back(&s);
	}

	Site site = { seeds, 7741, rust };
	const vec3 steel(0.95f, 0.92f, 0.88f), worn(0.62f, 0.60f, 0.58f), rivet(0.10f, 0.075f, 0.058f), black(0.014f);
	const vec4 round(0.0f, 0.0f, 0.0f, -1.0f / 190.0f); // that rust around a pipe
	const float grain = 1.0f / 190.0f;
	auto open = [&](const vec3& p, const vec3& n) { return ground.Indoors(p + n * 12.0f - Up * 20.0f); };
	auto lit = [](Craft& c, const vec3& at, const vec3& x, const vec3& y, float w, float h, float bulge, const vec3& glow) // glass with light behind it
	{
		c.Metal = 2.0f;
		const vec3 n = cross(x, y);
		auto round = [](float s, float t) { return std::sqrt(std::max(std::sin(3.14159f * s) * std::sin(3.14159f * t), 0.0f)); };
		c.Fold(6, 6, [=](float s, float t) { return at + y * (h * (2.0f * s - 1.0f)) + x * (w * (2.0f * t - 1.0f)) + n * (-bulge * 0.5f + bulge * round(s, t)) * 1.0f; }, [&](float, float) { return c.Bare(1.0f); }, [=](float s, float t) { return glow * (0.42f + 0.58f * round(s, t)); });
		c.Metal = 0.4f;
	};
	auto glowAt = [&](const vec3& p) // what the lamp there gives out now
	{
		float near = 260.0f;
		vec3 color(0.0f);
		for (const auto& lamp : terrain.Lamps)
			if (lamp.Actor && length(lamp.Location - p) < near) { near = length(lamp.Location - p); color = lamp.Color; }
		const float most = std::max(color.x, std::max(color.y, color.z));
		return most > 0.01f ? mix(color * (1.0f / most), vec3(1.0f, 0.94f, 0.78f), 0.22f) * 2.0f : vec3(0.75f, 0.74f, 0.66f);
	};

	// ---- its lamp-posts. The map has a square post with a wedge on it; here stands a mast of angle irons instead, with a lamp on a bent pipe where the wedge had its light
	int posts = 0;
	for (const Side* lamp : sides)
	{
		if (lamp->What != Lit || !lamp->Whole || lamp->H < 50.0f || lamp->N.z > -0.5f || lamp->N.z < -0.95f) continue;
		const vec3 d = Unit(vec3(lamp->N.x, lamp->N.y, 0.0f)), s(-d.y, d.x, 0.0f), low = lamp->At - lamp->Y * lamp->H, n = lamp->N;
		std::vector<const Side*> own;
		float foot = low.z;
		for (const Side* side : sides)
		{
			if (side->What != Rust && side != lamp) continue;
			bool post = true, head = true;
			for (const auto& polygon : side->Polygons)
				for (const vec3& p : polygon)
				{
					const vec3 q = p - low;
					const float a = dot(q, d), b = std::abs(dot(q, s));
					post &= a > -33.0f && a < 1.0f && b < 17.0f && q.z < 1.0f && q.z > -700.0f;
					head &= a > -33.0f && a < 114.0f && b < 33.0f && q.z > -1.0f && q.z < 131.0f;
				}
			if (!post && !head) continue;
			own.push_back(side);
			if (post) foot = std::min(foot, side->Lo.z);
		}
		if (low.z - foot < 60.0f) continue; // it hangs on something
		posts++;
		for (const Side* side : own) Gone[side->Surf] = false;
		const vec3 middle = vec3(low.x, low.y, 0.0f) - d * 16.0f, base = middle + Up * foot, glow = glowAt(lamp->At);
		const float tall = low.z - foot;
		site.Make(base + Up * 6.0f, stones, Up, false, [=](Craft& c) // it stands in a block of concrete
		{
			c.Frame(base, d, s, 29.0f, 29.0f, 4.0f, { vec2(3.0f, -30.0f), vec2(2.0f, 7.0f), vec2(0.0f, 9.5f), vec2(-4.0f, 10.0f) }, vec3(0.9f), 1.0f / 90.0f, 2);
			c.Fold(1, 1, [=](float a, float b) { return base + Up * 10.0f + d * (25.0f * (2.0f * a - 1.0f)) + s * (25.0f * (2.0f * b - 1.0f)); }, [](float a, float b) { return vec2(a, b) * 0.5f; }, [](float, float) { return vec3(0.9f); }, 1);
		});
		const float up0 = 10.0f, up1 = tall + 14.0f, half0 = 14.5f, half1 = 10.0f;
		auto corner = [=](float h, float a, float b) { const float half = mix(half0, half1, (h - up0) / (up1 - up0)); return base + Up * h + d * (a * half) + s * (b * half); };
		site.Make(base + Up * (tall * 0.5f), rust, Up, false, [=](Craft& c)
		{
			c.Metal = 0.35f;
			for (float a : { -1.0f, 1.0f })
				for (float b : { -1.0f, 1.0f })
				{
					const vec3 u = d * a, v = s * b;
					c.Extrude(corner(up0, a, b), corner(up1, a, b), { { u * -7.0f, v }, { vec3(0.0f), v }, { vec3(0.0f), u }, { v * -7.0f, u }, { v * -7.0f - u * 1.3f, u * -1.0f }, { v * -1.3f - u * 1.3f, u * -1.0f }, { v * -1.3f - u * 1.3f, v * -1.0f }, { v * -1.3f - u * 7.0f, v * -1.0f } }, steel, grain, 0.25f);
					// its foot: a plate held by a bolt
					c.Bolt(base + Up * 12.0f + d * (a * 19.0f) + s * (b * 19.0f), Up, 2.6f, rivet);
				}
			c.Frame(base + Up * 10.0f, d, s, 22.5f, 22.5f, 1.0f, { vec2(0.0f, -1.0f), vec2(0.0f, 1.6f), vec2(-0.4f, 2.0f), vec2(-1.0f, 2.0f) }, worn, grain, 1);
			c.Fold(1, 1, [=](float a, float b) { return base + Up * 12.0f + d * (21.6f * (2.0f * a - 1.0f)) + s * (21.6f * (2.0f * b - 1.0f)); }, [](float a, float b) { return vec2(a, b) * 0.22f; }, [=](float, float) { return worn; }, 1);
			const int steps = std::max((int)((up1 - up0) / 25.0f), 2);
			for (int face = 0; face < 4; face++) // bars between them, to and fro
			{
				const vec3 out = face == 0 ? d : face == 1 ? s : face == 2 ? d * -1.0f : s * -1.0f;
				auto at = [&](int i, float side) { const float h = mix(up0 + 6.0f, up1 - 5.0f, (float)i / steps); const vec3 p = face % 2 ? corner(h, side, face == 1 ? 1.0f : -1.0f) - d * (side * 3.4f) : corner(h, face == 0 ? 1.0f : -1.0f, side) - s * (side * 3.4f); return p + out * 0.9f; };
				for (int i = 0; i <= steps; i++)
				{
					const float side = i % 2 ? 1.0f : -1.0f;
					if (i < steps) c.Beam(at(i, side), at(i + 1, -side), out, 3.6f, 1.1f, steel * 0.9f);
					c.Bolt(at(i, side) + out * 0.8f, out, 1.5f, rivet);
				}
				for (int i : { 0, steps }) c.Beam(at(i, -1.05f), at(i, 1.05f), out, 9.0f, 1.3f, worn);
			}
			// the box with its switch, and the pipe its wire goes up in
			const vec3 box = corner(std::min(tall * 0.42f, 96.0f), 0.0f, 1.0f) + s * 6.5f;
			c.Extrude(box - Up * 13.0f, box + Up * 13.0f, { { d * -9.0f - s * 6.0f, d * -1.0f }, { d * -9.0f + s * 4.0f, d * -1.0f }, { d * -8.0f + s * 5.0f, Unit(s - d) }, { d * -8.0f + s * 5.0f, s }, { d * 8.0f + s * 5.0f, s }, { d * 8.0f + s * 5.0f, Unit(s + d) }, { d * 9.0f + s * 4.0f, d }, { d * 9.0f - s * 6.0f, d } }, vec3(0.55f, 0.62f, 0.60f), grain);
			for (float e : { -1.0f, 1.0f }) c.Beam(box + Up * (e * 13.4f) - d * 9.6f, box + Up * (e * 13.4f) + d * 9.6f, Up, 12.0f, 1.2f, worn);
			c.Frame(box + s * 5.0f, d, Up, 6.4f, 10.4f, 1.0f, { vec2(0.5f, -0.5f), vec2(0.3f, 0.7f), vec2(-0.4f, 0.8f), vec2(-0.9f, 0.0f) }, worn, grain, 1);
			c.Turn({ vec4(box + s * 5.0f + d * 4.4f, 0.9f), vec4(box + s * 8.0f + d * 4.4f, 0.9f), vec4(box + s * 8.0f + d * 4.4f - Up * 5.0f, 0.7f) }, 6, round, worn);
			c.Turn({ vec4(box - Up * 13.0f, 1.8f), vec4(box - Up * 40.0f, 1.8f), vec4(base + Up * 14.0f + s * 13.0f, 1.8f) }, 8, round, worn);
			c.Turn({ vec4(box + Up * 13.0f, 1.8f), vec4(corner(up1 - 30.0f, 0.0f, 1.0f) + s * 3.5f, 1.8f), vec4(corner(up1 + 4.0f, 0.0f, 0.5f), 1.8f) }, 8, round, worn);
		});
		site.Make(lamp->At + Up * 20.0f, rust, Up, false, [=, at = lamp->At](Craft& c) // the pipe that carries the lamp, and the lamp
		{
			c.Metal = 0.45f;
			const vec3 head = base + Up * up1, back = at - n * 48.0f, hold = head + Up * 40.0f;
			c.Frame(head, d, s, half1 + 2.0f, half1 + 2.0f, 1.0f, { vec2(0.0f, -7.0f), vec2(0.0f, 1.0f), vec2(-0.6f, 1.6f), vec2(-1.0f, 1.6f) }, worn, grain, 1);
			c.Fold(1, 1, [=](float a, float b) { return head + Up * 1.6f + d * ((half1 + 1.4f) * (2.0f * a - 1.0f)) + s * ((half1 + 1.4f) * (2.0f * b - 1.0f)); }, [](float a, float b) { return vec2(a, b) * 0.12f; }, [=](float, float) { return worn; }, 1);
			const vec3 top = vec3(head.x, head.y, std::max(back.z + 34.0f, head.z + 55.0f));
			std::vector<vec4> neck = { vec4(head - Up * 2.0f, 8.5f), vec4(head + Up * 5.0f, 8.5f), vec4(head + Up * 6.0f, 5.4f), vec4(hold, 5.0f) };
			for (int i = 1; i <= 9; i++)
			{
				const float a = 3.14159f * i / 10.0f, far = length(vec3(back.x - head.x, back.y - head.y, 0.0f)) * 0.5f;
				neck.push_back(vec4(mix(vec3(top.x, top.y, mix(hold.z, top.z, 0.35f)), vec3(back.x, back.y, back.z + 12.0f), 0.5f - 0.5f * std::cos(a)) + Up * (std::sin(a) * std::max(far, 22.0f)), 4.6f));
			}
			neck.push_back(vec4(back - n * 5.0f, 4.6f));
			c.Turn(neck, 14, round, steel);
			for (size_t i : { (size_t)3, (size_t)8 }) c.Turn({ vec4(neck[i].xyz(), neck[i].w), vec4(neck[i].xyz(), neck[i].w + 1.8f), vec4(neck[i].xyz() + Unit(neck[i + 1].xyz() - neck[i].xyz()) * 5.0f, neck[i].w + 1.8f), vec4(neck[i].xyz() + Unit(neck[i + 1].xyz() - neck[i].xyz()) * 5.0f, neck[i].w) }, 14, round, worn);
			c.Turn({ vec4(corner(up1 - 34.0f, 1.0f, 0.0f), 2.0f), vec4(neck[9].xyz(), 1.7f) }, 8, round, worn); // a stay
			c.Cable(corner(up1 - 6.0f, 0.0f, 1.0f), back - n * 2.0f + s * 9.0f, 16.0f, 1.1f, black);
			// the shade: enamelled outside, white within
			auto ring = [&](float l, float r) { return vec4(back + n * l, r); };
			c.Turn({ ring(-7.0f, 5.0f), ring(-5.0f, 9.0f), ring(-1.0f, 13.0f), ring(4.0f, 14.0f), ring(14.0f, 14.0f), ring(15.0f, 12.5f), ring(18.0f, 15.0f), ring(23.0f, 25.0f), ring(30.0f, 34.0f), ring(39.0f, 40.5f), ring(47.0f, 43.5f), ring(48.5f, 45.3f), ring(50.5f, 45.3f), ring(51.0f, 43.8f) }, 36, round, vec3(0.42f, 0.60f, 0.50f));
			for (int k = 0; k < 12; k++) // ribs that cool it
			{
				const vec3 x = Unit(cross(n, s)), o = x * std::cos(k * 0.5236f) + s * std::sin(k * 0.5236f);
				c.Beam(back + o * 15.0f + n * 1.0f, back + o * 15.0f + n * 14.0f, cross(o, n), 5.0f, 0.9f, worn);
			}
			c.Metal = 2.0f;
			const vec3 x0 = Unit(cross(n, s));
			auto bowl = [&](const std::vector<vec3>& steps, int sides) // along it, radius, how bright
			{
				const int last = (int)steps.size() - 1;
				auto step = [=](float q) { const int i = std::min((int)(q * last), last - 1); return mix(steps[i], steps[i + 1], q * last - i); };
				c.Fold(last * 2, sides, [=](float q, float t) { const vec3 p = step(q); const float a = 6.2831853f * t; return back + n * p.x + (x0 * std::cos(a) + s * std::sin(a)) * p.y; }, [&](float, float) { return c.Bare(1.0f); }, [=](float q, float) { return glow * step(q).z; }, 1);
			};
			bowl({ vec3(50.5f, 43.4f, 0.05f), vec3(46.0f, 41.5f, 0.10f), vec3(38.0f, 38.0f, 0.17f), vec3(29.0f, 31.0f, 0.30f), vec3(23.0f, 22.0f, 0.48f), vec3(21.0f, 1.0f, 0.6f) }, 30); // the light falls off towards its rim
			bowl({ vec3(22.0f, 7.0f, 0.30f), vec3(28.0f, 7.6f, 0.38f), vec3(34.0f, 13.0f, 0.62f), vec3(42.0f, 15.5f, 0.9f), vec3(49.0f, 12.5f, 1.0f), vec3(53.0f, 6.0f, 1.0f), vec3(54.0f, 0.1f, 1.0f) }, 18);
			c.Metal = 0.4f;
			for (float r : { 14.0f, 28.0f }) // a cage before the glass
			{
				std::vector<vec4> hoop;
				const vec3 x = Unit(cross(n, s));
				for (int k = 0; k <= 24; k++) hoop.push_back(vec4(back + n * (62.0f - r * r * 0.0062f) + (x * std::cos(k * 0.2617994f) + s * std::sin(k * 0.2617994f)) * r, 0.75f));
				c.Turn(hoop, 5, Plain, rivet);
			}
			for (int k = 0; k < 8; k++)
			{
				const vec3 x = Unit(cross(n, s)), o = x * std::cos(k * 0.7854f) + s * std::sin(k * 0.7854f);
				c.Turn({ ring(49.5f, 0.0f) + vec4(o * 44.0f, 0.8f), ring(57.2f, 0.0f) + vec4(o * 28.0f, 0.8f), ring(60.8f, 0.0f) + vec4(o * 14.0f, 0.8f), ring(62.0f, 0.8f) }, 5, Plain, rivet);
			}
		});
	}
	sides.erase(std::remove_if(sides.begin(), sides.end(), [&](const Side* s) { return Gone.count(s->Surf) > 0; }), sides.end());

	// ---- where they meet
	std::vector<std::vector<Seam>> each(sides.size());
	ParallelFor((int)sides.size(), [&](int i) { for (size_t k = i + 1; k < sides.size(); k++) Join(*sides[i], *sides[k], each[i]); });
	std::vector<Seam> seams;
	for (const auto& list : each) seams.insert(seams.end(), list.begin(), list.end());

	// An angle iron over every edge of steel, riveted down on both sides
	auto metal = [](const Side* s) { return s->What == Rust || s->What == Crate || s->What == Door; };
	int irons = 0;
	for (const Seam& seam : seams)
	{
		const bool arch = seam.One->What == Door || seam.Two->What == Door;
		if (!seam.Out || !(metal(seam.One) || (arch && seam.One->What == Other)) || !(metal(seam.Two) || (arch && seam.Two->What == Other))) continue;
		const bool crate = seam.One->What == Crate || seam.Two->What == Crate;
		const float w1 = crate ? 8.5f : clamp(seam.One->Across(seam.In1) * 0.21f, 3.0f, 11.0f), w2 = crate ? 8.5f : clamp(seam.Two->Across(seam.In2) * 0.21f, 3.0f, 11.0f), whole = length(seam.B - seam.A);
		if (std::min(seam.One->Across(seam.In1), seam.Two->Across(seam.In2)) < 7.0f) continue;
		irons++;
		const int parts = std::max((int)std::ceil(whole / 300.0f), 1);
		for (int part = 0; part < parts; part++)
		{
			const vec3 a = mix(seam.A, seam.B, (float)part / parts), b = mix(seam.A, seam.B, (part + 1.0f) / parts), n1 = seam.One->N, n2 = seam.Two->N, i1 = seam.In1, i2 = seam.In2, way = Unit(b - a);
			site.Make(mix(a, b, 0.5f) + (n1 + n2) * 3.0f, rust, Unit(n1 + n2), open(mix(a, b, 0.5f), n1 + n2), [=](Craft& c)
			{
				const float t = crate ? 1.3f : 1.7f, l = length(b - a);
				c.Metal = crate ? 0.3f : 0.4f;
				c.Extrude(a, b, { { i1 * w1, i1 }, { i1 * w1 + n1 * t, i1 }, { i1 * w1 + n1 * t, n1 }, { i1 * 0.9f + n1 * t, n1 }, { i2 * 0.9f + n2 * t, n2 }, { i2 * w2 + n2 * t, n2 }, { i2 * w2 + n2 * t, i2 }, { i2 * w2, i2 } }, (crate ? vec3(0.62f, 0.56f, 0.46f) : steel) * c.R(0.85f, 1.1f), grain, 0.3f);
				const int count = std::max((int)(l / (crate ? 58.0f : 27.0f)), 1);
				for (int i = 0; i <= count; i++)
				{
					const vec3 p = mix(a + way * std::min(6.0f, l * 0.3f), b - way * std::min(6.0f, l * 0.3f), (float)i / count);
					if (w1 > 4.5f) c.Bolt(p + i1 * (w1 * 0.6f) + n1 * t, n1, crate ? 1.7f : 1.9f, rivet);
					if (w2 > 4.5f) c.Bolt(p + i2 * (w2 * 0.6f) + n2 * t, n2, crate ? 1.7f : 1.9f, rivet);
				}
			});
		}
	}
	for (const Side* side : sides)
	{
		const Side& s = *side;
		if (s.What == Rust && s.Whole && std::abs(s.N.z) < 0.1f && s.W > 11.0f && s.W < 40.0f && s.H > 45.0f) // a post: bars to and fro between its irons
		{
			const float edge = s.W - 0.6f * clamp(s.W * 0.42f, 3.0f, 11.0f);
			const int steps = std::max((int)((2.0f * s.H - 34.0f) / (2.1f * s.W)), 1);
			for (int from = 0; from < steps; from += 6)
			{
				const int to = std::min(from + 6, steps);
				auto at = [=](int i) { return s.At + s.Y * mix(-s.H + 18.0f, s.H - 16.0f, (float)i / steps) + s.X * (i % 2 ? edge : -edge) + s.N * 2.2f; };
				site.Make(mix(at(from), at(to), 0.5f) + s.N * 4.0f, rust, s.N, open(at(from), s.N), [=](Craft& c)
				{
					c.Metal = 0.35f;
					for (int i = from; i < to; i++)
					{
						c.Beam(at(i), at(i + 1), s.N, clamp(s.W * 0.22f, 3.6f, 6.5f), 1.0f, steel * 0.85f);
						c.Bolt(at(i) + s.N * 0.7f, s.N, 1.9f, rivet);
					}
				});
			}
		}
		else if (s.What == Lit && s.Whole && s.W > 7.0f && s.H > 7.0f) // a lamp: a housing with a cage before its glass
		{
			const bool lying = s.W > s.H;
			const vec3 x = lying ? s.X : s.Y, y = lying ? s.Y : s.X * -1.0f, at = s.At, n = s.N, glow = glowAt(at);
			const float w = std::max(s.W, s.H), h = std::min(s.W, s.H);
			site.Make(at + n * 6.0f, rust, n, open(at, n), [=](Craft& c)
			{
				c.Metal = 0.5f;
				c.Frame(at, x, y, w, h, 3.0f, { vec2(1.6f, -5.0f), vec2(1.6f, 4.0f), vec2(0.4f, 5.4f), vec2(-3.6f, 5.4f), vec2(-4.6f, 4.4f), vec2(-5.0f, 0.4f) }, steel, grain, 3);
				const int panes = w > 1.4f * h ? 2 : 1;
				const float half = (w - 5.0f) / panes - (panes > 1 ? 1.2f : 0.0f);
				for (int i = 0; i < panes; i++) 
				{
					const vec3 o = at + n * 1.0f + x * (panes > 1 ? (2.0f * i - 1.0f) * (w - 5.0f) * 0.5f : 0.0f);
					lit(c, o, x, y, half, h - 5.0f, 1.2f, glow * 0.42f);
					c.Metal = 2.0f;
					for (int k = 0; k < (h > 24.0f ? 3 : 2); k++) // tubes
					{
						const vec3 p = o + n * 2.6f + y * ((h - 5.0f) * (2.0f * (k + 0.5f) / (h > 24.0f ? 3 : 2) - 1.0f));
						c.Turn({ vec4(p - x * (half - 3.0f), 0.1f), vec4(p - x * (half - 3.0f), 1.9f), vec4(p + x * (half - 3.0f), 1.9f), vec4(p + x * (half - 3.0f), 0.1f) }, 8, Plain, glow * 1.1f);
					}
					c.Metal = 0.5f;
				}
				if (panes > 1) c.Beam(at + n * 2.4f - y * (h - 4.0f), at + n * 2.4f + y * (h - 4.0f), n, 3.4f, 4.4f, worn);
				const int bars = h > 24.0f ? 3 : 2, across = std::max((int)(w / 9.0f), 2);
				for (int i = 0; i < bars; i++)
				{
					const vec3 o = at + y * ((h - 5.0f) * (2.0f * (i + 0.5f) / bars - 1.0f));
					c.Turn({ vec4(o - x * (w - 2.0f) + n * 4.6f, 0.9f), vec4(o - x * (w - 5.0f) + n * 9.0f, 0.9f), vec4(o + x * (w - 5.0f) + n * 9.0f, 0.9f), vec4(o + x * (w - 2.0f) + n * 4.6f, 0.9f) }, 6, Plain, rivet);
				}
				for (int i = 0; i < across; i++)
				{
					const vec3 o = at + x * ((w - 5.0f) * (2.0f * (i + 0.5f) / across - 1.0f));
					c.Turn({ vec4(o - y * (h - 2.0f) + n * 4.6f, 0.7f), vec4(o - y * (h - 4.5f) + n * 8.0f, 0.7f), vec4(o + y * (h - 4.5f) + n * 8.0f, 0.7f), vec4(o + y * (h - 2.0f) + n * 4.6f, 0.7f) }, 5, Plain, rivet);
				}
				for (float a : { -1.0f, 1.0f }) for (float b : { -1.0f, 1.0f }) c.Bolt(at + x * (a * (w - 1.8f)) + y * (b * (h - 1.8f)) + n * 5.4f, n, 1.5f, rivet);
				if (n.z > -0.95f) // a sheet over it keeps the rain and the dust off
				{
					const vec3 o = at + s.Y * (s.H + 1.0f), out = Unit(n + s.Y * 0.35f), side = s.X;
					const float half = s.W + 2.0f, reach = 15.0f;
					c.Fold(3, 6, [=](float a, float b) { return o + side * (half * (2.0f * b - 1.0f)) + out * (reach * a) + s.Y * (1.5f * a * a - 3.0f * a * std::pow(std::abs(2.0f * b - 1.0f), 6.0f)); }, [=](float a, float b) { return vec2(b * 0.3f, a * 0.1f); }, [=](float, float) { return worn; });
				}
			});
		}
		else if (s.What == Screen && s.Whole) // a control panel
		{
			const vec3 at = s.At, n = s.N, x = s.X, y = s.Y;
			const float w = s.W, h = s.H;
			TerrainRefine::Hit down;
			const float drop = terrain.Trace(at - n * 24.0f - y * (h + 4.0f), Up * -1.0f, 300.0f, down) ? down.Distance : 0.0f;
			site.Make(at + n * 6.0f, rust, n, true, [=](Craft& c)
			{
				c.Metal = 0.5f;
				c.Frame(at, x, y, w, h, 2.0f, { vec2(1.5f, -8.0f), vec2(1.5f, 2.6f), vec2(0.5f, 3.6f), vec2(-1.6f, 3.6f), vec2(-2.4f, 1.0f) }, vec3(0.6f, 0.66f, 0.7f), grain, 2);
				c.Fold(1, 1, [=](float a, float b) { return at + n * 1.0f + y * ((h - 2.0f) * (2.0f * a - 1.0f)) + x * ((w - 2.0f) * (2.0f * b - 1.0f)); }, [](float a, float b) { return vec2(b * 0.5f, a * 0.17f); }, [](float, float) { return vec3(0.30f, 0.34f, 0.38f); }, 1);
				for (float a : { -1.0f, 1.0f }) for (float b : { -1.0f, 1.0f }) c.Bolt(at + x * (a * (w - 4.5f)) + y * (b * (h - 4.5f)) + n * 1.0f, n, 1.1f, rivet);
				auto spot = [&](float u, float v) { return at - x * u + y * v + n * 1.0f; }; // from the left of who looks at it; what is pressed there is a thing of its own
				for (float v : { -6.0f, 6.0f }) // two that warn
				{
					const vec3 p = spot(-36.0f, v);
					c.Metal = 0.6f;
					c.Turn({ vec4(p, 5.4f), vec4(p + n * 1.8f, 5.4f), vec4(p + n * 2.2f, 4.4f) }, 14, round, worn);
					c.Metal = 2.0f;
					c.Turn({ vec4(p + n * 1.8f, 4.3f), vec4(p + n * 3.6f, 3.9f), vec4(p + n * 5.0f, 2.4f), vec4(p + n * 5.5f, 0.1f) }, 14, Plain, v > 0.0f ? vec3(1.9f, 0.34f, 0.08f) : vec3(0.42f, 0.05f, 0.04f), 0.0f, 1.0f);
				}
				c.Metal = 0.5f;
				c.Frame(spot(-15.0f, 0.0f), x, y, 11.5f, 10.5f, 2.0f, { vec2(1.4f, -0.5f), vec2(1.0f, 2.2f), vec2(-0.4f, 2.4f), vec2(-1.2f, 0.4f) }, worn, grain, 3);
				for (int i = 0; i < 4; i++)
					for (int k = 0; k < 3; k++)
					{
						const vec3 p = spot(2.0f + 5.4f * i, -6.0f + 5.6f * k);
						const float chance = c.R();
						c.Metal = chance < 0.25f ? 2.0f : 0.3f;
						c.Turn({ vec4(p, 1.8f), vec4(p + n * 1.7f, 1.7f), vec4(p + n * 2.1f, 1.2f), vec4(p + n * 2.2f, 0.1f) }, 9, Plain, chance < 0.1f ? vec3(0.2f, 1.3f, 0.35f) : chance < 0.25f ? vec3(1.6f, 0.7f, 0.1f) : k == 0 ? vec3(0.28f, 0.05f, 0.04f) : vec3(0.20f, 0.20f, 0.18f));
					}
				for (int i = 0; i < 3; i++)
				{
					const vec3 p = spot(26.0f + 6.0f * i, 0.0f);
					const float at1 = c.R(-6.0f, 6.0f);
					c.Metal = 0.0f;
					c.Beam(p - y * 9.0f + n * 0.3f, p + y * 9.0f + n * 0.3f, n, 1.6f, 0.4f, black);
					c.Metal = 0.7f;
					c.Turn({ vec4(p + y * at1, 0.8f), vec4(p + y * (at1 + 1.2f) + n * 5.0f, 0.7f) }, 7, round, steel);
					c.Metal = 0.2f;
					c.Turn({ vec4(p + y * (at1 + 1.1f) + n * 4.6f, 0.6f), vec4(p + y * (at1 + 1.2f) + n * 5.4f, 1.7f), vec4(p + y * (at1 + 1.4f) + n * 7.0f, 1.8f), vec4(p + y * (at1 + 1.5f) + n * 8.0f, 0.2f) }, 9, Plain, i == 1 ? vec3(0.42f, 0.05f, 0.03f) : vec3(0.05f));
				}
				c.Metal = 0.4f;
				c.Beam(at + y * (h + 2.0f) - x * (w + 3.0f) + n * 1.0f, at + y * (h + 2.0f) + x * (w + 3.0f) + n * 1.0f, Unit(y + n * 0.25f), 17.0f, 1.2f, worn); // a roof of its own
				if (drop > 10.0f)
					for (float u : { -0.45f, -0.3f, 0.5f })
					{
						const vec3 p = at - n * 26.0f + x * (w * u) - y * (h - 1.0f);
						c.Turn({ vec4(p, 3.4f), vec4(p - Up * 3.0f, 3.4f), vec4(p - Up * 3.2f, 2.2f), vec4(p - Up * (drop + 7.0f), 2.2f) }, 9, round, worn);
					}
			});
		}
		else if (s.What == Vent && s.Whole) // slats, and the dark behind them
		{
			site.Make(s.At + s.N * 6.0f, rust, s.N, true, [=](Craft& c)
			{
				c.Metal = 0.0f;
				c.Fold(1, 1, [=](float a, float b) { return s.At + s.N * 0.5f + s.Y * (s.H * (2.0f * a - 1.0f)) + s.X * (s.W * (2.0f * b - 1.0f)); }, [&](float, float) { return c.Bare(0.1f); }, [](float, float) { return vec3(0.004f); }, 1);
				c.Metal = 0.4f;
				c.Frame(s.At, s.X, s.Y, s.W, s.H, 1.0f, { vec2(1.5f, -8.0f), vec2(1.5f, 7.0f), vec2(0.5f, 8.0f), vec2(-4.0f, 8.0f), vec2(-5.0f, 7.0f), vec2(-5.0f, 0.0f) }, steel, grain, 1);
				const int count = (int)(2.0f * (s.H - 5.0f) / 7.4f);
				for (int i = 0; i < count; i++)
				{
					const vec3 p = s.At + s.Y * (-s.H + 9.0f + 7.4f * i) + s.N * 3.6f;
					const float hang = c.R() < 0.12f ? 4.0f : 0.0f;
					c.Beam(p - s.X * (s.W - 4.0f), p + s.X * (s.W - 4.0f) - s.Y * hang, Unit(s.N + s.Y * 0.9f), 8.6f, 0.9f, steel * c.R(0.7f, 1.0f));
				}
				for (float a : { -1.0f, 0.0f, 1.0f }) for (float b : { -1.0f, 1.0f }) c.Bolt(s.At + s.X * (a * (s.W - 2.0f)) + s.Y * (b * (s.H - 2.0f)) + s.N * 8.0f, s.N, 1.6f, rivet);
			});
		}
		else if (s.What == Pipes) // the pipes that were painted under the ceiling
		{
			for (const auto& polygon : s.Polygons)
			{
				vec3 lo(1e30f), hi(-1e30f);
				for (const vec3& p : polygon) for (int k = 0; k < 3; k++) { lo[k] = std::min(lo[k], p[k]); hi[k] = std::max(hi[k], p[k]); }
				if (hi.z - lo.z > 1.0f || std::min(hi.x - lo.x, hi.y - lo.y) > 70.0f || std::min(hi.x - lo.x, hi.y - lo.y) < 40.0f) continue;
				const bool east = hi.x - lo.x > hi.y - lo.y;
				const vec3 way = east ? vec3(1.0f, 0.0f, 0.0f) : vec3(0.0f, 1.0f, 0.0f), side = cross(Up, way), middle = (lo + hi) * 0.5f;
				const float reach = (east ? hi.x - lo.x : hi.y - lo.y) * 0.5f;
				std::vector<vec2> free = { vec2(-reach, reach) }; // between the lamps that hang there
				for (const Side* lamp : sides)
				{
					if (lamp->What != Lit || lamp->Lo.x > hi.x || lamp->Hi.x < lo.x || lamp->Lo.y > hi.y || lamp->Hi.y < lo.y || lamp->Hi.z < lo.z - 40.0f || lamp->Lo.z > hi.z) continue;
					const float from = dot(lamp->Lo - middle, way) - 1.0f, to = dot(lamp->Hi - middle, way) + 1.0f;
					std::vector<vec2> rest;
					for (const vec2& f : free)
					{
						if (from > f.x) rest.push_back(vec2(f.x, std::min(f.y, from)));
						if (to < f.y) rest.push_back(vec2(std::max(f.x, to), f.y));
					}
					free = rest;
				}
				std::vector<vec2> cuts;
				for (const vec2& f : free)
				{
					const int parts = std::max((int)std::ceil((f.y - f.x) / 260.0f), 1);
					if (f.y - f.x > 14.0f) for (int part = 0; part < parts; part++) cuts.push_back(vec2(mix(f.x, f.y, (float)part / parts), mix(f.x, f.y, (part + 1.0f) / parts)));
				}
				for (const vec2& cut : cuts)
				{
					const vec3 a = middle + way * cut.x, b = middle + way * cut.y;
					site.Make(mix(a, b, 0.5f) - Up * 10.0f, rust, Up * -1.0f, true, [=](Craft& c)
					{
						static const float pipes[6][3] = { { -26.0f, 4.0f, 1.0f }, { -16.0f, 5.2f, 0.62f }, { -3.5f, 6.4f, 0.95f }, { 8.0f, 3.6f, 0.5f }, { 16.5f, 4.4f, 0.8f }, { 26.0f, 3.4f, 1.1f } };
						c.Metal = 0.55f;
						for (const auto& p : pipes)
						{
							const vec3 o = side * p[0] - Up * (p[1] + 1.5f);
							c.Turn({ vec4(a + o, p[1]), vec4(mix(a, b, 0.5f) + o - Up * c.R(0.0f, 1.2f), p[1]), vec4(b + o, p[1]) }, 14, round, steel * p[2]);
							const vec3 f = mix(a, b, c.R(0.2f, 0.8f)) + o;
							c.Turn({ vec4(f - way * 3.0f, p[1]), vec4(f - way * 3.0f, p[1] + 1.9f), vec4(f + way * 3.0f, p[1] + 1.9f), vec4(f + way * 3.0f, p[1]) }, 14, round, worn);
						}
						for (float t : { 0.25f, 0.75f })
						{
							if (cut.y - cut.x < 60.0f) continue;
							const vec3 p = mix(a, b, t) - Up * 14.6f;
							c.Beam(p - side * 31.0f, p + side * 31.0f, Up, 6.0f, 1.2f, worn);
							for (float e : { -1.0f, 1.0f }) { c.Beam(p + side * (e * 31.0f) - Up * 0.4f, p + side * (e * 31.0f) + Up * 16.0f, side, 6.0f, 1.2f, worn); c.Bolt(p + side * (e * 27.0f) - Up * 0.6f, Up * -1.0f, 1.6f, rivet); }
						}
					});
				}
			}
		}
	}

	// ---- along the foot and the top of what stands on a floor
	const vec3 earth(0.75f, 0.72f, 0.66f);
	struct Foot { vec3 A, B, Out; };
	std::vector<Foot> walls;
	for (const Seam& seam : seams)
	{
		if (seam.Out) continue;
		for (bool turned : { false, true })
		{
			const Side *up = turned ? seam.Two : seam.One, *level = turned ? seam.One : seam.Two;
			if (std::abs(up->N.z) > 0.1f || std::abs(level->N.z) < 0.9f) continue;
			const vec3 a = seam.A, b = seam.B, way = Unit(b - a), n = up->N, z = level->N, m = mix(a, b, 0.5f);
			const float l = length(b - a);
			if (up->What == Rust && up->W > 11.0f && up->W < 40.0f && up->H > 45.0f && l > 14.0f) // a shoe around a post, bolted to the floor or the ceiling
				site.Make(m + n * 5.0f + z * 5.0f, rust, Unit(n + z), open(m, n + z), [=](Craft& c)
				{
					c.Metal = 0.4f;
					const vec3 from = a - way * (l > 2.0f * up->W - 2.0f ? 11.0f : 0.0f), to = b + way * (l > 2.0f * up->W - 2.0f ? 11.0f : 0.0f);
					c.Extrude(from, to, { { n * 13.0f, n }, { n * 13.0f + z * 1.8f, n }, { n * 13.0f + z * 1.8f, z }, { n * 3.6f + z * 1.8f, z }, { n * 3.6f + z * 14.0f, n }, { n * 2.6f + z * 15.0f, z }, { z * 15.0f, z } }, worn, grain, 0.2f);
					for (float t : { 0.18f, 0.82f })
					{
						const vec3 p = mix(a, b, t);
						c.Bolt(p + n * 9.0f + z * 1.8f, z, 2.3f, rivet);
						c.Bolt(p + n * 3.6f + z * 9.5f, n, 1.9f, rivet);
					}
					const vec3 g = m + n * 3.6f + z * 1.8f; // a gusset
					const vec4 tint(worn, -c.Metal);
					for (float e : { -1.0f, 1.0f })
					{
						const uint32_t f = c.To.Add(g + way * (e * 0.8f), way * e, tint, vec2(0.1f, 0.1f));
						c.To.Add(g + way * (e * 0.8f) + n * 8.0f, way * e, tint, vec2(0.15f, 0.1f));
						c.To.Add(g + way * (e * 0.8f) + z * 11.0f, way * e, tint, vec2(0.1f, 0.16f));
						c.Both({ f, f + 1, f + 2 });
					}
				});
			if (up->What != Brick || l < 30.0f) continue;
			if (z.z < 0.0f) continue;
			walls.push_back({ a, b, n });
			const int parts = std::max((int)std::ceil(l / 260.0f), 1);
			for (int part = 0; part < parts; part++) // what came out of the wall
			{
				const vec3 p0 = mix(a, b, (float)part / parts), p1 = mix(a, b, (part + 1.0f) / parts);
				site.Make(mix(p0, p1, 0.5f) + n * 8.0f + Up * 8.0f, stones, Up, true, [=](Craft& c)
				{
					const float reach = length(p1 - p0);
					for (float d = c.R(0.0f, 20.0f); d < reach; d += c.R(5.0f, 34.0f))
					{
						const float size = 1.4f + 8.0f * std::pow(c.R(), 3.0f);
						c.To.Look = c.Bare(0.8f);
						c.To.Stone(p0 + way * d + n * (size * 0.5f + c.R(0.0f, 1.0f) * c.R(0.0f, 26.0f)) + Up * (size * 0.22f), vec3(size, size * 0.8f, size * 0.62f), c.Chance);
					}
				});
			}
		}
	}

	// ---- girders under the ceilings
	int girders = 0;
	std::vector<vec3> hang; // where something lives up there
	for (const auto& actor : Map.Actors) if (actor && actor->IsA("Tentacle")) hang.push_back(actor->Location);
	for (const Side* side : sides)
	{
		const Side& s = *side;
		if (s.N.z > -0.9f || s.What == Rust || s.What == Lit || s.What == Pipes || std::min(s.W, s.H) < 90.0f) continue;
		auto span = [&](const vec3& way) { TerrainRefine::Hit a, b; const vec3 p = s.At - Up * 40.0f; return (terrain.Trace(p, way, 2000.0f, a) ? a.Distance : 2000.0f) + (terrain.Trace(p, way * -1.0f, 2000.0f, b) ? b.Distance : 2000.0f); };
		const float sx = span(s.X), sy = span(s.Y); // they lie the short way, whatever the piece of ceiling
		const bool wide = std::abs(sx - sy) < 60.0f ? s.W > s.H : sx > sy;
		const vec3 along = wide ? s.X : s.Y, across = wide ? s.Y : s.X;
		const float reach = wide ? s.W : s.H, step = std::min(sx, sy) > 700.0f ? 256.0f : 192.0f;
		const int count = std::max((int)(2.0f * reach / step), 1);
		for (int i = 0; i < count; i++)
		{
			const vec3 p = s.At + along * (reach * (2.0f * (i + 0.5f) / count - 1.0f)) - Up * 8.0f;
			if (!std::any_of(s.Polygons.begin(), s.Polygons.end(), [&](const auto& polygon) { return Craft::Inside(polygon, s.N, p); })) continue;
			TerrainRefine::Hit h0, h1;
			if (!terrain.Trace(p, across * -1.0f, 1800.0f, h0) || !terrain.Trace(p, across, 1800.0f, h1)) continue;
			const vec3 a = p + Up * 8.0f - across * h0.Distance, b = p + Up * 8.0f + across * h1.Distance;
			const float l = length(b - a), deep = clamp(l * 0.042f, 11.0f, 28.0f), half = deep * 0.42f;
			if (l < 120.0f || l > 1900.0f) continue;
			bool clear = true;
			for (float u : { -half - 8.0f, 0.0f, half + 8.0f }) { const float in = 14.0f + 1.3f * std::abs(u); clear &= terrain.Sees(a + across * in + along * u - Up * (deep + 4.0f), b - across * in + along * u - Up * (deep + 4.0f)); }
			if (!clear) continue;
			if (std::any_of(hang.begin(), hang.end(), [&](const vec3& q) { const float u = clamp(dot(q - a, across), 0.0f, l); return length(q - a - across * u) < 85.0f; })) continue;
			girders++;
			const int parts = std::max((int)std::ceil(l / 500.0f), 1);
			for (int part = 0; part < parts; part++)
				site.Make(mix(a, b, (part + 0.5f) / parts) - Up * (deep + 4.0f), rust, Up * -1.0f, true, [=](Craft& c)
				{
					c.Metal = 0.35f;
					const vec3 q0 = mix(a, b, (float)part / parts) - across * (part ? 0.0f : half), q1 = mix(a, b, (part + 1.0f) / parts) + across * (part + 1 < parts ? 0.0f : half), x = along, down = Up * -1.0f;
					const float web = half * 0.13f, flange = deep * 0.11f;
					for (float e : { -1.0f, 1.0f })
						c.Extrude(q0, q1, { { x * (e * half), x * e }, { x * (e * half) + down * flange, x * e }, { x * (e * half) + down * flange, down }, { x * (e * web) + down * (flange * 1.4f), down }, { x * (e * web) + down * (flange * 1.4f), x * e }, { x * (e * web) + down * (deep - flange * 1.4f), x * e }, { x * (e * web) + down * (deep - flange * 1.4f), Up }, { x * (e * half) + down * (deep - flange), Up }, { x * (e * half) + down * (deep - flange), x * e }, { x * (e * half) + down * deep, x * e } }, steel * 0.9f, grain, 0.25f);
					c.Extrude(q0, q1, { { x * -half + down * deep, down }, { x * half + down * deep, down } }, steel * 0.9f, grain);
					for (float t = 26.0f; t < length(q1 - q0); t += 58.0f)
						for (float e : { -1.0f, 1.0f }) c.Bolt(q0 + Unit(q1 - q0) * t + x * (e * half * 0.62f) + down * deep, down, 2.0f, rivet);
				});
			for (float e : { 0.0f, 1.0f }) // the plates it rests on
			{
				if (dot(vec3((e > 0.0f ? h1 : h0).Node->PlaneX, (e > 0.0f ? h1 : h0).Node->PlaneY, 0.0f), across * (1.0f - 2.0f * e)) < 0.95f) continue;
				const vec3 q = mix(a, b, e), in = across * (1.0f - 2.0f * e);
				site.Make(q + in * 6.0f - Up * deep, rust, in, true, [=](Craft& c)
				{
					c.Metal = 0.4f;
					c.Beam(q + in * 1.0f - along * (half * 2.0f) - Up * (deep * 0.5f + 2.0f), q + in * 1.0f + along * (half * 2.0f) - Up * (deep * 0.5f + 2.0f), in, deep + 12.0f, 2.4f, worn);
					for (float u : { -1.0f, 1.0f }) for (float v : { 0.1f, 0.9f }) c.Bolt(q + in * 2.2f + along * (u * half * 1.6f) - Up * (mix(-1.0f, deep + 5.0f, v)), in, 2.0f, rivet);
				});
			}
		}
	}

	// ---- pipes and wires along the walls
	int runs = 0;
	for (const Side* side : sides)
	{
		const Side& s = *side;
		if (s.What != Brick || std::abs(s.N.z) > 0.1f || s.W < 90.0f || s.H < 90.0f) continue;
		const float high = std::min(2.0f * s.H - 46.0f, 190.0f) - s.H, step = 12.0f;
		auto at = [&](float u) { return s.At + s.X * u + s.Y * high; };
		auto free = [&](float u)
		{
			const vec3 p = at(u);
			for (float v : { -16.0f, 12.0f })
				if (!std::any_of(s.Polygons.begin(), s.Polygons.end(), [&](const auto& polygon) { return Craft::Inside(polygon, s.N, p + s.Y * v); })) return false;
			return terrain.Sees(p + s.N * 5.0f - s.X * 14.0f, p + s.N * 5.0f + s.X * 14.0f);
		};
		for (float u = -s.W + step; u < s.W; )
		{
			if (!free(u)) { u += step; continue; }
			float to = u;
			while (to + step < s.W && free(to + step)) to += step;
			const float from = u;
			u = to + step;
			if (to - from < 90.0f || site.R() < 0.3f) continue;
			runs++;
			const int parts = std::max((int)std::ceil((to - from) / 300.0f), 1);
			const vec3 dye = site.R() < 0.5f ? steel : vec3(0.60f, 0.66f, 0.62f);
			const float falls = site.R(0.2f, 0.8f);
			for (int part = 0; part < parts; part++)
			{
				const float u0 = mix(from, to, (float)part / parts), u1 = mix(from, to, (part + 1.0f) / parts);
				const vec3 a = at(u0), b = at(u1), n = s.N, y = s.Y, x = s.X;
				const bool first = part == 0, last = part == parts - 1, box = part == parts / 2;
				TerrainRefine::Hit hit;
				const vec3 q = mix(a, b, falls);
				const float drop = box && terrain.Trace(q + n * 6.0f, Up * -1.0f, 400.0f, hit) ? hit.Distance : 0.0f;
				site.Make(mix(a, b, 0.5f) + n * 8.0f, rust, n, open(a, n), [=](Craft& c)
				{
					c.Metal = 0.5f;
					for (const vec3& p : { vec3(0.0f, 3.6f, 1.0f), vec3(-9.5f, 2.3f, 0.7f) }) // height, radius, tone
					{
						std::vector<vec4> path;
						const vec3 o = n * (p.y + 2.2f) + y * p.x;
						if (first) { path.push_back(vec4(a + y * p.x - n * 3.0f, p.y)); path.push_back(vec4(a + y * p.x + n * 0.5f, p.y)); path.push_back(vec4(a + o + x * 2.4f, p.y)); }
						else path.push_back(vec4(a + o, p.y));
						for (int k = 1; k < 5; k++) path.push_back(vec4(mix(a, b, k / 5.0f) + o + y * c.R(-0.4f, 0.4f), p.y));
						if (last) { path.push_back(vec4(b + o - x * 2.4f, p.y)); path.push_back(vec4(b + y * p.x + n * 0.5f, p.y)); path.push_back(vec4(b + y * p.x - n * 3.0f, p.y)); }
						else path.push_back(vec4(b + o, p.y));
						c.Turn(path, 12, round, dye * p.z);
					}
					for (float d = 22.0f; d < length(b - a) - 6.0f; d += 74.0f) // what holds them
					{
						const vec3 p = a + x * d;
						c.Beam(p + y * 7.0f + n * 1.0f, p - y * 15.0f + n * 1.0f, n, 5.0f, 1.4f, worn);
						c.Extrude(p - x * 2.0f, p + x * 2.0f, { { y * 4.6f, y }, { y * 4.4f + n * 6.4f, Unit(y + n) }, { y * 2.0f + n * 10.0f, n }, { y * -2.0f + n * 10.0f, n }, { y * -4.6f + n * 6.4f, n }, { y * -6.6f + n * 6.0f, n }, { y * -9.0f + n * 7.6f, n }, { y * -12.0f + n * 6.0f, Unit(n - y) }, { y * -12.6f, y * -1.0f } }, worn, grain);
						c.Bolt(p + y * 6.0f + n * 1.6f, n, 1.3f, rivet);
						c.Bolt(p - y * 13.8f + n * 1.6f, n, 1.3f, rivet);
					}
					if (length(b - a) > 60.0f) c.Cable(a + x * 10.0f - y * 14.0f + n * 2.0f, b - x * 10.0f - y * 14.0f + n * 2.0f, c.R(3.0f, 9.0f), 1.0f, black);
					if (drop > 60.0f) // down to a switch
					{
						const vec3 o = q + n * 3.0f - Up * (drop - 62.0f);
						c.Turn({ vec4(q + n * 5.0f - y * 10.0f, 1.9f), vec4(q + n * 3.0f - y * 20.0f, 1.9f), vec4(o, 1.9f) }, 8, round, dye * 0.8f);
						c.Beam(o - Up * 20.0f, o, n, 15.0f, 7.0f, vec3(0.62f, 0.66f, 0.62f));
						c.Frame(o + n * 3.5f - Up * 10.0f, x, y, 6.0f, 8.4f, 1.0f, { vec2(0.6f, -0.4f), vec2(0.4f, 0.7f), vec2(-0.5f, 0.7f), vec2(-0.9f, 0.0f) }, worn, grain, 1);
						c.Turn({ vec4(o + n * 3.5f - Up * 10.0f, 1.2f), vec4(o + n * 6.6f - Up * 10.0f, 1.2f), vec4(o + n * 7.4f - Up * 6.0f, 0.9f), vec4(o + n * 7.8f - Up * 4.6f, 0.2f) }, 8, Plain, vec3(0.38f, 0.05f, 0.03f));
					}
				});
			}
		}
	}

	// ---- what people left there. Never where anyone walks
	std::vector<vec4> taken;
	for (const auto& actor : Map.Actors)
		if (actor && (actor->IsA("Inventory") || actor->IsA("Decoration") || actor->IsA("NavigationPoint") || actor->IsA("Trigger"))) taken.push_back(vec4(actor->Location, 46.0f));
	auto room = [&](const vec3& p, float r)
	{
		if (std::any_of(taken.begin(), taken.end(), [&](const vec4& t) { return length(p - t.xyz()) < t.w + r; }) || !ground.Clear(p, r + 40.0f)) return false;
		for (int k = 0; k < 8; k++)
			for (float h : { 4.0f, 40.0f })
				if (!terrain.Sees(p + Up * h, p + Up * h + vec3(std::cos(k * 0.7854f), std::sin(k * 0.7854f), 0.0f) * (r + 1.0f))) return false;
		TerrainRefine::Hit hit;
		return terrain.Trace(p + Up * 4.0f, Up * -1.0f, 9.0f, hit) && terrain.Trace(p + Up * 4.0f + vec3(r, 0.0f, 0.0f), Up * -1.0f, 9.0f, hit) && terrain.Trace(p + Up * 4.0f - vec3(r, 0.0f, 0.0f), Up * -1.0f, 9.0f, hit);
	};
	auto solid = [&](const vec3& p, float r, float tall) { Boles.push_back({ p - Up * 10.0f, r, tall + 10.0f, site.Thing }); };
	auto drum = [=](Craft& c, const vec3& foot, const vec3& up, const vec3& dye)
	{
		c.Metal = 0.35f;
		std::vector<vec4> path;
		for (const vec2& p : { vec2(0.6f, 15.0f), vec2(0.0f, 16.6f), vec2(1.4f, 17.0f), vec2(2.4f, 16.2f), vec2(16.6f, 16.2f), vec2(17.4f, 17.2f), vec2(18.8f, 17.2f), vec2(19.6f, 16.2f), vec2(33.4f, 16.2f), vec2(34.2f, 17.2f), vec2(35.6f, 17.2f), vec2(36.4f, 16.2f), vec2(50.2f, 16.2f), vec2(51.0f, 17.0f), vec2(52.4f, 16.8f), vec2(52.4f, 15.8f), vec2(50.8f, 15.4f), vec2(50.8f, 0.1f) }) path.push_back(vec4(foot + up * (p.x * 0.74f), p.y * 0.74f));
		c.Turn(path, 26, vec4(c.R(), 1.0f, c.R(), 1.0f / 100.0f), dye, 0.35f);
		const vec3 x = Unit(cross(up, vec3(0.3f, 0.8f, 0.1f)));
		c.Turn({ vec4(foot + up * 37.4f + x * 7.0f, 1.7f), vec4(foot + up * 38.4f + x * 7.0f, 1.7f), vec4(foot + up * 38.5f + x * 7.0f, 0.1f) }, 9, Plain, rivet);
	};
	auto dyes = [](Craft& c) { static const vec3 all[] = { vec3(0.75f, 0.70f, 0.64f), vec3(0.34f, 0.52f, 0.62f), vec3(0.42f, 0.56f, 0.40f), vec3(0.95f, 0.62f, 0.22f) }; return all[(int)(c.R() * 3.99f)]; };
	auto tool = [=](Craft& c, const vec3& foot, const vec3& top, const vec3& n, bool pick)
	{
		c.Metal = 0.0f;
		c.Pole(foot, top, 0.85f, 0.75f, Oak * 1.1f, 0.004f);
		const vec3 way = Unit(top - foot), side = Unit(cross(way, n));
		c.Metal = 0.6f;
		if (pick) c.Turn({ vec4(top - side * 12.0f - way * 3.4f, 0.2f), vec4(top - side * 7.0f - way * 1.0f, 0.9f), vec4(top - side * 1.8f, 1.3f), vec4(top + side * 1.8f, 1.3f), vec4(top + side * 7.0f - way * 1.0f, 1.0f), vec4(top + side * 11.5f - way * 3.2f, 0.5f) }, 8, round, worn);
		else c.Fold(5, 5, [=](float s, float t) { const float w = (2.0f * t - 1.0f); return foot + way * (12.0f - 13.5f * s) + side * (w * 5.0f * (1.0f - 0.35f * s * s * s)) + n * (1.6f * w * w - 1.0f * s); }, [](float s, float t) { return vec2(0.2f + 0.08f * t, 0.3f + 0.1f * s); }, [=](float, float) { return worn; });
	};
	auto rope = [=](Craft& c, const vec3& foot, float r)
	{
		std::vector<vec4> path;
		for (int k = 0; k <= 144; k++) { const float a = k * 0.2617994f; path.push_back(vec4(foot + vec3(std::cos(a), std::sin(a), 0.0f) * (r + 0.8f * std::sin(k * 0.37f)) + Up * (0.7f + 0.95f * (k / 24)) + Scatter(c.Chance) * 0.2f, 0.65f)); }
		c.Metal = 0.0f;
		c.To.Look = c.Bare(0.85f);
		c.Turn(path, 6, Plain, Hemp);
	};
	auto sack = [=](Craft& c, const vec3& p, float turn, const vec3& tint)
	{
		const vec3 x(std::cos(turn), std::sin(turn), 0.0f), y(-x.y, x.x, 0.0f), from = Scatter(c.Chance) * 40.0f;
		c.Metal = 0.0f;
		c.Fold(16, 18, [=](float s, float t)
		{
			const float a = 3.14159f * s, b = 6.2831853f * t;
			vec3 q(-std::cos(a) * 17.0f, std::sin(a) * std::cos(b) * 11.0f, std::sin(a) * std::sin(b) * 7.0f);
			q.z = std::max(q.z, -4.6f) + 4.6f;
			q += q * (0.10f * NaturalRock::Noise(q * 0.13f + from)) + vec3(0.0f, 0.0f, 0.7f * NaturalRock::Noise(q * 0.4f + from));
			return p + x * q.x + y * q.y + Up * q.z;
		}, [&](float, float) { return c.Bare(0.85f); }, [=](float s, float) { return tint * (std::abs(s - 0.5f) > 0.47f ? 0.45f : 1.0f); });
	};
	int left = 0;
	for (const Foot& wall : walls)
		for (int tries = (int)(length(wall.B - wall.A) / 70.0f) + 1; tries > 0; tries--)
		{
			const float t = site.R(), chance = site.R();
			const vec3 way = Unit(wall.B - wall.A), n = wall.Out;
			const float r = chance < 0.36f ? 34.0f : chance < 0.52f ? 26.0f : chance < 0.70f ? 21.0f : chance < 0.86f ? 30.0f : 24.0f;
			const vec3 p = mix(wall.A, wall.B, t) + n * (r + 3.0f);
			if (site.R() < 0.35f || !room(p, r)) continue;
			taken.push_back(vec4(p, r + 60.0f));
			left++;
			const bool inside = ground.Indoors(p);
			if (chance < 0.36f) // drums
			{
				const vec3 p1 = p - way * 13.2f - n * 12.0f, p2 = p + way * 13.2f - n * 14.0f, p3 = p - n * 2.0f + way * 2.0f;
				const bool three = site.R() < 0.4f;
				site.Make(p + Up * 30.0f, rust, n, inside, [=](Craft& c) { drum(c, p1, Up, dyes(c)); drum(c, p2, Unit(Up + Scatter(c.Chance) * 0.01f), dyes(c)); if (three) drum(c, p3 + n * 12.0f, Up, dyes(c)); });
				solid(p1, 13.0f, 39.0f);
				solid(p2, 13.0f, 39.0f);
				if (three) solid(p3 + n * 12.0f, 13.0f, 39.0f);
			}
			else if (chance < 0.52f) // tools against the wall, a bucket
			{
				const vec3 foot = p - n * 11.0f, face = p - n * (r + 0.4f);
				site.Make(p + Up * 24.0f, rust, n, inside, [=](Craft& c)
				{
					tool(c, foot - way * 9.0f, face - way * 7.0f + Up * 42.0f, n, true);
					tool(c, foot + way * 6.0f - n * 3.0f, face + way * 8.0f + Up * 48.0f, n, false);
				});
				const vec3 b = foot + way * 25.0f + n * 4.0f;
				site.Apart(Breaks(Thing::Wood, 1e5f, true), [&] { site.Make(b + Up * 6.0f, rust, Up, inside, [=](Craft& c)
				{
					c.Metal = 0.5f;
					c.Turn({ vec4(b, 0.1f), vec4(b, 4.5f), vec4(b + Up * 10.4f, 6.4f), vec4(b + Up * 11.0f, 6.9f), vec4(b + Up * 11.5f, 6.6f), vec4(b + Up * 10.4f, 6.0f), vec4(b + Up * 2.0f, 4.5f), vec4(b + Up * 2.0f, 0.1f) }, 18, round, steel);
					std::vector<vec4> handle;
					for (int k = 0; k <= 8; k++) handle.push_back(vec4(b + Up * (10.4f - 4.0f * std::sin(k * 0.3927f)) + way * (std::cos(k * 0.3927f) * 6.6f) + n * (std::sin(k * 0.3927f) * 6.0f), 0.25f));
					c.Turn(handle, 5, Plain, rivet);
				}); });
			}
			else if (chance < 0.70f) // what was dug
				site.Make(p + Up * 14.0f, stones, n, inside, [=](Craft& c)
				{
					for (int k = 0; k < 26; k++)
					{
						const float far = r * std::sqrt(c.R()), a = c.R(0.0f, 6.2831f), size = c.R(3.0f, 9.0f) * (1.25f - 0.5f * far / r);
						c.To.Stone(p - n * 4.0f + vec3(std::cos(a), std::sin(a), 0.0f) * far + Up * (std::max(r * 0.55f - far * 0.62f, 0.0f) * c.R(0.35f, 1.0f) + size * 0.3f), vec3(size, size * 0.85f, size * 0.7f), c.Chance);
					}
				});
			else if (chance < 0.86f) // sacks
			{
				site.Make(p + Up * 14.0f, nullptr, n, inside, [=](Craft& c)
				{
					const float turn = std::atan2(way.y, way.x);
					const vec3 tint = mix(Hemp, OldHay, c.R()) * c.R(0.8f, 1.1f);
					sack(c, p - way * 14.0f - n * 12.0f, turn + c.R(-0.2f, 0.2f), tint);
					sack(c, p + way * 15.0f - n * 10.0f, turn + c.R(-0.3f, 0.3f), tint * 0.9f);
					sack(c, p + n * 8.0f + way * 2.0f, turn + c.R(-0.5f, 0.5f), tint * 1.05f);
					sack(c, p - n * 8.0f + Up * 10.4f + way * c.R(-3.0f, 3.0f), turn + c.R(-0.3f, 0.3f), tint);
				});
				solid(p - n * 6.0f, 22.0f, 22.0f);
			}
			else // a reel of cable
			{
				const vec3 axle = way, o = p - n * 1.0f;
				site.Thing = Breaks(Thing::Wood, 45.0f);
				site.Make(p + Up * 24.0f, wood, n, inside, [=](Craft& c)
				{
					const vec3 m = o + Up * 23.0f;
					for (float e : { -1.0f, 1.0f })
						c.Turn({ vec4(m + axle * (e * 11.0f), 2.0f), vec4(m + axle * (e * 11.0f), 23.0f), vec4(m + axle * (e * 13.4f), 23.0f), vec4(m + axle * (e * 13.4f), 2.6f), vec4(m + axle * (e * 13.0f), 0.1f) }, 28, vec4(0.02f, 0.21f, 0.1f, 1.0f / 105.0f), OldOak);
					std::vector<vec4> wound;
					for (int k = 0; k <= 22; k++) wound.push_back(vec4(m + axle * (-11.0f + k), 16.4f + (k % 2 ? 0.9f : 0.0f)));
					c.Turn(wound, 22, Plain, black * 1.6f);
					c.Cable(m + n * 16.8f, o + n * 24.0f + way * 14.0f + Up * 1.0f, 8.0f, 1.0f, black * 1.6f);
				});
				solid(o, 21.0f, 46.0f);
				site.Thing = -1;
			}
		}

	// ---- on the crates
	for (const Side* side : sides)
	{
		const Side& s = *side;
		if (s.What != Crate || s.N.z < 0.9f || s.W < 55.0f || s.H < 55.0f || !s.Whole || !terrain.Sees(s.At + Up * 3.0f, s.At + Up * 60.0f)) continue;
		if (std::any_of(taken.begin(), taken.end(), [&](const vec4& t) { return length(vec2(t.x - s.At.x, t.y - s.At.y)) < 80.0f && t.z > s.At.z - 10.0f && t.z < s.At.z + 90.0f; }) || site.R() < 0.35f) continue;
		const float chance = site.R(), half = std::min(std::min(s.W, s.H), 64.0f);
		const vec3 at = s.At, x = s.X, y = s.Y;
		left++;
		if (chance < 0.4f) // a sheet thrown over it
			site.Make(at + Up * 6.0f, nullptr, Up, true, [=](Craft& c)
			{
				const vec3 from = Scatter(c.Chance) * 60.0f, tint = c.R() < 0.5f ? vec3(0.10f, 0.115f, 0.07f) : vec3(0.15f, 0.12f, 0.075f);
				const float turn = c.R(-0.16f, 0.16f), slip = c.R(-16.0f, 16.0f);
				const vec3 u = Unit(x + y * turn), v = Unit(y - x * turn);
				c.Fold(34, 34, [=](float a, float b)
				{
					vec3 p = u * (half * 1.22f * (2.0f * a - 1.0f) + slip) + v * (half * 1.05f * (2.0f * b - 1.0f));
					float px = dot(p, x), py = dot(p, y), drop = 0.0f;
					const float ox = std::abs(px) - s.W, oy = std::abs(py) - s.H; // beyond the edge it hangs
					if (ox > 0.0f) { drop += ox; px = (px > 0.0f ? 1.0f : -1.0f) * (s.W + 2.6f + 1.2f * NaturalRock::Noise(vec3(py * 0.09f, ox * 0.03f, from.x))); }
					if (oy > 0.0f) { drop += oy; py = (py > 0.0f ? 1.0f : -1.0f) * (s.H + 2.6f + 1.2f * NaturalRock::Noise(vec3(px * 0.09f, oy * 0.03f, from.y))); }
					const vec3 q = x * px + y * py;
					return at + q + Up * (2.6f + (drop > 0.0f ? 0.0f : 1.6f) * (0.6f + NaturalRock::Noise(q * 0.045f + from)) + 0.7f * NaturalRock::Noise(q * 0.13f + from) - drop);
				}, [&](float, float) { return c.Bare(0.9f); }, [=](float a, float b) { return tint * (0.85f + 0.25f * NaturalRock::Noise(vec3(a * 5.0f, b * 5.0f, from.z))); });
			});
		else if (chance < 0.7f)
		{
			site.Make(at + Up * 6.0f, rust, Up, true, [=](Craft& c) // a coil of rope, a tin, a hammer
			{
				rope(c, at + x * c.R(-24.0f, 4.0f) + y * c.R(-20.0f, 20.0f) + Up * 1.3f, c.R(9.0f, 13.0f));
			});
			site.Apart(Breaks(Thing::Wood, 1e5f, true), [&] { const vec3 o = at + x * 34.0f + y * site.R(-26.0f, 26.0f) + Up * 1.3f; site.Make(o + Up * 4.0f, rust, Up, true, [=](Craft& c)
			{
				c.Metal = 0.5f;
				c.Turn({ vec4(o, 0.1f), vec4(o, 3.7f), vec4(o + Up * 0.6f, 3.9f), vec4(o + Up * 8.0f, 3.9f), vec4(o + Up * 8.4f, 3.6f), vec4(o + Up * 8.1f, 0.1f) }, 16, round, dyes(c));
			}); });
			site.Apart(Breaks(Thing::Wood, 1e5f, true), [&] { site.Make(at - x * 30.0f - y * 34.0f + Up * 4.0f, rust, Up, true, [=](Craft& c)
			{
				const vec3 a = at - x * 30.0f - y * 34.0f + Up * 2.4f, b = a + x * 14.0f + y * 5.0f, w = Unit(cross(b - a, Up));
				c.Metal = 0.0f;
				c.Pole(a, b, 0.7f, 0.6f, Oak);
				c.Metal = 0.6f;
				c.Beam(b - w * 3.0f, b + w * 3.0f, Up, 2.0f, 2.0f, worn);
			}); });
		}
		else
		{
			for (int k = 0; k < 2; k++) // smaller ones of wood
				site.Apart(Breaks(Thing::Wood, 30.0f, true), [&] { site.Make(at + x * (k ? 28.0f : -18.0f) + Up * 20.0f, wood, Up, true, [=](Craft& c)
				{
					const float turn = c.R(-0.5f, 0.5f), size = k ? 13.0f : 18.0f, tall = k ? 17.0f : 25.0f;
					const vec3 u = Unit(x + y * turn), v = cross(Up, u), o = at + x * (k ? 28.0f : -18.0f) + y * c.R(-22.0f, 22.0f) + Up * 1.0f, tint = Oak * c.R(0.7f, 1.0f);
					for (float e : { -1.0f, 1.0f })
						for (int i = 0; i < 3; i++)
						{
							const float h = (i + 0.5f) * tall / 3.0f;
							c.Beam(o + u * (e * size) - v * size + Up * h, o + u * (e * size) + v * size + Up * h, u * e, tall / 3.0f - 0.5f, 1.3f, tint);
							c.Beam(o + v * (e * size) - u * size + Up * h, o + v * (e * size) + u * size + Up * h, v * e, tall / 3.0f - 0.5f, 1.3f, tint);
						}
					for (int i = 0; i < 4; i++) c.Beam(o - u * (size + 0.6f) + v * (size * (0.5f * i - 0.75f)) + Up * tall, o + u * (size + 0.6f) + v * (size * (0.5f * i - 0.75f)) + Up * tall, Up, size * 0.5f - 0.5f, 1.3f, tint * 1.05f);
					for (float e : { -1.0f, 1.0f }) for (float g : { -1.0f, 1.0f }) c.Beam(o + u * (e * (size + 0.8f)) + v * (g * (size - 2.0f)), o + u * (e * (size + 0.8f)) + v * (g * (size - 2.0f)) + Up * tall, u * e, 4.0f, 1.4f, tint * 0.75f);
				}); });
			site.Skip();
		}
	}
	fprintf(stderr, "Level: the mine has %zu sides, %zu seams, %d lamp-posts, %d edges of steel, %d girders, %d runs of pipes, %d things left there\n", sides.size(), seams.size(), posts, irons, girders, runs, left);
}
