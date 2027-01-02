#include "NaturalCraft.h"

// The wreck of the ship. Its hull stays that of the map; on it goes what gives it a body: girders along its edges, frames and plates that stand out of it,
// some torn off, real windows where they were painted, its name in letters of tube, the depth of its engine. Where: read from the polygons of the hull.

namespace
{
	struct Side // a flat part of the hull with one mapping of its texture
	{
		std::string Name;
		std::vector<int> Surfaces;
		vec3 N, Base, U, V; // U, V: units for each whole repeat
		std::vector<std::vector<vec3>> Polygons;
		vec2 Lo = vec2(1e30f), Hi = vec2(-1e30f);

		vec3 At(float u, float v) const { return Base + U * u + V * v; }
		vec2 Of(const vec3& p) const // U and V need not be square to each other
		{
			const vec3 d = p - Base, a = cross(V, N), b = cross(N, U);
			return vec2(dot(d, a) / dot(U, a), dot(d, b) / dot(V, b));
		}
	};
	struct Ridge { vec3 A, B, N1, N2, Out1, Out2; }; // where two of them meet

	bool In(const std::vector<vec3>& polygon, const vec3& n, const vec3& p, float slack)
	{
		bool left = false, right = false;
		for (size_t i = 0; i < polygon.size(); i++)
		{
			const vec3 a = polygon[i], along = polygon[(i + 1) % polygon.size()] - a;
			const float side = dot(cross(along, p - a), n) / std::max(length(along), 0.01f);
			left |= side > slack;
			right |= side < -slack;
		}
		return !(left && right);
	}
	bool Covers(const Side& side, const vec3& p, float slack = 0.5f)
	{
		return std::any_of(side.Polygons.begin(), side.Polygons.end(), [&](const auto& polygon) { return In(polygon, side.N, p, slack); });
	}
	// Its new body, in a frame of its own: s = along it from the nose, b = to its right, h = up; it lies nose down
	struct Hull
	{
		static constexpr float From = -160.0f, To = 5420.0f, HoopHalf = 32.0f, TrenchFrom = 980.0f, TrenchTo = 4600.0f, TrenchLow = 1.0f, TrenchHigh = 5.6f, SpineFrom = 1700.0f, SpineHalf = 7.5f, VisorFrom = 545.0f, VisorTo = 675.0f, VisorHalf = 50.0f;
		static constexpr float Hoops[] = { 860.0f, 1480.0f, 2000.0f, 2520.0f, 3165.0f, 3810.0f, 4455.0f, 5060.0f };
		std::vector<Side> Old; // the hull of the map, that it has to go around
		const vec3 Right = Unit(vec3(0.8823f, -0.4707f, 0.0f)), Aft = Unit(vec3(-0.4707f, -0.8823f, 0.142f)), Over = cross(Aft, Right), Nose = vec3(0.4707f, 0.8823f, 0.0f) * -3560.0f + vec3(0.8823f, -0.4707f, 0.0f) * 5062.0f + vec3(0.0f, 0.0f, -715.0f);

		static float Curve(float x, const std::vector<vec2>& p) // through all of these, without overshooting
		{
			const int last = (int)p.size() - 1;
			x = clamp(x, p[0].x, p[last].x);
			int i = 0;
			while (i < last - 1 && x > p[i + 1].x) i++;
			auto slope = [&](int k) { return (p[k + 1].y - p[k].y) / (p[k + 1].x - p[k].x); };
			auto bend = [&](int k) { if (k == 0) return slope(0); if (k == last) return slope(last - 1); const float a = slope(k - 1), b = slope(k); return a * b <= 0.0f ? 0.0f : 2.0f * a * b / (a + b); };
			const float w = p[i + 1].x - p[i].x, t = (x - p[i].x) / w, r = 1.0f - t;
			return (1.0f + 2.0f * t) * r * r * p[i].y + t * r * r * w * bend(i) + t * t * (3.0f - 2.0f * t) * p[i + 1].y - t * t * r * w * bend(i + 1);
		}
		static float Round(float s, float a) // how far from its axis
		{
			static const std::vector<vec2> wide = { { -160, 300 }, { -60, 640 }, { 100, 850 }, { 400, 1010 }, { 800, 1130 }, { 1200, 1215 }, { 2000, 1270 }, { 3000, 1275 }, { 3900, 1240 }, { 4400, 1190 }, { 4800, 1060 }, { 5250, 1010 }, { 5440, 980 } };
			static const std::vector<vec2> top = { { -160, 60 }, { 0, 150 }, { 200, 265 }, { 400, 395 }, { 800, 605 }, { 1200, 735 }, { 1700, 745 }, { 2600, 705 }, { 3600, 650 }, { 4400, 600 }, { 5000, 520 }, { 5440, 490 } };
			static const std::vector<vec2> belly = { { -160, 200 }, { 0, 430 }, { 200, 560 }, { 600, 760 }, { 1200, 900 }, { 2000, 900 }, { 3000, 830 }, { 3800, 745 }, { 4300, 590 }, { 4700, 490 }, { 5250, 480 }, { 5440, 465 } };
			const float c = std::abs(std::cos(a)), n = std::sin(a);
			return std::pow(std::pow(c / Curve(s, wide), 2.5f) + std::pow(std::abs(n) / Curve(s, n > 0.0f ? top : belly), 2.5f), -0.4f);
		}
		vec3 Way(float a) const { return Right * std::cos(a) + Over * std::sin(a); }
		vec3 Of(const vec3& p) const { const vec3 d = p - Nose; return vec3(dot(d, Aft), dot(d, Right), dot(d, Over)); }
		static bool Deep(float s, float degrees)
		{
			const float d = degrees > 180.0f ? 400.0f : degrees < 90.0f ? degrees : 180.0f - degrees;
			return (d > TrenchLow && d < TrenchHigh && s > TrenchFrom && s < TrenchTo) || (std::abs(degrees - 90.0f) < VisorHalf && s > VisorFrom && s < VisorTo);
		}
		float Reach(float s, float a, bool plain = false) const // plain = without what is let into it or stands out
		{
			const vec3 from = Nose + Aft * s;
			vec3 way = Way(a);
			float old = 0.0f, r = Round(s, a), room = 12.0f, out = 1.0f;
			for (int k = 0; k < 6 && old == 0.0f && (k == 0 || std::sin(a) < 0.0f); k++) // below the last of it, straight on down into the ground
			{
				const float b = a + (std::cos(a) > 0.0f ? 0.02f : -0.02f) * k;
				way = Way(b);
				for (const Side& side : Old)
				{
					const float t = dot(side.N, way);
					if (std::abs(t) < 1e-4f) continue;
					const float l = dot(side.N, side.Polygons[0][0] - from) / t;
					if (l > old && Covers(side, from + way * l, 1.0f)) old = l;
				}
				if (old > 0.0f && k > 0) { way = Way(a); old *= std::abs(std::cos(b)) / std::max(std::abs(std::cos(a)), 0.1f); }
			}
			if (old > 0.0f) // where it stands in the ground and one can walk up to it, it keeps to what one bumps into
			{
				const vec3 p = from + way * old;
				const float low = mix(-900.0f, -1150.0f, Ramp(3000.0f, 3900.0f, s));
				room = mix(4.0f, 12.0f, Ramp(110.0f, 300.0f, length(p - vec3(3240.0f, -6948.0f, -1170.0f))));
				out = Ramp(low, low + 450.0f, p.z);
				r = mix(old + room, std::max(r, old + room), out);
			}
			if (plain) return r;
			const float degrees = a / 0.0174532925f, d = std::abs(degrees - 90.0f);
			for (float hoop : Hoops)
				if (std::abs(s - hoop) < HoopHalf) r += 18.0f * out;
			if (d < SpineHalf && s > SpineFrom) r += 40.0f;
			if (d < VisorHalf && s > VisorTo && s < VisorTo + 70.0f) r += 26.0f * (1.0f - (s - VisorTo) / 70.0f);
			if (Deep(s, degrees)) r = std::max(old + room, r - (s < TrenchFrom ? 34.0f : 92.0f));
			return r;
		}
		vec3 At(float s, float a, float part = 1.0f) const
		{
			const vec3 p = Nose + Aft * s + Way(a) * (Reach(s, a) * part), blunt(0.463f, 0.867f, 0.183f); // one can walk between its nose and the rock
			const float over = dot(blunt, p - vec3(2972.7f, -5834.5f, -725.9f)) - mix(7.0f, 300.0f, Ramp(-830.0f, -560.0f, p.z));
			return over > 0.0f ? p - Aft * (over / dot(blunt, Aft)) : p;
		}
		struct Place { vec3 P, X, Y, N; }; // X = towards the nose, Y = around it, upwards on its right
		Place On(float s, float degrees, float up = 0.0f) const
		{
			const float a = degrees * 0.0174532925f;
			auto at = [&](float s, float a) { return Nose + Aft * s + Way(a) * Reach(s, a, true); };
			Place q;
			q.X = Unit(at(s - 9.0f, a) - at(s + 9.0f, a));
			const vec3 y = at(s, a + 0.008f) - at(s, a - 0.008f);
			q.N = Unit(cross(q.X, y));
			q.Y = cross(q.N, q.X);
			q.P = At(s, a) + q.N * up;
			return q;
		}
		static constexpr float TornAt = 4130.0f, TornHigh = -200.0f, TornLong = 300.0f, TornTall = 150.0f; // where its side was torn open
		static float TornEdge(float way) { return 1.0f + 0.22f * std::sin(3.0f * way + 1.0f) + 0.15f * std::sin(7.0f * way + 2.0f) + 0.09f * std::sin(13.0f * way); }
		static float Torn(const vec3& q) // below 0 = in the hole
		{
			if (q.y < 0.0f) return 1000.0f;
			const float x = (q.x - TornAt) / TornLong, y = (q.z - TornHigh) / TornTall;
			return (length(vec2(x, y)) - TornEdge(std::atan2(y, x))) * TornTall;
		}
	};
	bool Says(const std::string& name, const char* part) // whatever the case
	{
		std::string low = name;
		std::transform(low.begin(), low.end(), low.begin(), [](unsigned char c) { return (char)std::tolower(c); });
		return low.find(part) != std::string::npos;
	}
}

void NaturalPlants::Wreck(const TerrainRefine& terrain, Ground& ground, std::vector<Seed>& seeds)
{
	const UModel* model = terrain.Model;
	std::vector<Side> sides;
	UTexture *plate = nullptr, *grey = nullptr, *mud = nullptr, *rock = nullptr;
	for (const BspSurface& surface : model->Surfaces)
	{
		if (!surface.Material) continue;
		const std::string name = surface.Material->Name;
		if (name == "Htest10") plate = surface.Material;
		else if (name == "Hullwk") grey = surface.Material;
		else if (name == "Dirt2") mud = surface.Material;
		else if (name == "Wrcka1x") rock = surface.Material;
	}
	if (!plate || !grey || !mud || !rock)
		return; // another map by that name

	for (const BspNode& node : model->Nodes)
	{
		if (node.NumVertices < 3) continue;
		const BspSurface& surface = model->Surfaces[node.Surf];
		if (!surface.Material) continue;
		const std::string name = surface.Material->Name;
		if (!Says(name, "vhull") && !Says(name, "phul") && !Says(name, "htest") && !Says(name, "vnacell") && !Says(name, "vname")) continue;
		std::vector<vec3> points;
		for (int i = 0; i < node.NumVertices; i++)
			points.push_back(model->Points[model->Vertices[node.VertPool + i]]);
		if (points[0].x < -600.0f || points[0].x > 3500.0f || points[0].y < -10700.0f || points[0].y > -5200.0f) continue; // the same textures elsewhere
		const vec3 n = model->Vectors[surface.vNormal], u = model->Vectors[surface.vTextureU] * (1.0f / surface.Material->Width), v = model->Vectors[surface.vTextureV] * (1.0f / surface.Material->Height);
		const float square = dot(u, cross(v, n));
		if (std::abs(square) < 1e-12f) continue;
		Side side;
		side.Name = name;
		side.N = n;
		side.U = cross(v, n) * (1.0f / square);
		side.V = cross(n, u) * (1.0f / square);
		side.Base = model->Points[surface.pBase] - side.U * ((float)surface.PanU / surface.Material->Width) - side.V * ((float)surface.PanV / surface.Material->Height);
		auto same = std::find_if(sides.begin(), sides.end(), [&](const Side& s) { return s.Name == name && length(s.N - side.N) + length(s.U - side.U) + length(s.V - side.V) + length(s.Base - side.Base) < 0.05f; });
		Side& to = same != sides.end() ? *same : sides.emplace_back(side);
		to.Surfaces.push_back(node.Surf);
		for (const vec3& p : points)
		{
			const vec2 q = to.Of(p);
			to.Lo = vec2(std::min(to.Lo.x, q.x), std::min(to.Lo.y, q.y));
			to.Hi = vec2(std::max(to.Hi.x, q.x), std::max(to.Hi.y, q.y));
		}
		to.Polygons.push_back(std::move(points));
	}
	// Where its sides meet
	std::vector<Ridge> ridges, feet; // feet: where it stands in the ground
	const Side nothing{};
	for (const Side& side : sides)
		for (const auto& polygon : side.Polygons)
		{
			vec3 middle(0.0f);
			for (const vec3& p : polygon) middle += p * (1.0f / polygon.size());
			for (size_t k = 0; k < polygon.size(); k++)
			{
				const vec3 a = polygon[k], b = polygon[(k + 1) % polygon.size()], way = Unit(b - a);
				vec3 out = Unit(cross(way, side.N));
				if (dot(out, a - middle) < 0.0f) out = out * -1.0f;
				const float l = length(b - a);
				const int steps = std::max((int)(l / 10.0f), 1);
				const Side* before = nullptr;
				int from = 0;
				for (int i = 0; i <= steps; i++)
				{
					const Side* beside = nullptr;
					if (i < steps)
					{
						beside = &nothing;
						const vec3 p = mix(a, b, (i + 0.5f) / steps);
						for (const Side& other : sides)
						{
							if (std::abs(dot(other.N, p - other.Polygons[0][0])) > 0.7f) continue;
							if (dot(other.N, side.N) > 0.995f) { if (Covers(other, p + out * 1.5f)) { beside = nullptr; break; } }
							else if (Covers(other, p, 0.8f)) beside = &other;
						}
						if (beside && beside != &nothing && std::make_tuple(side.N.x, side.N.y, side.N.z) > std::make_tuple(beside->N.x, beside->N.y, beside->N.z)) beside = nullptr; // it is found from there too
					}
					if (beside == before) continue;
					if (before == &nothing && a.z + b.z < -2000.0f)
						feet.push_back({ mix(a, b, (float)from / steps), mix(a, b, (float)i / steps), side.N, side.N, out, out });
					else if (before && before != &nothing)
						ridges.push_back({ mix(a, b, (float)from / steps), mix(a, b, (float)i / steps), side.N, before->N, out, vec3(0.0f) });
					before = beside;
					from = i;
				}
			}
		}
	for (bool joined = true; joined; )
	{
		joined = false;
		for (size_t i = 0; i < ridges.size() && !joined; i++)
			for (size_t k = i + 1; k < ridges.size() && !joined; k++)
			{
				Ridge &a = ridges[i], &b = ridges[k];
				if (length(a.N1 - b.N1) > 0.01f || length(a.N2 - b.N2) > 0.01f) continue;
				const vec3 way = Unit(a.B - a.A);
				const float l = length(a.B - a.A), s = dot(b.A - a.A, way), t = dot(b.B - a.A, way);
				if (length(b.A - a.A - way * s) > 1.5f || length(b.B - a.A - way * t) > 1.5f || std::min(s, t) > l + 12.0f || std::max(s, t) < -12.0f) continue;
				const vec3 from = a.A;
				a.A = from + way * std::min(std::min(s, t), 0.0f);
				a.B = from + way * std::max(std::max(s, t), l);
				ridges.erase(ridges.begin() + k);
				joined = true;
			}
	}
	for (Ridge& r : ridges)
		r.Out2 = Unit(r.N1 - r.N2 * dot(r.N1, r.N2)) * (dot(r.Out1, r.N2) > 0.0f ? 1.0f : -1.0f);

	Site site = { seeds, 1147 };
	const vec3 steel(2.3f, 2.4f, 2.6f), dark(1.1f, 1.12f, 1.2f), stern(-0.47f, -0.883f, 0.0f);
	const float grain = 1.0f / 460.0f;
	static const vec4 tube(0.62f, 0.06f, 0.36f, 0.0005f); // a part of that texture without lines, for what is round
	auto section = [](const std::vector<vec2>& shape, const vec3& x, const vec3& n) // of a bar with sharp bends: x across it, n out of the hull
	{
		std::vector<Craft::Edge> edges;
		for (size_t i = 0; i + 1 < shape.size(); i++)
		{
			const vec2 way = shape[i + 1] - shape[i];
			const vec3 out = Unit(n * way.x - x * way.y);
			for (const vec2& p : { shape[i], shape[i + 1] })
				edges.push_back({ x * p.x + n * p.y, out });
		}
		return edges;
	};

	// A plate of armour with round rims; peel = how far one end of it has come away
	auto plating = [grain](Craft& c, const vec3& at, const vec3& x, const vec3& y, float w, float h, float thick, float peel, const vec3& tint)
	{
		const vec3 n = Unit(cross(x, y));
		const int rows = peel > 0.0f ? 14 : 8, columns = 6;
		const float dent = c.R(1.0f, 3.2f), rim = 4.0f;
		auto place = [=](float t, int count, float half) { const float i = t * count; return i < 1.0f ? i * rim - half : i > count - 1.0f ? half - (count - i) * rim : rim - half + (i - 1.0f) * (2.0f * half - 2.0f * rim) / (count - 2); };
		auto surface = [=](float s, float t)
		{
			const float u = place(s, rows, w), v = place(t, columns, h), edge = std::min(std::min(std::min(s, 1.0f - s) * rows, std::min(t, 1.0f - t) * columns), 1.0f), far = std::max(u / w - 0.1f, 0.0f) / 0.9f;
			const vec3 p = at + x * (u - peel * 0.28f * far * far) + y * v;
			return p + n * (edge * (thick + dent * NaturalRock::Noise(p * 0.013f)) - 1.0f + peel * far * far * (1.0f + 0.25f * v / h));
		};
		const vec2 o(c.R(), c.R());
		c.Fold(rows, columns, surface, [=](float s, float t) { return o + vec2(place(s, rows, w), place(t, columns, h)) * grain; }, [=](float, float) { return tint; });
		if (peel == 0.0f)
			for (float s : { -1.0f, 1.0f })
			{
				const int across = std::max((int)(w / 34.0f), 1), up = std::max((int)(h / 34.0f), 1);
				for (int i = 0; i <= across; i++) c.Bolt(at + x * ((w - 13.0f) * (2.0f * i / across - 1.0f)) + y * (s * (h - 13.0f)) + n * thick, n, 3.0f, vec3(0.17f, 0.155f, 0.14f));
				for (int i = 1; i < up; i++) c.Bolt(at + x * (s * (w - 13.0f)) + y * ((h - 13.0f) * (2.0f * i / up - 1.0f)) + n * thick, n, 3.0f, vec3(0.17f, 0.155f, 0.14f));
			}
	};
	auto lit = [](Craft& c, const vec3& at, const vec3& x, const vec3& y, float w, float h, const vec3& heart, const vec3& rim) // a panel that glows
	{
		c.Metal = 2.0f;
		c.Fold(4, 8, [=](float s, float t) { return at + y * (h * (2.0f * s - 1.0f)) + x * (w * (2.0f * t - 1.0f)); }, [&](float, float) { return c.Bare(1.0f); }, [=](float s, float t) { return mix(rim, heart, std::sin(3.14159f * s) * std::sqrt(std::sin(3.14159f * t))); });
		c.Metal = 0.8f;
	};

	// ---- its shape. The hull of the map stays inside, for one to walk into; around it goes a real one: s = along it from the nose, a = around it from its right side, up over the top
	auto hull = std::make_shared<Hull>();
	hull->Old = sides;
	for (const Side& side : sides) // the old one is not to be seen any more, but for the side with the way out
	{
		const vec3 out(3240.0f, -6948.0f, -1170.0f);
		const float far = dot(side.N, out - side.Polygons[0][0]);
		if (std::abs(far) > 150.0f || !Covers(side, out - side.N * far, 150.0f))
			for (int surface : side.Surfaces) Gone[surface] = false;
	}
	const Hull& h0 = *hull;
	struct Sheet // a surface in rows and columns, bent wherever two of its faces meet at more than some 40 degrees
	{
		int Rows, Columns; // of points
		bool Round; // its last column is its first
		std::vector<vec3> P;
		std::vector<vec2> Q; // where that is on the hull, in units: its plates follow
		std::vector<float> Tone, Light;
		std::vector<std::vector<std::function<float(const vec3&)>>> Holes; // each where all of its own are negative
		int Cap = 0; // so many rows at its end look another way than the rest
		int Id(int i, int k) const { return i * Columns + k; }
		vec3 Face(int i, int k) const { const vec3 n = cross(P[Id(i + 1, k + 1)] - P[Id(i, k)], P[Id(i + 1, k)] - P[Id(i, k + 1)]); return n; }
		vec3 Normal(int i, int k, int ci, int ck) const // of the face i, k at one of its corners
		{
			const vec3 own = Unit(Face(i, k));
			vec3 sum(0.0f);
			for (int a = ci - 1; a <= ci; a++)
				for (int b = ck - 1; b <= ck; b++)
				{
					const int c = Round ? (b + Columns - 1) % (Columns - 1) : b;
					if (a < 0 || a >= Rows - 1 || c < 0 || c >= Columns - 1) continue;
					const vec3 f = Face(a, c);
					if (dot(Unit(f), own) > 0.76f) sum += f;
				}
			return length(sum) > 1e-3f ? Unit(sum) : own;
		}
	};
	// Hands it in, in pieces that are lit each on its own
	auto weld = [&](std::shared_ptr<Sheet> sheet, UTexture* skin, int rows, int columns)
	{
		Sheet& s = *sheet;
		s.Light.assign(s.P.size(), 0.0f);
		const int step = 3, wide = (s.Columns + step - 2) / step + 1, tall = (s.Rows + step - 2) / step + 1;
		std::vector<float> coarse(wide * tall);
		ParallelFor(wide * tall, [&](int q)
		{
			const int i = std::min(q / wide * step, s.Rows - 1), k = std::min(q % wide * step, s.Columns - 1), fi = std::min(i, s.Rows - 2), fk = std::min(k, s.Columns - 2);
			const vec3 n = s.Normal(fi, fk, i, k), light = terrain.Gather(s.P[s.Id(i, k)] + n * 9.0f, &n);
			coarse[q] = light.x * 0.3f + light.y * 0.6f + light.z * 0.1f;
		});
		for (int i = 0; i < s.Rows; i++)
			for (int k = 0; k < s.Columns; k++)
			{
				const int a = std::min(i / step, tall - 2), b = std::min(k / step, wide - 2);
				const float u = std::min((i - a * step) / (float)(std::min((a + 1) * step, s.Rows - 1) - a * step), 1.0f), v = std::min((k - b * step) / (float)(std::min((b + 1) * step, s.Columns - 1) - b * step), 1.0f);
				s.Light[s.Id(i, k)] = mix(mix(coarse[a * wide + b], coarse[a * wide + b + 1], v), mix(coarse[(a + 1) * wide + b], coarse[(a + 1) * wide + b + 1], v), u);
			}
		const int turn = s.Rows - 1 - s.Cap;
		for (int i0 = 0, end; i0 < s.Rows - 1; i0 = end)
		{
			end = std::min(i0 + rows, i0 < turn ? turn : s.Rows - 1);
			for (int k0 = 0; k0 < s.Columns - 1; k0 += columns)
			{
				const int i1 = end, k1 = std::min(k0 + columns, s.Columns - 1), mi = std::min((i0 + i1) / 2, s.Rows - 2), mk = std::min((k0 + k1) / 2, s.Columns - 2);
				site.Make(s.P[s.Id(mi, mk)], skin, s.Normal(mi, mk, mi, mk), false, [=](Craft& c)
				{
					const Sheet& s = *sheet;
					struct Point { vec3 P, N; vec2 Q; float Tone, Light; };
					std::unordered_map<int, std::vector<uint32_t>> made; // corners that look the same are one
					auto add = [&](const Point& p) { return c.To.Add(p.P, p.N, vec4(p.Tone, p.Light, 0.0f, -3.0f), p.Q * (1.0f / 1280.0f)); };
					for (int i = i0; i < i1; i++)
						for (int k = k0; k < k1; k++)
						{
							if (length(s.Face(i, k)) < 0.5f) continue;
							Point corners[4];
							int ids[4];
							for (int e = 0; e < 4; e++)
							{
								const int ci = i + (e == 1 || e == 2), ck = k + (e >= 2);
								ids[e] = s.Id(ci, ck);
								corners[e] = { s.P[ids[e]], s.Normal(i, k, ci, ck), s.Q[ids[e]], s.Tone[ids[e]], s.Light[ids[e]] };
							}
							bool cut = false;
							for (const auto& around : s.Holes)
							{
								if (cut) break;
								std::vector<Point> piece(corners, corners + 4);
								std::vector<std::vector<Point>> kept;
								for (const auto& hole : around)
								{
									std::vector<Point> in, out;
									for (size_t e = 0; e < piece.size(); e++)
									{
										const Point &a = piece[e], &b = piece[(e + 1) % piece.size()];
										const float da = hole(a.P), db = hole(b.P);
										(da > 0.0f ? out : in).push_back(a);
										if ((da > 0.0f) == (db > 0.0f)) continue;
										const float t = da / (da - db);
										const Point m = { mix(a.P, b.P, t), Unit(mix(a.N, b.N, t)), a.Q + (b.Q - a.Q) * t, mix(a.Tone, b.Tone, t), mix(a.Light, b.Light, t) };
										in.push_back(m);
										out.push_back(m);
									}
									if (out.size() > 2) kept.push_back(std::move(out));
									piece = std::move(in);
									if (piece.size() < 3) break;
								}
								if (piece.size() > 2)
								{
									cut = true;
									for (const auto& part : kept)
									{
										const uint32_t first = add(part[0]);
										for (size_t e = 1; e < part.size(); e++) add(part[e]);
										for (uint32_t e = 2; e < part.size(); e++) c.Both({ first, first + e - 1, first + e });
									}
								}
							}
							if (cut) continue;
							uint32_t at[4];
							for (int e = 0; e < 4; e++)
							{
								std::vector<uint32_t>& same = made[ids[e]];
								auto it = std::find_if(same.begin(), same.end(), [&](uint32_t v) { return dot(c.To.Vertices[v].Normal, corners[e].N) > 0.9995f; });
								if (it == same.end()) { same.push_back(add(corners[e])); it = same.end() - 1; }
								at[e] = *it;
							}
							c.Both({ at[0], at[1], at[2], at[0], at[2], at[3] });
						}
				});
			}
		}
	};
	auto shell = [](int rows, int columns, bool round) { auto s = std::make_shared<Sheet>(); s->Rows = rows; s->Columns = columns; s->Round = round; return s; };
	auto point = [](Sheet& s, const vec3& p, const vec2& q, float tone) { s.P.push_back(p); s.Q.push_back(q); s.Tone.push_back(tone); };
	// A body from sections: each a place, how far it reaches along x and y, and how square it is (2 = round)
	struct Slice { vec3 At, X, Y; float Square = 2.0f, Tone = 1.0f; };
	auto body = [&](const std::vector<Slice>& sections, int around, const vec2& start)
	{
		// Where it closes, its plates lie straight across it, not in rings: such a part begins with a row of its own
		std::vector<Slice> slices;
		std::vector<bool> across;
		for (size_t i = 0; i < sections.size(); i++)
		{
			auto closes = [&](size_t k) { const Slice &a = sections[k - 1], &b = sections[k]; return std::abs(length(a.X) - length(b.X)) > length(b.At - a.At); };
			const bool before = i ? closes(i) : closes(1), after = i + 1 < sections.size() ? closes(i + 1) : before;
			slices.push_back(sections[i]);
			across.push_back(before);
			if (before != after) { slices.push_back(sections[i]); across.push_back(after); }
		}
		auto s = shell((int)slices.size(), around + 1, true);
		float along = 0.0f;
		for (size_t i = 0; i < slices.size(); i++)
		{
			const Slice& l = slices[i];
			if (i) along += std::max(length(l.At - slices[i - 1].At), std::abs(length(l.X) - length(slices[i - 1].X)));
			float girth = 0.0f;
			vec3 before;
			for (int k = 0; k <= around; k++)
			{
				const float a = 6.2831853f * (k % around) / around, x = std::cos(a), y = std::sin(a), r = std::pow(std::pow(std::abs(x), l.Square) + std::pow(std::abs(y), l.Square), -1.0f / l.Square);
				const vec3 p = l.At + l.X * (x * r) + l.Y * (y * r);
				if (k) girth += length(p - before);
				before = p;
				point(*s, p, start + (across[i] ? vec2(dot(p - l.At, Unit(sections[0].X)), dot(p - l.At, Unit(sections[0].Y))) : vec2(along, girth)), l.Tone);
			}
		}
		return s;
	};

	// The rows and columns of the hull: closer where something begins or ends
	std::vector<vec2> rows; // s, how much of its size
	std::vector<float> around;
	{
		std::vector<float> at;
		for (float s = Hull::From; s <= Hull::To + 1.0f; s += 45.0f) at.push_back(s);
		auto edge = [](std::vector<float>& list, float s, float gap, float room) // two lines there, and no other near
		{
			list.erase(std::remove_if(list.begin(), list.end(), [&](float q) { return std::abs(q - s) < room; }), list.end());
			list.push_back(s - gap);
			list.push_back(s + gap);
		};
		for (float s : Hull::Hoops) { edge(at, s - Hull::HoopHalf, 2.0f, 14.0f); edge(at, s + Hull::HoopHalf, 2.0f, 14.0f); }
		for (float s : { Hull::TrenchFrom, Hull::TrenchTo, Hull::SpineFrom, Hull::VisorFrom, Hull::VisorTo }) edge(at, s, 3.0f, 14.0f);
		std::sort(at.begin(), at.end());
		rows = { vec2(Hull::From, 0.0f), vec2(Hull::From, 0.35f), vec2(Hull::From, 0.7f), vec2(Hull::From, 0.92f) };
		for (float s : at) if (s > Hull::From + 4.0f && s < Hull::To - 4.0f) rows.push_back(vec2(s, 1.0f));
		for (const vec2& r : { vec2(Hull::To, 1.0f), vec2(Hull::To + 16.0f, 0.975f), vec2(Hull::To + 18.0f, 0.93f), vec2(Hull::To - 24.0f, 0.90f), vec2(Hull::To - 24.0f, 0.90f), vec2(Hull::To - 26.0f, 0.5f), vec2(Hull::To - 26.0f, 0.0f) }) rows.push_back(r);
		for (float a = -90.0f; a < 269.0f; a += 2.25f) around.push_back(a);
		for (float a : { Hull::TrenchLow, Hull::TrenchHigh, 180.0f - Hull::TrenchLow, 180.0f - Hull::TrenchHigh, 90.0f - Hull::SpineHalf, 90.0f + Hull::SpineHalf, 90.0f - Hull::VisorHalf, 90.0f + Hull::VisorHalf }) edge(around, a, 0.12f, 0.7f);
		std::sort(around.begin(), around.end());
		around.push_back(around.front() + 360.0f);
	}
	const float degree = 0.0174532925f;
	std::shared_ptr<Sheet> skinned = shell((int)rows.size(), (int)around.size(), true);
	{
		Sheet& s = *skinned;
		s.P.resize(rows.size() * around.size());
		s.Q.resize(s.P.size());
		s.Tone.resize(s.P.size());
		ParallelFor((int)rows.size(), [&](int i)
		{
			for (size_t k = 0; k < around.size(); k++)
				s.P[s.Id(i, (int)k)] = k + 1 == around.size() ? s.P[s.Id(i, 0)] : h0.At(rows[i].x, around[k] * degree, rows[i].y);
			size_t top = 0;
			while (around[top] < 90.0f) top++;
			for (int way : { 1, -1 })
			{
				float girth = 0.0f;
				for (int k = (int)top; k >= 0 && k < (int)around.size(); k += way)
				{
					if (k != (int)top) girth += length(s.P[s.Id(i, k)] - s.P[s.Id(i, k - way)]);
					const vec3 q = h0.Of(s.P[s.Id(i, k)]);
					s.Q[s.Id(i, k)] = i + 3 >= (int)rows.size() ? vec2(q.y, q.z) : vec2(rows[i].x + (rows[i].y < 1.0f ? (1.0f - rows[i].y) * 500.0f * (i > 9 ? 1.0f : -1.0f) : 0.0f), girth * way);
				}
			}
			int part = 0;
			while (part < (int)std::size(Hull::Hoops) && rows[i].x > Hull::Hoops[part]) part++;
			static const float tones[std::size(Hull::Hoops) + 1] = { 0.92f, 1.1f, 0.98f, 1.16f, 0.9f, 1.05f, 0.96f, 1.08f, 0.86f }; // it was mended more than once
			for (size_t k = 0; k < around.size(); k++)
			{
				const vec3 p = s.P[s.Id(i, (int)k)];
				const float hot = Ramp(4300.0f, 5450.0f, rows[i].x) * 0.3f + Ramp(900.0f, 0.0f, rows[i].x) * 0.35f + 0.25f * Ramp(-0.35f, -0.9f, std::sin(around[k] * degree)); // of the way down through the air
				s.Tone[s.Id(i, (int)k)] = tones[part] * (h0.Deep(rows[i].x, around[k]) ? 0.55f : 1.0f) * (1.0f - hot * clamp(0.6f + 0.9f * NaturalRock::Noise(p * 0.004f), 0.0f, 1.0f));
			}
		});
	}
	skinned->Holes = { { [hull](const vec3& p) { return Hull::Torn(hull->Of(p)); } },
		{ [](const vec3& p) { return 0.4707f * p.x + 0.8823f * p.y + 4541.0f; }, [](const vec3& p) { return -4672.0f - 0.4707f * p.x - 0.8823f * p.y; }, [](const vec3& p) { return p.z + 1102.0f; }, [](const vec3& p) { return 5962.0f - 0.8823f * p.x + 0.4707f * p.y; } } }; // the last: the way out
	skinned->Cap = 7;
	weld(skinned, plate, 12, 16);

	std::vector<vec4> taken; // where there is something on the hull already, and how much room it needs
	auto free = [&](const vec3& p, float room) { return std::none_of(taken.begin(), taken.end(), [&](const vec4& t) { return length(p - t.xyz()) < t.w + room; }); };
	const vec3 aft = h0.Aft, right = h0.Right, over = h0.Over;
	auto place = [=, nose = h0.Nose](float s, float b, float h) { return nose + aft * s + right * b + over * h; };
	auto facing = [=](const vec3& p, const vec3& n) { Hull::Place q; q.P = p; q.N = n; q.X = Unit(cross(over, n)); q.Y = cross(n, q.X); return q; };
	const vec3 rivet(0.16f, 0.15f, 0.14f), warm(1.5f, 0.86f, 0.36f), alarm(0.75f, 0.035f, 0.012f);

	for (float hoop : Hull::Hoops) // the bolts of its frames
		for (float d = -84.0f; d < 264.0f; d += 24.0f)
		{
			const Hull::Place middle = h0.On(hoop, d + 9.0f);
			if (middle.P.z < -1120.0f) continue;
			std::vector<Hull::Place> at;
			for (float e = 0.0f; e < 24.0f; e += 3.0f)
				if (!Hull::Deep(hoop, d + e < -0.5f ? d + e + 360.0f : d + e))
					for (float s : { -21.0f, 21.0f }) at.push_back(h0.On(hoop + s, d + e));
			site.Make(middle.P, plate, middle.N, false, [=](Craft& c) { for (const Hull::Place& q : at) c.Bolt(q.P, q.N, 4.4f, rivet); });
		}

	auto pane = [&](const Hull::Place& q, float w, float h, const vec3& glow, float out) // a window; glow 0 = no light behind it
	{
		site.Make(q.P, plate, q.N, false, [=](Craft& c)
		{
			c.Metal = 0.8f;
			const float corner = std::min(w, h) * 0.5f;
			c.Frame(q.P, q.X, q.Y, w, h, corner, { vec2(out, -3.0f), vec2(out - 1.0f, 5.0f), vec2(1.5f, 7.0f), vec2(-1.5f, 5.0f), vec2(-2.0f, -1.0f) }, steel * c.R(0.7f, 1.0f), grain, 3);
			if (glow.x > 0.0f) lit(c, q.P + q.N * 3.2f, q.X, q.Y, w - 1.0f, h - 1.0f, glow * c.R(0.6f, 1.1f), glow * 0.35f);
			else
			{
				c.Metal = 0.4f;
				c.Fold(1, 1, [=](float s, float t) { return q.P + q.N * 3.2f + q.X * ((w - 1.0f) * (2.0f * s - 1.0f)) + q.Y * ((h - 1.0f) * (2.0f * t - 1.0f)); }, [&](float, float) { return c.Bare(0.8f); }, [](float, float) { return vec3(0.010f, 0.012f, 0.015f); }, 1);
			}
		});
	};
	auto clear = [&](float s, float d, float w, float h) // nothing begins or ends there
	{
		const float r = std::max(Hull::Round(s, d * degree), 300.0f), up = h / r / degree, lift = h0.Reach(s, d * degree) - h0.Reach(s, d * degree, true);
		for (float a : { -1.0f, 0.0f, 1.0f })
			for (float b : { -1.0f, 0.0f, 1.0f })
			{
				const float s1 = s + a * w, d1 = d + b * up;
				if (s1 < 40.0f || s1 > Hull::To - 30.0f || std::abs(h0.Reach(s1, d1 * degree) - h0.Reach(s1, d1 * degree, true) - lift) > 1.0f || Hull::Torn(vec3(s1, std::cos(d1 * degree) * r, std::sin(d1 * degree) * r)) < 45.0f) return false;
			}
		return true;
	};

	// Its name, in letters of metal
	for (float side : { 1.0f, -1.0f })
	{
		const Hull::Place q = h0.On(2841.0f, side > 0.0f ? -16.3f : 196.3f);
		const vec3 at = q.P + q.N * 5.0f, x = q.X * side, y = q.Y * side, n = q.N, low = y * -1.0f;
		for (float d : { -200.0f, -70.0f, 70.0f, 200.0f }) taken.push_back(vec4(at + x * d, 90.0f));
		site.Make(at, plate, n, false, [=](Craft& c)
		{
			c.Metal = 0.15f;
			plating(c, at, x, y, 262.0f, 70.0f, 7.0f, 0.0f, dark * 0.45f);
			c.Metal = 0.8f;
			c.Frame(at, x, y, 262.0f, 70.0f, 10.0f, { vec2(22.0f, -16.0f), vec2(19.0f, 9.0f), vec2(11.0f, 13.0f), vec2(1.0f, 12.0f), vec2(-2.0f, 6.0f) }, steel, grain, 3);
			c.Metal = 0.0f;
			// Each letter: strokes between points of a grid 4 wide and 6 high, as pairs of digits
			static const std::map<char, const char*> strokes = { { 'V', "0026 2640" }, { 'O', "0040 4046 4606 0600" }, { 'R', "0600 0040 4043 4303 1346" }, { 'T', "0040 2026" }, { 'E', "4000 0006 0646 0333" }, { 'X', "0046 4006" }, { 'I', "2026" }, { 'K', "0006 4003 1346" }, { 'S', "4000 0003 0343 4346 4606" }, { 'N', "0600 0046 4640" }, { 'C', "4000 0006 0646" }, { '1', "2026 1120" }, { '4', "0003 0343 4046" }, { '-', "0333" }, { '8', "0040 4046 4606 0600 0343" }, { '5', "4000 0003 0343 4346 4606" }, { 'L', "0006 0646" } };
			int row = 0;
			for (const char* text : { "VORTEX RIKERS", "NC114-85EKLS" })
			{
				const float pitch = 36.5f, wide = 25.0f, tall = 37.0f, left = -0.5f * (pitch * std::char_traits<char>::length(text) - (pitch - wide)), top = row++ ? 12.0f : -48.0f;
				for (size_t i = 0; text[i]; i++)
				{
					const auto letter = strokes.find(text[i]);
					if (letter == strokes.end()) continue;
					auto dot2 = [&](const char* d) { return at + n * 9.0f - x * (left + pitch * i + wide * (d[0] - '0') / 4.0f) + low * (top + tall * (d[1] - '0') / 6.0f); };
					for (const char* s = letter->second; ; s += 5)
					{
						const vec3 a = dot2(s), b = dot2(s + 2), over = Unit(b - a) * 1.7f;
						c.Turn({ vec4(a - over * 1.5f, 0.6f), vec4(a - over, 2.1f), vec4(a, 2.8f), vec4(b, 2.8f), vec4(b + over, 2.1f), vec4(b + over * 1.5f, 0.6f) }, 8, Plain, vec3(0.40f, 0.29f, 0.075f));
						if (!s[4]) break;
					}
				}
			}
		});
	}

	// Windows: a row in the trench along each side, portholes above and below it, and those of its bridge around the nose
	for (float side : { 0.0f, 180.0f })
	{
		auto turned = [=](float d) { return side > 0.0f ? 180.0f - d : d; };
		for (float s = Hull::TrenchFrom + 60.0f; s < Hull::TrenchTo - 50.0f; s += 84.0f)
		{
			uint32_t chance = (uint32_t)(s / 420.0f) * 7919u + (side > 0.0f ? 77u : 5u);
			const bool alive = Random(chance) < 0.45f;
			if (std::any_of(std::begin(Hull::Hoops), std::end(Hull::Hoops), [&](float hoop) { return std::abs(s - hoop) < 72.0f; })) continue;
			const Hull::Place q = h0.On(s, turned(0.5f * (Hull::TrenchLow + Hull::TrenchHigh)));
			pane(q, 30.0f, 20.0f, site.R() < (alive ? 0.7f : 0.06f) ? warm : vec3(0.0f), 8.0f);
		}
		for (float d : { -9.5f, 14.0f, 22.5f })
			for (float s = 1060.0f + d; s < 4550.0f; s += 106.0f)
			{
				uint32_t chance = (uint32_t)(s / 530.0f) * 104729u + (uint32_t)(d + 100.0f) * 31u + (side > 0.0f ? 77u : 5u);
				const bool alive = Random(chance) < 0.35f, blind = Random(chance) < 0.3f;
				if (blind || !clear(s, turned(d), 40.0f, 32.0f)) continue;
				const Hull::Place q = h0.On(s, turned(d));
				if (!free(q.P, 30.0f)) continue;
				taken.push_back(vec4(q.P, 34.0f));
				pane(q, 17.0f, 17.0f, site.R() < (alive ? 0.65f : 0.05f) ? warm : vec3(0.0f), 7.0f);
			}
	}
	for (int k = 0; k < 12; k++)
	{
		const float d = 90.0f + (k - 5.5f) * 8.0f, s = 0.5f * (Hull::VisorFrom + Hull::VisorTo);
		const Hull::Place q = h0.On(s, d);
		const float half = length(h0.At(s, (d + 4.0f) * degree) - h0.At(s, (d - 4.0f) * degree)) * 0.5f - 6.0f;
		pane(q, 50.0f, half, k == 2 || k == 3 || k == 8 ? alarm : vec3(0.0f), 8.0f);
	}

	// Lines that run along it
	for (const vec4& line : { vec4(34.0f, 7.0f, 1300.0f, 5000.0f), vec4(36.0f, 4.5f, 1300.0f, 4500.0f), vec4(146.0f, 7.0f, 1300.0f, 5000.0f), vec4(148.5f, 4.5f, 1900.0f, 5000.0f), vec4(66.0f, 9.0f, 2050.0f, 5250.0f), vec4(114.0f, 9.0f, 1550.0f, 5250.0f), vec4(-5.0f, 5.0f, 1520.0f, 3750.0f), vec4(185.0f, 5.0f, 1520.0f, 4400.0f), vec4(-62.0f, 9.0f, 2600.0f, 5200.0f), vec4(-118.0f, 9.0f, 2600.0f, 5200.0f) })
		for (float s = line.z; s < line.w; s += 320.0f)
		{
			const float to = std::min(s + 320.0f, line.w);
			std::vector<vec4> path;
			for (int k = 0; k <= 10; k++)
			{
				const Hull::Place q = h0.On(mix(s, to, k / 10.0f), line.x, line.y * 0.9f);
				path.push_back(vec4(q.P, line.y));
				taken.push_back(vec4(q.P, line.y + 14.0f));
			}
			const Hull::Place q = h0.On((s + to) * 0.5f, line.x), clamps[2] = { h0.On(s + 70.0f, line.x), h0.On(to - 90.0f, line.x) };
			site.Make(q.P, plate, q.N, false, [=](Craft& c)
			{
				c.Metal = 0.8f;
				c.Turn(path, 9, tube, line.y > 8.0f ? steel * 0.8f : line.y > 6.0f ? vec3(2.2f, 1.35f, 0.9f) : dark);
				for (const Hull::Place& k : clamps)
				{
					const float r = line.y + 3.0f;
					c.Extrude(k.P - k.X * 7.0f, k.P + k.X * 7.0f, section({ vec2(-r - 9.0f, -1.0f), vec2(-r - 9.0f, 3.0f), vec2(-r, 3.0f), vec2(-r * 0.7f, line.y * 1.6f + 3.0f), vec2(r * 0.7f, line.y * 1.6f + 3.0f), vec2(r, 3.0f), vec2(r + 9.0f, 3.0f), vec2(r + 9.0f, -1.0f) }, k.Y, k.N), dark, grain);
				}
			});
		}

	// Where its side was torn open: ribs, decks and what ran between them
	{
		auto deep = [&](float s, float d, float in) { const Hull::Place q = h0.On(s, d); Hull::Place p = q; p.P = place(s, 0.0f, 0.0f) + h0.Way(d * degree) * (h0.Reach(s, d * degree, true) - in); return p; };
		const Hull::Place heart = h0.On(Hull::TornAt, -9.5f);
		taken.push_back(vec4(heart.P, 210.0f));
		for (int k = -4; k <= 4; k++)
		{
			const float s = Hull::TornAt + k * 88.0f + site.R(-9.0f, 9.0f), snapped = k == 1 ? 0.55f : k == -2 ? 0.35f : 2.0f;
			std::vector<Hull::Place> rib;
			for (int i = 0; i <= 10; i++) rib.push_back(deep(s, mix(-24.0f, 4.0f, i / 10.0f), 22.0f));
			site.Make(deep(s, -9.5f, 0.0f).P, plate, heart.N, false, [=](Craft& c)
			{
				c.Metal = 0.6f;
				for (int i = 0; i < 10; i++)
				{
					if (std::abs(i / 10.0f - snapped) < 0.12f) continue;
					auto bent = [&](int j) { const float past = snapped < 1.0f ? std::max(1.0f - std::abs(j / 10.0f - snapped) / 0.4f, 0.0f) : 0.0f; return rib[j].P + (rib[j].N * 34.0f + rib[j].X * (k > 0 ? 26.0f : -22.0f)) * (past * past); };
					c.Extrude(bent(i), bent(i + 1), section({ vec2(-15.0f, -4.0f), vec2(-15.0f, 0.0f), vec2(15.0f, 0.0f), vec2(15.0f, -4.0f), vec2(3.0f, -5.0f), vec2(3.0f, -34.0f), vec2(-3.0f, -34.0f), vec2(-3.0f, -5.0f), vec2(-15.0f, -4.0f) }, rib[i].X, rib[i].N), steel * 0.75f, grain);
				}
			});
		}
		for (float d : { -20.0f, -15.5f, -11.0f, -6.5f, -2.0f })
		{
			std::vector<Hull::Place> line;
			for (int i = 0; i <= 6; i++) line.push_back(deep(mix(Hull::TornAt - 400.0f, Hull::TornAt + 400.0f, i / 6.0f), d, 30.0f));
			const bool deck = d == -15.5f || d == -6.5f;
			site.Make(line[3].P, plate, heart.N, false, [=](Craft& c)
			{
				c.Metal = 0.5f;
				if (deck) // the edge of a floor
					for (int i = 0; i < 6; i++)
						c.Extrude(line[i].P, line[i + 1].P, { { line[i].Y * 5.0f - line[i].N * 70.0f, line[i].Y }, { line[i].Y * 5.0f, line[i].Y }, { line[i].Y * 4.9f, line[i].N }, { line[i].Y * -5.0f, line[i].N }, { line[i].Y * -5.1f, line[i].Y * -1.0f }, { line[i].Y * -5.0f - line[i].N * 70.0f, line[i].Y * -1.0f } }, steel * 0.8f, grain);
				else
				{
					std::vector<vec4> pipe;
					for (const Hull::Place& q : line) pipe.push_back(vec4(q.P - q.N * 14.0f, 6.5f));
					c.Turn(pipe, 9, tube, d < -12.0f ? vec3(2.4f, 1.3f, 0.8f) : dark);
				}
			});
		}
		// Dark behind it; a lamp or two still have power
		auto back = shell(7, 13, false);
		for (int i = 0; i < 7; i++)
			for (int k = 0; k < 13; k++) point(*back, deep(Hull::TornAt - 430.0f + 143.0f * i, -26.0f + 2.6f * k, 78.0f).P, vec2(143.0f * i, 52.0f * k), 0.16f);
		weld(back, plate, 6, 12);
		for (int k = 0; k < 4; k++)
		{
			const Hull::Place q = deep(Hull::TornAt - 190.0f + 128.0f * k, k % 2 ? -13.0f : -4.2f, 70.0f);
			site.Make(q.P + q.N * 20.0f, plate, q.N, false, [=](Craft& c) { c.Metal = 0.7f; c.Frame(q.P, q.X, q.Y, 20.0f, 6.0f, 2.0f, { vec2(5.0f, -1.0f), vec2(4.0f, 6.0f), vec2(-1.0f, 6.0f), vec2(-1.0f, 1.0f) }, dark, grain, 1); lit(c, q.P + q.N * 2.0f, q.X, q.Y, 19.0f, 5.0f, k == 1 ? warm : alarm * (k == 3 ? 0.2f : 1.0f), alarm * 0.2f); });
		}
		site.Make(heart.P, plate, heart.N, false, [=, h = hull](Craft& c)
		{
			for (int k = 0; k < 40; k++) // its rim, bent outwards
			{
				const float a = (k + c.R(-0.3f, 0.3f)) * 0.15707963f, edge = Hull::TornEdge(a), s = Hull::TornAt + std::cos(a) * edge * Hull::TornLong, up = Hull::TornHigh + std::sin(a) * edge * Hull::TornTall, d = std::atan2(up, 1200.0f) / degree;
				const Hull::Place q = h->On(s, d);
				const vec3 out = Unit(q.X * -std::cos(a) + q.Y * std::sin(a)), way = cross(q.N, out), o = q.P - out * 3.0f;
				const float wide = c.R(26.0f, 58.0f), reach = c.R(12.0f, 52.0f), curl = c.R(0.5f, 1.7f), cut = c.R(-0.5f, 0.5f), lean = c.R(-9.0f, 9.0f);
				c.Metal = 0.7f;
				c.Fold(6, 6, [=](float s, float t) { const float ragged = reach * (1.0f + cut * (2.0f * t - 1.0f) + 0.35f * NaturalRock::Noise(vec3(t * 5.0f, (float)k, 3.0f))), turn = s * curl; return o + way * ((t - 0.5f) * wide * (1.0f - 0.45f * s) + lean * s) + q.N * (ragged * std::sin(turn) / curl) + out * (ragged * (1.0f - std::cos(turn)) / curl); }, [=](float s, float t) { return vec2(0.6f + t * wide * grain, 0.35f + s * reach * grain); }, [&](float s, float) { return steel * (0.85f - 0.4f * s); }, 3);
				if (k % 4 == 1) c.Cable(o - q.N * 26.0f, o - q.N * c.R(-10.0f, 16.0f) - out * c.R(20.0f, 60.0f) - Up * c.R(30.0f, 110.0f), 14.0f, c.R(1.6f, 3.2f), k % 8 == 1 ? vec3(0.15f, 0.03f, 0.02f) : vec3(0.014f));
			}
		});
	}

	// Its tower, a step back from the bridge
	{
		std::vector<Slice> slices;
		for (const vec4& l : { vec4(660.0f, 370.0f, 235.0f, 0.0f), vec4(800.0f, 335.0f, 215.0f, 12.0f), vec4(806.0f, 318.0f, 198.0f, 13.0f), vec4(880.0f, 296.0f, 184.0f, 22.0f), vec4(884.0f, 282.0f, 172.0f, 24.0f), vec4(948.0f, 262.0f, 160.0f, 34.0f), vec4(951.0f, 288.0f, 182.0f, 34.0f), vec4(984.0f, 286.0f, 181.0f, 36.0f), vec4(996.0f, 268.0f, 166.0f, 36.0f), vec4(998.0f, 225.0f, 120.0f, 36.0f), vec4(1040.0f, 170.0f, 84.0f, 70.0f), vec4(1046.0f, 150.0f, 70.0f, 72.0f), vec4(1046.0f, 1.0f, 1.0f, 72.0f) })
			slices.push_back({ place(2330.0f + l.w, 0.0f, l.x), aft * l.y, right * l.z, 7.0f, l.x > 881.0f && l.x < 950.0f ? 0.5f : 1.0f });
		auto tower = body(slices, 64, vec2(700.0f, 300.0f));
		weld(tower, plate, 12, 16);
		for (float s = 1960.0f; s <= 2720.0f; s += 95.0f)
			for (float b : { -180.0f, 0.0f, 180.0f }) taken.push_back(vec4(place(s, b, 700.0f), 90.0f));
		for (float b : { -1.0f, 1.0f })
			for (int k = 0; k < 7; k++)
				pane(facing(place(2359.0f + (k - 3) * 70.0f, b * 167.0f, 916.0f), Unit(right * b + over * 0.19f)), 25.0f, 23.0f, k == 2 || (k == 5 && b > 0.0f) ? warm : vec3(0.0f), 6.0f);
		for (int k = 0; k < 4; k++)
			pane(facing(place(2359.0f - 273.0f, (k - 1.5f) * 74.0f, 916.0f), Unit(aft * -1.0f + over * 0.31f)), 27.0f, 23.0f, k == 1 ? alarm : vec3(0.0f), 6.0f);
		site.Make(place(2400.0f, 0.0f, 1080.0f), plate, over, false, [=](Craft& c) // its mast, with what listened and looked out
		{
			c.Metal = 0.8f;
			const vec3 foot = place(2420.0f, 0.0f, 1040.0f), top = place(2470.0f, 24.0f, 1330.0f);
			c.Turn({ vec4(foot, 26.0f), vec4(foot + over * 14.0f, 25.0f), vec4(foot + over * 16.0f, 13.0f), vec4(mix(foot, top, 0.5f), 10.0f), vec4(mix(foot, top, 0.51f), 14.0f), vec4(mix(foot, top, 0.55f), 14.0f), vec4(mix(foot, top, 0.56f), 7.0f), vec4(top, 4.0f), vec4(top + over * 60.0f, 1.2f) }, 14, tube, steel);
			for (float b : { -1.0f, 1.0f }) c.Turn({ vec4(place(2330.0f, b * 70.0f, 1040.0f), 4.5f), vec4(mix(foot, top, 0.5f), 4.0f) }, 8, tube, dark);
			const vec3 o = mix(foot, top, 0.8f), w = Unit(right + aft * 0.4f + over * 0.12f);
			c.Extrude(o - w * 105.0f, o + w * 105.0f, section({ vec2(-7.0f, -13.0f), vec2(-7.0f, 13.0f), vec2(7.0f, 13.0f), vec2(7.0f, -13.0f), vec2(-7.0f, -13.0f) }, Unit(cross(w, over)), over), steel * 1.1f, grain);
			const vec3 dish = place(2300.0f, 60.0f, 1070.0f), look = Unit(over + right * 0.9f - aft * 0.5f);
			c.Turn({ vec4(dish - over * 32.0f, 8.0f), vec4(dish, 8.0f) }, 10, tube, dark);
			c.Turn({ vec4(dish, 6.0f), vec4(dish + look * 8.0f, 30.0f), vec4(dish + look * 24.0f, 54.0f), vec4(dish + look * 44.0f, 70.0f), vec4(dish + look * 46.0f, 71.0f), vec4(dish + look * 26.0f, 52.0f), vec4(dish + look * 13.0f, 28.0f), vec4(dish + look * 10.0f, 0.5f) }, 24, vec4(0.0f, 1.0f, 0.0f, 1.0f / 330.0f), steel * 1.1f);
			c.Turn({ vec4(dish + look * 8.0f, 2.2f), vec4(dish + look * 58.0f, 1.6f), vec4(dish + look * 59.0f, 5.0f), vec4(dish + look * 66.0f, 4.0f), vec4(dish + look * 67.0f, 0.3f) }, 8, tube, dark);
		});
	}
	// Pipes on its back
	for (float b : { -46.0f, -16.0f, 22.0f })
		for (float s = 2740.0f; s < 4500.0f; s += 290.0f)
		{
			std::vector<vec4> path;
			for (int k = 0; k <= 8; k++) { const float at = s + 290.0f * k / 8.0f; path.push_back(vec4(place(at, b, h0.Reach(at, 1.5707963f) + 9.0f), b == 22.0f ? 17.0f : 9.0f)); }
			taken.push_back(vec4(path[4].xyz(), 150.0f));
			site.Make(path[4].xyz() + over * 20.0f, plate, over, false, [=](Craft& c)
			{
				c.Metal = 0.8f;
				c.Turn(path, 12, tube, b == 22.0f ? steel : b < -30.0f ? vec3(2.2f, 1.3f, 0.85f) : dark);
				for (int k : { 1, 5 }) { const vec4 p = path[k]; c.Turn({ vec4(p.xyz(), p.w), vec4(p.xyz() + aft * 0.5f, p.w + 5.0f), vec4(p.xyz() + aft * 13.0f, p.w + 5.0f), vec4(p.xyz() + aft * 13.5f, p.w) }, 12, tube, dark); }
			});
		}

	auto honey = [&](const vec3& at, const vec3& n, float size, float ember) // cells with what is left of a fire in them
	{
		const vec3 x = Unit(cross(Up, n)), y = cross(n, x);
		const float r = 30.0f, wide = r * 1.7320508f;
		for (int j = -9; j <= 9; j++)
			for (int i = -9; i <= 9; i++)
			{
				const vec3 o = at + x * (wide * (i + 0.5f * (j & 1))) + y * (1.5f * r * j);
				if (length(o - at) > size - r * 0.7f) continue;
				site.Make(o + n * 30.0f, plate, n, false, [=](Craft& c)
				{
					auto out = [&](float k) { return x * std::sin(k * 1.0471976f) + y * std::cos(k * 1.0471976f); };
					const float tone = c.R(0.7f, 1.1f), deep = 34.0f, in = r - 5.0f;
					c.Metal = 0.7f;
					for (int k = 0; k < 6; k++)
					{
						const vec3 a = out((float)k), b = out(k + 1.0f), face = Unit(a + b) * -1.0f;
						auto quad = [&](const vec3& p, const vec3& q, const vec3& s, const vec3& t, const vec3& nn, const vec3& low, const vec3& high)
						{
							const uint32_t f = c.To.Add(p, nn, vec4(low, -c.Metal), vec2(0.2f * k, 0.0f));
							c.To.Add(q, nn, vec4(low, -c.Metal), vec2(0.2f * k + 0.1f, 0.0f));
							c.To.Add(s, nn, vec4(high, -c.Metal), vec2(0.2f * k, 0.09f));
							c.To.Add(t, nn, vec4(high, -c.Metal), vec2(0.2f * k + 0.1f, 0.09f));
							c.Both({ f, f + 1, f + 2, f + 1, f + 3, f + 2 });
						};
						quad(o + a * in + n, o + b * in + n, o + a * in + n * deep, o + b * in + n * deep, face, vec3(0.10f), steel * (0.8f * tone));
						quad(o + a * in + n * deep, o + b * in + n * deep, o + a * (r + 0.5f) + n * deep, o + b * (r + 0.5f) + n * deep, n, steel * (1.3f * tone), steel * (1.2f * tone));
					}
					const float hot = ember * std::pow(std::max(c.R(-0.6f, 1.0f), 0.0f), 1.5f);
					const uint32_t first = c.To.Add(o + n * 1.5f, n, vec4(vec3(0.62f, 0.075f, 0.014f) * hot + vec3(0.004f), -2.0f), c.Bare(0.9f));
					for (int k = 0; k <= 6; k++)
					{
						c.To.Add(o + n * 1.5f + out((float)k) * r, n, vec4(vec3(0.10f, 0.008f, 0.002f) * hot + vec3(0.003f), -2.0f), c.Bare(0.9f));
						if (k) c.Both({ first, first + (uint32_t)k, first + (uint32_t)k + 1 });
					}
				});
			}
	};
	auto tubeOf = [=](const std::vector<vec3>& steps, float b, float h) // s, radius, tone
	{
		std::vector<Slice> slices;
		for (const vec3& l : steps) slices.push_back({ place(l.x, b, h), right * l.y, over * l.y, 2.0f, l.z });
		return slices;
	};
	// Its engines
	for (const vec3& e : { vec3(-600.0f, 5.0f, 205.0f), vec3(0.0f, 10.0f, 285.0f), vec3(600.0f, 5.0f, 205.0f) })
	{
		const float r = e.z, z = Hull::To - 26.0f, l = r * 1.25f;
		std::vector<vec3> steps = { { z, r * 0.70f, 0.8f }, { z + 40.0f, r * 0.70f, 0.8f }, { z + 42.0f, r * 0.58f, 0.7f }, { z + 66.0f, r * 0.58f, 0.7f } };
		for (int k = 0; k <= 7; k++) // a bell, held by rings
		{
			const float t = k / 7.0f, at = z + 66.0f + l * t, wide = r * (0.60f + 0.40f * std::pow(t, 0.75f));
			steps.push_back({ at, wide, 0.95f - 0.35f * t });
			if (k % 2 == 1 && k < 7) for (const vec2& d : { vec2(1.0f, 9.0f), vec2(12.0f, 9.0f), vec2(13.0f, 1.0f) }) steps.push_back({ at + d.x, wide + d.y, 0.8f });
		}
		for (const vec3& s : { vec3(z + 72.0f + l, r * 1.015f, 0.55f), vec3(z + 72.0f + l, r * 0.975f, 0.5f), vec3(z + 60.0f + l, r * 0.955f, 0.4f), vec3(z + 66.0f + l * 0.6f, r * 0.83f, 0.33f), vec3(z + 66.0f + l * 0.25f, r * 0.68f, 0.28f), vec3(z + 50.0f, r * 0.52f, 0.22f), vec3(z + 48.0f, 1.0f, 0.2f) }) steps.push_back(s);
		auto bell = body(tubeOf(steps, e.x, e.y), 72, vec2(0.0f));
		if (e.x < 0.0f) bell->Holes = { { [=, h = hull](const vec3& p) { const vec3 q = h->Of(p); const float way = std::atan2(q.z - e.y, q.y - e.x); return std::max(z + l * (0.45f + 0.2f * std::sin(way * 3.0f)) - q.x, (std::abs(way + 1.9f) - 0.75f - 0.2f * NaturalRock::Noise(p * 0.02f)) * r); } } }; // a piece of it is gone
		weld(bell, plate, 14, 18);
		honey(place(z + 50.0f, e.x, e.y), aft, r * 0.55f, e.x > 0.0f ? 0.25f : e.x < 0.0f ? 0.0f : 1.0f);
		for (int k = 0; k < 6; k++) // what fed it
		{
			const float a = k * 1.0471976f + 0.3f;
			const vec3 o = right * std::cos(a) + over * std::sin(a), foot = place(z - 4.0f, e.x, e.y) + o * (r * 0.98f), top = place(z + 66.0f + l * 0.14f, e.x, e.y) + o * (r * 0.72f);
			site.Make(foot + o * 12.0f, plate, o, false, [=](Craft& c) { c.Metal = 0.8f; c.Turn({ vec4(foot, 11.0f), vec4(foot + aft * 12.0f, 11.0f), vec4(foot + aft * 13.0f, 6.0f), vec4(foot + aft * 42.0f + o * 6.0f, 6.0f), vec4(top + o * 20.0f, 6.0f), vec4(top, 6.0f) }, 9, tube, k % 2 ? steel : vec3(2.2f, 1.3f, 0.85f)); });
		}
	}

	// On the right one of its two outer engines, on its arm; the left one is gone
	{
		const float b = 1640.0f, h = 165.0f;
		std::vector<vec3> steps = { { 3452.0f, 1.0f, 0.2f }, { 3450.0f, 168.0f, 0.22f }, { 3300.0f, 192.0f, 0.4f }, { 3262.0f, 207.0f, 0.7f }, { 3250.0f, 222.0f, 1.0f }, { 3258.0f, 238.0f, 1.1f }, { 3300.0f, 253.0f, 1.0f }, { 3400.0f, 268.0f, 1.0f }, { 3480.0f, 274.0f, 1.0f }, { 3482.0f, 286.0f, 0.8f }, { 3520.0f, 286.0f, 0.8f }, { 3522.0f, 275.0f, 1.12f }, { 3650.0f, 281.0f, 1.12f }, { 3800.0f, 283.0f, 1.12f }, { 3950.0f, 282.0f, 1.12f }, { 4100.0f, 278.0f, 1.12f }, { 4250.0f, 272.0f, 1.12f }, { 4252.0f, 284.0f, 0.8f }, { 4290.0f, 283.0f, 0.8f }, { 4292.0f, 269.0f, 0.95f }, { 4420.0f, 258.0f, 0.95f }, { 4560.0f, 238.0f, 0.85f }, { 4680.0f, 214.0f, 0.75f }, { 4684.0f, 190.0f, 0.6f }, { 4730.0f, 186.0f, 0.6f }, { 4734.0f, 172.0f, 0.6f }, { 4900.0f, 214.0f, 0.5f }, { 4906.0f, 206.0f, 0.4f }, { 4760.0f, 150.0f, 0.3f }, { 4720.0f, 120.0f, 0.2f }, { 4718.0f, 1.0f, 0.2f } };
		auto outer = body(tubeOf(steps, b, h), 80, vec2(0.0f, 60.0f));
		auto open = [=, o = hull](const vec3& p) { const vec3 q = o->Of(p); const float way = std::atan2(q.z - h, q.y - b); return std::max(std::max(std::abs(q.x - 3890.0f) - 185.0f - 30.0f * NaturalRock::Noise(p * 0.017f), (std::abs(way + 0.85f) - 0.72f - 0.10f * NaturalRock::Noise(p * 0.023f)) * 280.0f), 230.0f - length(vec2(q.y - b, q.z - h))); };
		outer->Holes = { { open } }; // its cover is off there: one sees what it is made of
		weld(outer, plate, 10, 20);
		auto core = body(tubeOf({ { 3560.0f, 150.0f, 0.5f }, { 3640.0f, 205.0f, 0.55f }, { 3700.0f, 205.0f, 0.5f }, { 3702.0f, 190.0f, 0.5f }, { 3790.0f, 188.0f, 0.5f }, { 3792.0f, 208.0f, 0.6f }, { 3850.0f, 208.0f, 0.6f }, { 3852.0f, 184.0f, 0.45f }, { 3960.0f, 180.0f, 0.45f }, { 3962.0f, 200.0f, 0.6f }, { 4010.0f, 200.0f, 0.6f }, { 4012.0f, 170.0f, 0.45f }, { 4220.0f, 150.0f, 0.4f } }, b, h), 48, vec2(0.0f));
		weld(core, plate, 12, 24);
		for (int k = 0; k < 9; k++)
		{
			const float a = -1.6f + 0.19f * k;
			const vec3 o = right * std::cos(a) + over * std::sin(a), from = place(3690.0f + 14.0f * (k % 3), b, h) + o * 216.0f, to = place(4080.0f - 25.0f * (k % 4), b, h) + o * 214.0f;
			site.Make(mix(from, to, 0.5f) + o * 60.0f, plate, o, false, [=](Craft& c) { c.Metal = 0.8f; c.Turn({ vec4(from - o * 26.0f, 5.0f), vec4(from, 5.0f), vec4(mix(from, to, 0.4f) + o * c.R(2.0f, 12.0f), 5.0f), vec4(to, 5.0f), vec4(to - o * 40.0f, 5.0f) }, 8, tube, k % 3 == 0 ? vec3(2.6f, 1.3f, 0.75f) : k % 3 == 1 ? dark : steel); if (k % 3 == 2) c.Cable(from, to - o * 10.0f + aft * 40.0f, 60.0f + 14.0f * k, 2.6f, vec3(0.014f)); });
		}
		honey(place(3449.0f, b, h), aft * -1.0f, 170.0f, 0.0f);
		honey(place(4722.0f, b, h), aft, 118.0f, 0.12f);
		for (float side : { 1.0f, -1.0f }) // the arms; Y and X so that they face outwards
		{
			std::vector<Slice> slices;
			for (int k = 0; k <= 8; k++)
			{
				const float t = k / 8.0f, out = mix(1080.0f, side > 0.0f ? 1420.0f : 1520.0f, t), flare = 1.0f + 0.5f * std::pow(std::abs(2.0f * t - 1.0f), 3.0f);
				const vec3 up = over * (44.0f * flare), chord = aft * (mix(430.0f, 330.0f, t) * (0.9f + 0.1f * flare));
				slices.push_back({ place(4000.0f - 60.0f * t, side * out, mix(118.0f, 150.0f, t)), side > 0.0f ? up : chord, side > 0.0f ? chord : up, 2.6f, 1.0f });
			}
			auto arm = body(slices, 40, vec2(0.0f, 100.0f));
			if (side < 0.0f) arm->Holes = { { [=, o = hull](const vec3& p) { const vec3 q = o->Of(p); return q.y + 1400.0f + 60.0f * NaturalRock::Noise(p * 0.012f) + 26.0f * NaturalRock::Noise(p * 0.05f); } } };
			weld(arm, plate, 8, 20);
			for (float s : { 3700.0f, 3900.0f, 4100.0f, 4300.0f }) taken.push_back(vec4(place(s, side * 1230.0f, 125.0f), 130.0f));
		}
		site.Make(place(3950.0f, -1420.0f, 150.0f), plate, right * -1.0f, false, [=](Craft& c) // the stump of the other
		{
			for (int k = 0; k < 12; k++)
			{
				const vec3 a = place(c.R(3660.0f, 4260.0f), -1330.0f, 145.0f + c.R(-22.0f, 22.0f)), b = a - right * c.R(60.0f, 170.0f) + aft * c.R(-30.0f, 30.0f) - Up * c.R(0.0f, 50.0f);
				if (k < 5) { c.Metal = 0.8f; c.Turn({ vec4(a, 9.0f), vec4(mix(a, b, 0.6f), 9.0f), vec4(b, 8.0f) }, 9, tube, k % 2 ? steel : vec3(2.2f, 1.3f, 0.85f)); }
				else { c.Metal = 0.0f; c.Cable(a, b - Up * c.R(20.0f, 120.0f), 16.0f, c.R(2.0f, 4.0f), k % 3 ? vec3(0.014f) : vec3(0.15f, 0.03f, 0.02f)); }
			}
		});
	}

	// Its fin, broken off half way, and the two planes beside it
	{
		std::vector<Slice> slices;
		for (int k = 0; k <= 10; k++) { const float t = k / 10.0f; slices.push_back({ place(mix(4740.0f, 5120.0f, t), 0.0f, mix(470.0f, 1230.0f, t)), aft * mix(450.0f, 250.0f, t), right * mix(52.0f, 26.0f, t), 2.3f, 1.0f }); }
		auto fin = body(slices, 44, vec2(300.0f, 0.0f));
		fin->Holes = { { [=, o = hull](const vec3& p) { const vec3 q = o->Of(p); return 1010.0f + 0.34f * (q.x - 4900.0f) + 70.0f * NaturalRock::Noise(vec3(q.x * 0.011f, 4.0f, 2.0f)) + 34.0f * NaturalRock::Noise(vec3(q.x * 0.04f, 1.0f, 7.0f)) - q.z; } } };
		weld(fin, plate, 10, 22);
		site.Make(place(4960.0f, 0.0f, 1010.0f), plate, over, false, [=](Craft& c) // the spars that stand out of it
		{
			c.Metal = 0.7f;
			for (int k = 0; k < 5; k++)
			{
				const float s = 4700.0f + 125.0f * k;
				const vec3 a = place(s, 0.0f, 800.0f), b = place(s + 90.0f + c.R(-20.0f, 60.0f), c.R(-50.0f, 50.0f), 1010.0f + 0.34f * (s - 4860.0f) + c.R(30.0f, 170.0f)), m = mix(a, b, 0.6f) - right * (b - a).x * 0.02f;
				for (const auto& part : { std::make_pair(a, m), std::make_pair(m, b) })
					c.Extrude(part.first, part.second, section({ vec2(-13.0f, -9.0f), vec2(-13.0f, 9.0f), vec2(13.0f, 9.0f), vec2(13.0f, -9.0f), vec2(-13.0f, -9.0f) }, aft, right), steel * 0.8f, grain, 2.0f);
			}
		});
		for (float side : { 1.0f, -1.0f })
		{
			std::vector<Slice> wing;
			for (int k = 0; k <= 8; k++)
			{
				const float t = k / 8.0f;
				const vec3 up = over * mix(46.0f, 16.0f, t), chord = aft * mix(330.0f, 150.0f, t);
				wing.push_back({ place(mix(4900.0f, 5240.0f, t), side * mix(860.0f, 1560.0f, t), mix(-20.0f, 60.0f, t)), side > 0.0f ? up : chord, side > 0.0f ? chord : up, 2.3f, 1.0f });
			}
			wing.push_back({ wing.back().At + right * (side * 6.0f), wing.back().X * 0.4f, wing.back().Y * 0.6f, 2.3f, 0.8f });
			wing.push_back({ wing.back().At, wing.back().X * 0.02f, wing.back().Y * 0.02f, 2.3f, 0.8f });
			auto plane = body(wing, 40, vec2(900.0f, 0.0f));
			if (side < 0.0f) plane->Holes = { { [=, o = hull](const vec3& p) { const vec3 q = o->Of(p); return q.y + 1290.0f + 80.0f * NaturalRock::Noise(p * 0.013f) + 0.3f * (q.x - 5000.0f); } } };
			weld(plane, plate, 10, 20);
			for (float s : { 4700.0f, 4850.0f, 5000.0f, 5150.0f }) taken.push_back(vec4(place(s, side * 1010.0f, -10.0f), 100.0f));
		}
	}

	// What stood on its back
	for (int kind = 0, tries = 0; kind < 6 && tries < 300; tries++)
	{
		const float s = site.R(900.0f, 5000.0f), d = site.R(52.0f, 128.0f), room = kind < 2 ? 75.0f : 45.0f;
		if (!clear(s, d, room, room)) continue;
		const Hull::Place q = h0.On(s, d);
		if (!free(q.P, room)) continue;
		taken.push_back(vec4(q.P, room + 40.0f));
		const vec3 at = q.P, n = q.N, x = q.X, y = q.Y;
		site.Make(at, plate, n, false, [=](Craft& c)
		{
			c.Metal = 0.8f;
			if (kind < 2) // a dome
			{
				std::vector<vec4> dome = { vec4(at - n * 4.0f, 66.0f), vec4(at + n * 9.0f, 65.0f), vec4(at + n * 11.0f, 62.0f), vec4(at + n * 11.0f, 52.0f) };
				for (int k = 0; k <= 7; k++) dome.push_back(vec4(at + n * (10.0f + 34.0f * std::sin(k * 0.2244f)), std::max(50.0f * std::cos(k * 0.2244f), 0.2f)));
				c.Turn(dome, 28, vec4(0.0f, 1.0f, 0.0f, 1.0f / 330.0f), steel);
				for (int k = 0; k < 12; k++) c.Bolt(at + (x * std::cos(k * 0.5236f) + y * std::sin(k * 0.5236f)) * 57.0f + n * 11.0f, n, 3.4f, rivet);
			}
			else // an antenna, bent as the ship came down
			{
				const float tall = c.R(150.0f, 270.0f);
				const vec3 lean = Unit(Up + Scatter(c.Chance) * 0.5f), end = at + lean * tall + Scatter(c.Chance) * (tall * 0.35f);
				auto along = [&](float t) { return at + lean * (tall * t * (1.0f - t) * 1.0f) + (end - at) * (t * t); };
				std::vector<vec4> mast = { vec4(at - n * 2.0f, 13.0f), vec4(at + n * 12.0f, 12.0f), vec4(at + n * 14.0f, 6.0f) };
				for (int k = 1; k <= 7; k++) mast.push_back(vec4(along(k / 7.0f) + n * 14.0f, 5.5f - 0.6f * k));
				c.Turn(mast, 10, tube, steel);
				for (float t : { 0.55f, 0.7f, 0.85f })
				{
					const vec3 o = along(t) + n * 14.0f, w = Unit(cross(end - at, x)) * (c.R(16.0f, 38.0f));
					c.Turn({ vec4(o - w, 1.3f), vec4(o + w, 1.3f) }, 5, tube, dark);
				}
				c.Cable(along(0.7f) + n * 14.0f, at + x * 40.0f, 12.0f, 1.2f, vec3(0.014f));
			}
		});
		kind++;
	}

	// Plates that stand out of it
	for (int i = 0; i < 700; i++)
	{
		const float s = site.R(120.0f, 5330.0f), d = site.R(-88.0f, 268.0f), w = site.R(58.0f, 165.0f), h = site.R(38.0f, 80.0f);
		if (!clear(s, d, w + 14.0f, h + 12.0f)) continue;
		const Hull::Place q = h0.On(s, d);
		if (q.P.z - h < -1120.0f) continue;
		const vec3 at = q.P - q.N * 2.0f, x = q.X, y = q.Y, n = q.N;
		bool room = true;
		for (float a = -1.0f; a <= 1.0f && room; a += 0.5f)
			for (float b = -1.0f; b <= 1.0f && room; b += 0.5f) room = free(at + x * (a * w) + y * (b * h), 4.0f);
		if (!room) continue;
		for (float a = -1.0f; a <= 1.0f; a += 0.5f)
			for (float b = -1.0f; b <= 1.0f; b += 0.5f) taken.push_back(vec4(at + x * (a * w) + y * (b * h), std::max(w, h) * 0.27f));
		const float peel = site.R() < 0.13f ? site.R(22.0f, 75.0f) : 0.0f, end = site.R() < 0.5f ? 1.0f : -1.0f;
		site.Make(at, plate, n, false, [=](Craft& c)
		{
			c.Metal = 0.8f;
			const vec3 tint = (c.R() < 0.08f ? vec3(3.2f, 1.9f, 1.25f) : steel) * c.R(0.32f, 0.72f);
			plating(c, at, x * end, y * end, w, h, c.R(7.0f, 12.0f), peel, tint);
			if (peel > 0.0f) // the ends of what it covered
				for (int k = 0; k < 4; k++)
				{
					const vec3 o = at + x * (end * w * c.R(0.3f, 0.8f)) + y * (h * c.R(-0.7f, 0.7f));
					c.Cable(o, o + x * (end * c.R(50.0f, 110.0f)) + n * c.R(6.0f, 20.0f) - Up * c.R(20.0f, 60.0f), 24.0f, c.R(1.6f, 3.0f), k == 1 ? vec3(0.16f, 0.03f, 0.02f) : vec3(0.014f));
				}
			else if (w > 95.0f && h > 60.0f && c.R() < 0.4f) // a hatch, with its handle
			{
				c.Frame(at + n * 9.0f, x, y, 44.0f, 44.0f, 18.0f, { vec2(6.0f, -1.0f), vec2(5.0f, 6.0f), vec2(-1.0f, 7.0f), vec2(-4.0f, 1.5f), vec2(-30.0f, 2.5f) }, steel * 0.8f, grain, 4);
				c.Turn({ vec4(at - x * 16.0f + n * 9.0f, 2.6f), vec4(at - x * 14.0f + n * 21.0f, 2.6f), vec4(at + x * 14.0f + n * 21.0f, 2.6f), vec4(at + x * 16.0f + n * 9.0f, 2.6f) }, 7, tube, vec3(2.6f, 1.9f, 0.7f));
			}
		});
	}

	// Torn cables that hang from its belly
	for (int made = 0, tries = 0; made < 16 && tries < 400; tries++)
	{
		const float s = site.R(2500.0f, 5350.0f), d = site.R(-128.0f, -52.0f);
		if (!clear(s, d, 34.0f, 28.0f)) continue;
		const Hull::Place q = h0.On(s, d);
		const vec3 n = q.N, at = q.P;
		TerrainRefine::Hit hit;
		if (!free(at, 10.0f) || !terrain.Trace(at + n * 6.0f, Up * -1.0f, 900.0f, hit) || hit.Distance < 150.0f) continue;
		taken.push_back(vec4(at, 60.0f));
		const float room = hit.Distance - 60.0f;
		site.Make(at, plate, n, false, [=](Craft& c)
		{
			c.Metal = 0.8f;
			const vec3 x = Unit(cross(n, vec3(0.3f, 0.2f, 0.9f))), y = cross(n, x);
			c.Frame(at, x, y, 24.0f, 17.0f, 6.0f, { vec2(5.0f, -1.0f), vec2(4.0f, 6.0f), vec2(-2.0f, 7.0f), vec2(-5.0f, 1.0f) }, dark, grain, 2); // the hole they come out of
			c.Metal = 0.0f;
			c.Fold(1, 1, [=](float s, float t) { return at + n * 1.2f + x * (21.0f * (2.0f * s - 1.0f)) + y * (14.0f * (2.0f * t - 1.0f)); }, [&](float, float) { return c.Bare(0.1f); }, [](float, float) { return vec3(0.003f); }, 1);
			for (int k = 0; k < 5; k++)
			{
				const float l = std::min(c.R(50.0f, 260.0f), room), r = c.R(1.4f, 3.4f);
				const vec3 from = at + x * c.R(-15.0f, 15.0f) + y * c.R(-9.0f, 9.0f), swing = vec3(c.R(-1.0f, 1.0f), c.R(-1.0f, 1.0f), 0.0f) * (l * 0.16f), curl = vec3(c.R(-1.0f, 1.0f), c.R(-1.0f, 1.0f), 0.0f) * 11.0f;
				const vec3 tint = k == 1 ? vec3(0.15f, 0.028f, 0.018f) : k == 3 ? vec3(0.13f, 0.10f, 0.02f) : vec3(0.013f);
				c.Turn({ vec4(from - n * 3.0f, r), vec4(from + n * 8.0f, r), vec4(from + swing * 0.5f - Up * (l * 0.35f), r), vec4(from + swing - Up * (l * 0.75f), r), vec4(from + swing + curl - Up * l, r), vec4(from + swing + curl * 2.2f - Up * (l * 0.94f), r) }, 7, Plain, tint);
				c.Turn({ vec4(from + swing + curl * 2.2f - Up * (l * 0.94f), r * 0.6f), vec4(from + swing + curl * 2.8f - Up * (l * 0.87f), r * 0.3f) }, 5, Plain, vec3(0.5f, 0.2f, 0.07f)); // bare copper
			}
		});
		made++;
	}

	// The earth it pushed up where it came to rest, all along what is left of its foot
	std::vector<vec3> edge;
	auto bank = [&](std::vector<vec3> foot, const vec3& out)
	{
		if (foot.size() > 1 && cross(out, foot.back() - foot.front()).z < 0.0f) std::reverse(foot.begin(), foot.end()); // so that it faces up
		const int count = (int)foot.size();
		if (count < 4) return;
		std::vector<vec3> top, toe;
		for (int i = 0; i < count; i++)
		{
			const float rough = NaturalRock::Noise(foot[i] * 0.011f) + 0.5f * NaturalRock::Noise(foot[i] * 0.037f), ends = Ramp(0.0f, 1.0f, std::min(i, count - 1 - i) / 2.0f);
			const Spot s = ground.At(foot[i] + out * (75.0f + 40.0f * rough), Up);
			top.push_back(foot[i] - out * 16.0f + Up * ((26.0f + 20.0f * rough) * ends - 2.0f));
			toe.push_back((s.Found && std::abs(s.Place.z - foot[i].z) < 90.0f ? s.Place : foot[i] + out * 75.0f) - Up * 4.0f);
		}
		for (int from = 0; from + 1 < count; from += 8)
		{
			const int to = std::min(from + 8, count - 1);
			const vec3 middle = mix(foot[from], foot[to], 0.5f) + out * 35.0f;
			ground.Doors.push_back(vec4(middle, 45.0f));
			site.Make(middle + Up * 15.0f, mud, Up, false, [=](Craft& c)
			{
				auto at = [=](float s, float t)
				{
					const float q = from + (to - from) * t;
					const int k = std::min((int)q, count - 2);
					const vec3 a = mix(top[k], top[k + 1], q - k), b = mix(toe[k], toe[k + 1], q - k), p = mix(a, b, s);
					return p + Up * ((a.z - b.z) * (0.16f * std::sin(6.2831853f * s)) + 5.0f * std::sin(3.14159f * s) * (NaturalRock::Noise(p * 0.045f) + 0.6f * NaturalRock::Noise(p * 0.12f)));
				};
				c.Fold(12, (to - from) * 4, at, [=](float s, float t) { const vec3 p = at(s, t) - middle; return vec2(dot(p, vec3(-out.y, out.x, 0.0f)), dot(p, out)) * (1.0f / 210.0f); }, [](float s, float) { return vec3(1.5f, 1.35f, 1.2f) * (0.75f + 0.35f * s); });
			});
			site.Make(middle + Up * 15.0f, rock, Up, false, [=](Craft& c)
			{
				for (int i = 0; i < 16; i++)
				{
					const float q = c.R((float)from, (float)to), s = c.R(0.1f, 1.25f), size = c.R(3.0f, 8.0f) + 13.0f * std::pow(c.R(), 4.0f);
					const int k = std::min((int)q, count - 2);
					c.To.Stone(mix(mix(top[k], top[k + 1], q - k), mix(toe[k], toe[k + 1], q - k), s) + Up * (size * 0.2f + 2.0f), vec3(size, size * 0.8f, size * 0.65f), c.Chance);
				}
			});
		}
	};
	for (const Ridge& r : feet)
	{
		const vec3 out = Unit(vec3(r.N1.x, r.N1.y, 0.0f));
		const float l = length(r.B - r.A);
		if (l < 60.0f || std::abs(r.B.z - r.A.z) > 60.0f || r.N1.z < -0.95f) continue; // the last: too low under it to be seen
		std::vector<vec3> foot;
		for (float d = 0.0f; d <= l; d += l / std::ceil(l / 32.0f))
		{
			const vec3 p = mix(r.A, r.B, std::min(d / l, 1.0f));
			if (ground.Clear(p + out * 50.0f, 75.0f) && length(p - vec3(3240.0f, -6948.0f, -1240.0f)) > 170.0f) { foot.push_back(p); edge.push_back(p + out * 60.0f); }
			else { bank(foot, out); foot.clear(); }
		}
		bank(foot, out);
	}

	// What broke off
	for (int made = 0, tries = 0; made < 46 && tries < 900 && !edge.empty(); tries++)
	{
		const float turn = site.R(0.0f, 6.2831853f), size = site.R();
		const vec3 near = edge[(size_t)(site.R() * 0.999f * edge.size())] + vec3(std::cos(turn), std::sin(turn), 0.0f) * site.R(40.0f, 620.0f);
		const Spot s = ground.At(near, Up);
		if (!s.Found || length(near - vec3(3330.0f, -6990.0f, -1240.0f)) < 270.0f || length(s.Place - near) > 90.0f || s.Normal.z < 0.8f || !ground.Clear(s.Place, 85.0f) || ground.Indoors(s.Flat) || terrain.Water.DepthOf(s.Flat) > 0.0f) continue;
		const int kind = made % 6;
		const vec3 p = s.Place, n = s.Normal;
		ground.Doors.push_back(vec4(p, kind == 4 ? 40.0f : 22.0f));
		if (kind == 4) Boles.push_back({ p - Up * 20.0f, 30.0f, 90.0f });
		site.Make(p, plate, n, false, [=](Craft& c)
		{
			c.Metal = 0.75f;
			const float a = c.R(0.0f, 6.2831853f);
			const vec3 x = Unit(cross(n, vec3(std::cos(a), std::sin(a), 0.1f)) + n * c.R(-0.15f, 0.3f)), up = Unit(cross(x, cross(n, x)) + cross(n, x) * c.R(-0.25f, 0.25f)), y = cross(up, x);
			const vec3 tint = steel * c.R(0.55f, 1.1f);
			if (kind == 0 || kind == 3)
				plating(c, p + up * (3.0f + 6.0f * size), x, y, mix(26.0f, 74.0f, size), mix(18.0f, 46.0f, c.R()), 4.0f, c.R(8.0f, 42.0f), tint);
			else if (kind == 1) // a length of pipe
			{
				const float r = mix(4.0f, 11.0f, size), l = mix(40.0f, 95.0f, c.R());
				const vec3 bend = y * c.R(-14.0f, 14.0f), m = p + up * (r * 0.7f);
				c.Turn({ vec4(m - x * l, r * 0.82f), vec4(m - x * (l + 1.0f), r), vec4(m - x * (l * 0.4f) + bend, r), vec4(m + x * (l * 0.4f) + bend, r), vec4(m + x * (l + 1.0f), r * 1.05f), vec4(m + x * l, r * 0.82f) }, 14, vec4(0.0f, 1.0f, 0.0f, 1.0f / 180.0f), tint);
				c.Turn({ vec4(m + bend * 0.8f - x * 7.0f, r), vec4(m + bend * 0.8f - x * 6.5f, r + 3.0f), vec4(m + bend * 0.8f, r + 3.0f), vec4(m + bend * 0.8f + x * 0.5f, r) }, 14, vec4(0.0f, 1.0f, 0.0f, 1.0f / 180.0f), tint * 0.8f);
			}
			else if (kind == 2) // a rib
			{
				const float k = mix(0.35f, 0.7f, size), l = mix(60.0f, 130.0f, c.R());
				c.Extrude(p - x * l - Up * 4.0f, p + x * l + up * (6.0f + 10.0f * c.R()), section({ vec2(-42.0f, -4.0f) * k, vec2(-39.0f, 16.0f) * k, vec2(-24.0f, 16.0f) * k, vec2(-20.0f, 5.0f) * k, vec2(20.0f, 5.0f) * k, vec2(24.0f, 16.0f) * k, vec2(39.0f, 16.0f) * k, vec2(42.0f, -4.0f) * k }, y, up), tint, grain * 1.6f, 3.5f);
			}
			else if (kind == 4) // a plate that stuck in the ground
				plating(c, p + Up * 26.0f, Unit(Up + x * 0.35f), y, 58.0f, 34.0f, 5.0f, c.R(10.0f, 30.0f), tint);
			else // scrap
				for (int k = 0; k < 11; k++)
				{
					const vec3 o = p + x * c.R(-34.0f, 34.0f) + y * c.R(-34.0f, 34.0f) + n * 1.5f, w = Unit(x * c.R(-1.0f, 1.0f) + y * c.R(-1.0f, 1.0f) + n * c.R(0.0f, 0.45f)) * c.R(4.0f, 15.0f);
					c.Beam(o - w, o + w, Unit(n + Scatter(c.Chance) * 0.8f), c.R(3.0f, 12.0f), c.R(1.0f, 2.5f), tint * c.R(0.6f, 1.2f));
				}
		});
		made++;
	}
	// ---- the corridor one wakes up in. d = along it, r = from its left wall, h = above the floor; the way goes on 128 to the right from d = 767 on
	auto in = [](float d, float r, float h) { return vec3(0.8829f * (4947.0f + d) - 0.4695f * (4421.0f + r), -0.4695f * (4947.0f + d) - 0.8829f * (4421.0f + r), h - 1232.0f); };
	const vec3 ahead(0.8829f, -0.4695f, 0.0f), left(0.4695f, 0.8829f, 0.0f), iron(1.5f, 1.55f, 1.7f);
	const float pipe = 1.0f / 260.0f;
	auto portal = [&](float d, float r0, float r1, float wide, float deep, bool leftSide, bool rightSide) // a rib that goes around it
	{
		site.Make(in(d, (r0 + r1) * 0.5f, 90.0f), plate, Up * -1.0f, true, [=](Craft& c)
		{
			c.Metal = 0.6f;
			const std::vector<vec2> shape = { vec2(-wide, -1.0f), vec2(-wide + 2.0f, deep - 1.5f), vec2(-wide + 4.0f, deep), vec2(wide - 4.0f, deep), vec2(wide - 2.0f, deep - 1.5f), vec2(wide, -1.0f) };
			const vec3 tint = iron * c.R(0.8f, 1.1f);
			c.Extrude(in(d, r0, 128.0f), in(d, r1, 128.0f), section(shape, ahead, Up * -1.0f), tint, pipe, 0.5f);
			for (int side = 0; side < 2; side++)
			{
				if (!(side ? rightSide : leftSide)) continue;
				const float r = side ? r1 : r0, way = side ? -1.0f : 1.0f;
				const vec3 out = left * -way;
				c.Extrude(in(d, r, -1.0f), in(d, r, 128.0f), section(shape, ahead, out), tint, pipe, 0.5f);
				c.Extrude(in(d, r + way * (deep - 3.0f), 100.0f), in(d, r + way * 26.0f, 128.0f - deep + 3.0f), section(shape, ahead, Unit(out - Up)), tint * 0.9f, pipe);
				for (float h : { 8.0f, 30.0f, 52.0f, 74.0f, 96.0f })
					for (float e : { -1.0f, 1.0f })
						c.Bolt(in(d + e * (wide - 5.5f), r + way * deep, h), out, 1.3f, vec3(0.12f));
			}
		});
	};
	for (float d : { 12.0f, 212.0f, 360.0f, 456.0f, 552.0f, 648.0f, 748.0f }) portal(d, 0.0f, 128.0f, 8.0f, 9.0f, true, true);
	portal(259.0f, 0.0f, 128.0f, 15.0f, 13.0f, true, true); // over the bulkhead
	for (float d : { 914.0f, 1010.0f, 1106.0f }) portal(d, 128.0f, 256.0f, 8.0f, 9.0f, true, true);

	struct Bay { float From, To, R0, R1; bool Left, Right; };
	const Bay bays[] = { { 20.0f, 62.0f, 0.0f, 128.0f, true, true }, { 62.0f, 204.0f, 0.0f, 128.0f, true, false }, { 274.0f, 352.0f, 0.0f, 128.0f, true, true }, { 368.0f, 448.0f, 0.0f, 128.0f, true, true }, { 464.0f, 544.0f, 0.0f, 128.0f, true, true }, { 560.0f, 640.0f, 0.0f, 128.0f, true, true }, { 656.0f, 740.0f, 0.0f, 128.0f, true, true }, { 756.0f, 890.0f, 0.0f, 128.0f, true, false }, { 922.0f, 1002.0f, 128.0f, 256.0f, true, true }, { 1018.0f, 1098.0f, 128.0f, 256.0f, true, true } };
	int number = 0;
	for (const Bay& bay : bays)
	{
		const int which = number++;
		for (int side = 0; side < 2; side++)
		{
			if (!(side ? bay.Right : bay.Left)) continue;
			const float r = side ? bay.R1 : bay.R0, way = side ? -1.0f : 1.0f, from = bay.From, to = bay.To, middle = (from + to) * 0.5f, half = (to - from) * 0.5f;
			const vec3 out = left * -way;
			site.Make(in(middle, r + way * 8.0f, 70.0f), plate, out, true, [=](Craft& c)
			{
				const bool open = (which * 2 + side) % 5 == 2; // the panel is gone: one sees what runs behind it
				c.Metal = 0.6f;
				// Kick plate, with a round top, and the gutter below it
				c.Extrude(in(from, r, 0.0f), in(to, r, 0.0f), { { out * 8.0f, out }, { out * 7.0f + Up * 13.0f, Unit(out + Up * 0.1f) }, { out * 5.5f + Up * 16.0f, Unit(out + Up) }, { out * -1.0f + Up * 17.5f, Up } }, iron * 0.8f, pipe, 0.8f);
				if (!open)
				{
					const vec3 x = ahead * -way, at = in(middle, r, 92.0f);
					plating(c, at, x, Up, half - 5.0f, 17.0f, 3.5f, 0.0f, iron * c.R(0.8f, 1.15f));
					if (half < 60.0f)
						for (int k = -3; k <= 3; k++) // slits for air
							c.Extrude(at + x * (k * 5.0f - 3.0f) - Up * 7.0f + out * 3.0f, at + x * (k * 5.0f + 3.0f) + Up * 7.0f + out * 3.0f, section({ vec2(-1.4f, 0.0f), vec2(-0.6f, 1.8f), vec2(0.6f, 1.8f), vec2(1.4f, 0.0f) }, Unit(cross(out, x * 6.0f + Up * 14.0f)), out), dark * 0.7f, pipe);
				}
				else
				{
					c.Frame(in(middle, r, 92.0f), ahead * -way, Up, half - 5.0f, 17.0f, 3.0f, { vec2(1.0f, -1.0f), vec2(0.0f, 3.0f), vec2(-3.0f, 3.0f), vec2(-4.0f, 0.5f) }, iron, pipe, 2);
					c.Metal = 0.0f;
					c.Fold(1, 1, [=](float a, float b) { return in(mix(from + 9.0f, to - 9.0f, a), r + way * 0.6f, mix(78.0f, 106.0f, b)); }, [&](float, float) { return c.Bare(0.3f); }, [](float, float) { return vec3(0.004f); }, 1);
					for (int k = 0; k < 7; k++)
					{
						const float h = 80.0f + 3.8f * k;
						const vec3 tint = k % 3 == 0 ? vec3(0.15f, 0.03f, 0.02f) : k % 3 == 1 ? vec3(0.016f) : vec3(0.13f, 0.10f, 0.03f);
						if (k == 2 || k == 5) // these came loose
						{
							c.Cable(in(from + 8.0f, r + way * 2.0f, h), in(from + half * 0.7f, r + way * c.R(9.0f, 13.0f), h - c.R(26.0f, 48.0f)), 9.0f, 1.0f, tint);
							c.Cable(in(to - 8.0f, r + way * 2.0f, h), in(to - half * 0.6f, r + way * c.R(8.0f, 12.0f), h - c.R(16.0f, 36.0f)), 8.0f, 1.0f, tint);
						}
						else c.Cable(in(from + 7.0f, r + way * 2.0f, h), in(to - 7.0f, r + way * 2.0f, h + c.R(-2.0f, 2.0f)), c.R(1.0f, 5.0f), 1.1f, tint);
					}
					c.Metal = 0.6f;
				}
				// A rail to hold on to; the one on the right has come off in places
				const bool broken = (which + side * 3) % 4 == 1;
				for (float d : { from + 10.0f, to - 10.0f })
					c.Turn({ vec4(in(d, r, 62.0f), 2.6f), vec4(in(d, r + way * 1.5f, 62.0f), 2.4f), vec4(in(d, r + way * 2.0f, 62.0f), 0.9f), vec4(in(d, r + way * 7.0f, 62.0f), 0.9f), vec4(in(d, r + way * 8.5f, 64.0f), 0.9f) }, 8, tube, iron);
				if (broken) c.Turn({ vec4(in(from - 2.0f, r + way * 8.5f, 65.0f), 1.35f), vec4(in(from + 14.0f, r + way * 8.5f, 64.6f), 1.35f), vec4(in(middle - 8.0f, r + way * 10.0f, 52.0f), 1.35f), vec4(in(middle + 6.0f, r + way * 9.0f, 34.0f), 1.3f) }, 8, tube, iron * 1.3f);
				else c.Turn({ vec4(in(from - 2.0f, r + way * 8.5f, 65.0f), 1.35f), vec4(in(middle, r + way * 8.5f, 64.4f), 1.35f), vec4(in(to + 2.0f, r + way * 8.5f, 65.0f), 1.35f) }, 8, tube, iron * 1.3f);
				// Along the corner of the ceiling: pipes on the left, cables in their tray on the right
				if (side == 0)
					for (int k = 0; k < 2; k++)
					{
						const float a = r + way * (6.5f + 10.5f * k), h = 119.0f + 3.0f * k, size = 4.8f - 1.4f * k;
						c.Turn({ vec4(in(from - 9.0f, a, h), size), vec4(in(to + 9.0f, a, h), size) }, 12, tube, k ? vec3(2.4f, 1.35f, 0.85f) : iron);
						for (float d : { from + 13.0f + 6.0f * k, to - 17.0f - 9.0f * k })
							c.Turn({ vec4(in(d - 2.0f, a, h), size), vec4(in(d - 1.9f, a, h), size + 1.8f), vec4(in(d + 1.9f, a, h), size + 1.8f), vec4(in(d + 2.0f, a, h), size) }, 12, tube, iron * 0.8f);
						if (k == 0 && which % 3 == 0) // a valve
						{
							c.Turn({ vec4(in(middle, a, h), 2.0f), vec4(in(middle, a + way * 3.0f, h - 9.0f), 1.4f) }, 8, tube, iron);
							for (int e = 0; e < 14; e++)
							{
								auto rim = [&](int i) { const float t = i * 0.44879895f; return in(middle + 6.5f * std::cos(t), a + way * (3.0f + 6.0f * std::sin(t)), h - 9.0f + 2.0f * std::sin(t)); };
								c.Turn({ vec4(rim(e), 0.9f), vec4(rim(e + 1), 0.9f) }, 6, tube, vec3(3.6f, 0.5f, 0.35f));
								if (e % 5 == 0) c.Turn({ vec4(in(middle, a + way * 3.0f, h - 9.0f), 0.7f), vec4(rim(e), 0.7f) }, 5, tube, vec3(3.6f, 0.5f, 0.35f));
							}
						}
					}
				else
				{
					c.Extrude(in(from - 9.0f, r + way * 2.0f, 112.0f), in(to + 9.0f, r + way * 2.0f, 112.0f), { { out * 0.0f + Up * 6.0f, out }, { out * 0.0f, out * -1.0f }, { out * 15.0f, Up * -1.0f }, { out * 15.5f + Up * 5.0f, out } }, iron * 0.75f, pipe);
					c.Metal = 0.0f;
					for (int k = 0; k < 6; k++)
						c.Cable(in(from - 9.0f, r + way * (4.0f + 2.1f * k), 115.0f + c.R(0.0f, 4.0f)), in(to + 9.0f, r + way * (4.0f + 2.1f * k), 115.0f + c.R(0.0f, 4.0f)), k == 5 ? 9.0f : 0.5f, c.R(0.9f, 1.7f), k == 2 ? vec3(0.14f, 0.03f, 0.02f) : k == 4 ? vec3(0.03f, 0.05f, 0.09f) : vec3(0.015f), 8);
				}
			});
		}
	}

	// Its lamps: a frame and a grille for each; the third hangs by one end
	const float lamps[4][2] = { { 127.0f, 64.0f }, { 424.0f, 64.0f }, { 634.0f, 64.0f }, { 959.0f, 193.0f } };
	for (int k = 0; k < 4; k++)
	{
		const float d = lamps[k][0], r = lamps[k][1];
		const vec3 at = in(d, r, 128.0f), down = Up * -1.0f;
		site.Make(at + down * 12.0f, plate, down, true, [=](Craft& c)
		{
			c.Metal = 0.6f;
			const vec3 x = left, y = cross(down, x);
			c.Frame(at, x, y, 33.0f, 9.0f, 2.0f, { vec2(8.0f, -1.0f), vec2(7.0f, 3.5f), vec2(1.0f, 5.0f), vec2(-1.0f, 3.0f), vec2(-1.0f, -7.0f) }, iron * 1.2f, pipe, 3);
			for (float s : { -24.0f, -12.0f, 0.0f, 12.0f, 24.0f })
				c.Turn({ vec4(at + x * s - y * 9.0f + down * 2.0f, 0.8f), vec4(at + x * s + down * 4.0f, 0.8f), vec4(at + x * s + y * 9.0f + down * 2.0f, 0.8f) }, 6, tube, dark);
			if (k == 2)
			{
				const vec3 a = at + x * 28.0f + down * 5.0f, b = at - x * 14.0f + down * 27.0f;
				c.Extrude(a, b, section({ vec2(-7.0f, 0.0f), vec2(-5.0f, -4.0f), vec2(5.0f, -4.0f), vec2(7.0f, 0.0f), vec2(5.0f, 1.5f), vec2(-5.0f, 1.5f), vec2(-7.0f, 0.0f) }, y, Unit(cross(b - a, y))), iron * 1.3f, pipe);
				c.Metal = 0.0f;
				c.Cable(at - x * 24.0f + down * 2.0f, b + x * 4.0f, 7.0f, 0.8f, vec3(0.013f));
				c.Cable(at - x * 20.0f + down * 2.0f, b + x * 8.0f, 12.0f, 0.7f, vec3(0.13f, 0.03f, 0.02f));
			}
		});
	}

	// Where a panel of the ceiling fell: the hole, what hangs from it, and the panel against the wall
	{
		const vec3 at = in(504.0f, 58.0f, 128.0f), down = Up * -1.0f;
		site.Make(at + down * 10.0f, plate, down, true, [=](Craft& c)
		{
			c.Metal = 0.6f;
			const vec3 x = ahead, y = cross(down, x);
			c.Frame(at, x, y, 30.0f, 26.0f, 2.0f, { vec2(5.0f, -1.0f), vec2(4.0f, 3.0f), vec2(-1.0f, 3.5f), vec2(-2.5f, 0.6f) }, iron, pipe, 2);
			for (float s : { -12.0f, 10.0f }) c.Turn({ vec4(at + x * s - y * 25.0f + down * 1.0f, 2.2f), vec4(at + x * s + y * 25.0f + down * 1.0f, 2.2f) }, 8, tube, iron * 0.7f);
			c.Metal = 0.0f;
			c.Fold(1, 1, [=](float a, float b) { return at + down * 0.6f + x * (28.0f * (2.0f * a - 1.0f)) + y * (24.0f * (2.0f * b - 1.0f)); }, [&](float, float) { return c.Bare(0.2f); }, [](float, float) { return vec3(0.003f); }, 1);
			for (int k = 0; k < 9; k++)
			{
				const vec3 o = at + x * c.R(-24.0f, 24.0f) + y * c.R(-20.0f, 20.0f), e = o + down * c.R(10.0f, 34.0f) + Scatter(c.Chance) * 7.0f;
				const vec3 tint = k % 4 == 0 ? vec3(0.14f, 0.03f, 0.02f) : k % 4 == 1 ? vec3(0.13f, 0.10f, 0.03f) : vec3(0.014f);
				if (k < 3) c.Cable(o, at + x * c.R(-24.0f, 24.0f) + y * c.R(-20.0f, 20.0f), c.R(16.0f, 30.0f), 1.1f, tint);
				else
				{
					c.Cable(o, e, -3.0f, c.R(0.8f, 1.5f), tint);
					c.Turn({ vec4(e, 0.6f), vec4(e + down * 3.0f + Scatter(c.Chance) * 2.0f, 0.3f) }, 5, Plain, vec3(0.5f, 0.2f, 0.07f));
				}
			}
		});
		site.Make(in(520.0f, 12.0f, 20.0f), grey, left * -1.0f, true, [=](Craft& c)
		{
			c.Metal = 0.5f;
			const vec3 y = Unit(Up * 52.0f + left * 12.0f), x = Unit(ahead + Up * 0.12f), n = Unit(cross(x, y));
			const vec3 face = dot(n, left) < 0.0f ? n : n * -1.0f, w = cross(y, face);
			plating(c, in(512.0f, 16.0f, 27.0f), w, y, 28.0f, 24.0f, 2.0f, 5.0f, vec3(1.4f));
			for (int k = 0; k < 26; k++) // what came down with it
			{
				const vec3 o = in(c.R(455.0f, 700.0f), c.R() < 0.5f ? c.R(10.0f, 30.0f) : c.R(98.0f, 118.0f), 1.0f), way = Unit(vec3(c.R(-1.0f, 1.0f), c.R(-1.0f, 1.0f), c.R(0.0f, 0.25f))) * c.R(1.5f, 6.0f);
				c.Beam(o - way, o + way, Unit(Up + Scatter(c.Chance) * 0.7f), c.R(1.5f, 5.0f), c.R(0.5f, 1.2f), vec3(c.R(0.8f, 1.6f)));
			}
		});
	}

	// What opens the bulkhead, still alive; and the leaves of its door, stuck in the walls
	site.Make(in(300.0f, 8.0f, 90.0f), plate, left * -1.0f, true, [=](Craft& c)
	{
		c.Metal = 0.6f;
		const vec3 out = left * -1.0f, x = ahead * -1.0f, at = in(313.0f, 3.0f, 92.0f);
		c.Frame(at, x, Up, 13.0f, 15.0f, 3.0f, { vec2(2.0f, -4.0f), vec2(1.5f, 4.0f), vec2(-1.0f, 5.5f), vec2(-2.5f, 4.0f), vec2(-11.0f, 4.0f) }, iron * 1.3f, pipe, 3);
		c.Fold(1, 1, [=](float a, float b) { return at + out * 4.0f - x * (11.0f * (2.0f * a - 1.0f)) + Up * (13.0f * (2.0f * b - 1.0f)); }, [](float a, float b) { return vec2(a, b) * 0.06f; }, [=](float, float) { return dark; }, 1);
		lit(c, at + out * 4.6f + Up * 5.0f, x, Up, 8.5f, 5.5f, vec3(0.10f, 0.85f, 0.42f), vec3(0.02f, 0.22f, 0.11f));
		c.Metal = 2.0f;
		for (int k = 0; k < 5; k++) // a message, too small to read
			c.Turn({ vec4(at + out * 4.9f + x * -7.0f + Up * (8.6f - 1.8f * k), 0.28f), vec4(at + out * 4.9f + x * (c.R(-3.0f, 7.0f)) + Up * (8.6f - 1.8f * k), 0.28f) }, 4, Plain, vec3(0.5f, 2.2f, 1.2f));
		for (int k = 0; k < 8; k++)
		{
			const bool on = k == 1 || k == 6;
			c.Metal = on ? 2.0f : 0.0f;
			c.Bolt(at + out * 4.0f + x * (-6.6f + 4.4f * (k % 4)) + Up * (-5.0f - 4.6f * (k / 4)), out, 1.7f, vec3(0.16f, 0.15f, 0.14f));
			if (on) c.Turn({ vec4(at + out * 5.4f + x * (-6.6f + 4.4f * (k % 4)) + Up * (-5.0f - 4.6f * (k / 4)), 1.1f), vec4(at + out * 5.9f + x * (-6.6f + 4.4f * (k % 4)) + Up * (-5.0f - 4.6f * (k / 4)), 0.1f) }, 6, Plain, k == 1 ? vec3(2.4f, 0.12f, 0.05f) : vec3(2.2f, 1.2f, 0.1f));
		}
		c.Metal = 0.7f;
		for (int side = 0; side < 2; side++)
			c.Extrude(in(259.0f, side ? 128.0f : 0.0f, 8.0f), in(259.0f, side ? 128.0f : 0.0f, 116.0f), section({ vec2(-4.0f, 0.0f), vec2(-4.0f, 15.0f), vec2(-2.0f, 18.0f), vec2(2.0f, 18.0f), vec2(4.0f, 15.0f), vec2(4.0f, 0.0f) }, ahead, left * (side ? 1.0f : -1.0f)), vec3(3.0f, 2.3f, 0.8f), pipe, 1.2f);
	});

	// The shaft one fell down: what is left of its ladder
	site.Make(in(127.0f, 205.0f, 110.0f), plate, left, true, [=](Craft& c)
	{
		c.Metal = 0.6f;
		for (float s : { -11.0f, 11.0f })
			c.Turn({ vec4(in(127.0f + s, 213.0f, 236.0f), 1.8f), vec4(in(127.0f + s, 213.0f, 120.0f), 1.8f), vec4(in(127.0f + s, 214.0f, 96.0f), 1.8f), vec4(in(127.0f + s + 3.0f, 220.0f + s * 0.2f, 78.0f + s * 0.6f), 1.8f), vec4(in(127.0f + s + 8.0f, 230.0f, 66.0f + s), 1.7f) }, 8, tube, iron * 1.2f);
		for (float h = 104.0f; h < 236.0f; h += 14.0f)
			if (h < 140.0f || h > 160.0f)
				c.Turn({ vec4(in(116.0f, 213.0f, h), 1.4f), vec4(in(138.0f, 213.0f, h), 1.4f) }, 8, tube, iron * 1.3f);
		c.Turn({ vec4(in(116.0f, 213.0f, 146.0f), 1.4f), vec4(in(130.0f, 209.0f, 141.0f), 1.3f) }, 8, tube, iron * 1.3f);
		c.Frame(in(127.0f, 186.0f, 112.0f), ahead, cross(Up * -1.0f, ahead), 33.0f, 33.0f, 2.0f, { vec2(7.0f, -1.0f), vec2(6.0f, 4.0f), vec2(0.0f, 5.0f), vec2(-1.5f, 3.0f), vec2(-1.5f, -6.0f) }, iron, pipe, 2); // its mouth
	});

	// The way out was torn open
	site.Make(in(1150.0f, 192.0f, 64.0f) + ahead * 30.0f, plate, ahead, false, [=](Craft& c)
	{
		c.Metal = 0.7f;
		const vec3 n(0.977f, -0.208f, -0.05f), corners[4] = { vec3(3222.5f, -7012.5f, -1236.0f), vec3(3234.0f, -6991.0f, -1104.0f), vec3(3257.0f, -6887.0f, -1104.0f), vec3(3251.0f, -6883.0f, -1236.0f) }, heart = (corners[0] + corners[1] + corners[2] + corners[3]) * 0.25f;
		for (int k = 0; k < 3; k++)
		{
			const vec3 a = corners[k], b = corners[k + 1], way = Unit(b - a);
			vec3 out = Unit(cross(way, n));
			if (dot(out, a - heart) < 0.0f) out = out * -1.0f;
			const float l = length(b - a);
			std::vector<vec4> lip;
			for (float d = -2.0f; d <= l + 2.0f; d += (l + 4.0f) / 10.0f) lip.push_back(vec4(a + way * d + n * 1.0f + Scatter(c.Chance) * 1.6f, c.R(2.6f, 3.8f)));
			c.Turn(lip, 9, tube, steel * 0.6f, 1.2f);
			for (float d = 0.0f; d < l; ) // shreds of it bent outwards
			{
				const float wide = c.R(20.0f, 46.0f), reach = c.R(7.0f, 24.0f), up = c.R(0.3f, 1.1f), lean = c.R(-6.0f, 6.0f), cut = c.R(-0.5f, 0.5f);
				const vec3 o = a + way * (d + wide * 0.5f);
				c.Fold(6, 6, [=](float s, float t) { const float ragged = reach * (1.0f + cut * (2.0f * t - 1.0f) + 0.3f * NaturalRock::Noise(vec3(t * 5.0f, d, 3.0f))), turn = s * up; return o + way * ((t - 0.5f) * wide * (1.0f - 0.35f * s) + lean * s) + n * (2.0f + ragged * std::sin(turn) / up) + out * (ragged * (1.0f - std::cos(turn)) / up + 1.0f + 0.4f * reach * s); }, [=](float s, float t) { return vec2(0.6f + t * wide * grain, 0.35f + s * reach * grain); }, [&](float s, float) { return steel * (0.8f - 0.4f * s); }, 3);
				d += wide * c.R(0.9f, 1.9f);
			}
		}
	});
	fprintf(stderr, "Level: the ship has %zu sides, %zu edges and %zu places where it stands in the ground\n", sides.size(), ridges.size(), feet.size());
}
