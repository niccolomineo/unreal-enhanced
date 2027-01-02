#pragma once

#include "NaturalGround.h"

// What the villages (NaturalVillage.cpp), the insides of their houses (NaturalHome.cpp), the ship (NaturalShip.cpp) and the mine (NaturalMine.cpp) are made with

static const vec4 Plain(0.0f, 0.0f, 0.0f, 0.0f);
static const vec3 Oak(1.0f, 0.95f, 0.88f), OldOak(0.62f, 0.58f, 0.54f), Charred(0.10f, 0.095f, 0.09f), Hay(0.34f, 0.27f, 0.135f), OldHay(0.225f, 0.19f, 0.125f), Hemp(0.22f, 0.17f, 0.10f), Iron(0.06f, 0.058f, 0.055f), Clay(0.36f, 0.17f, 0.085f);

inline const vec3 Candles[] = { vec3(2598.0f, -12676.0f, -5691.3f), vec3(2726.0f, -12404.0f, -5640.5f), vec3(2679.0f, -12119.0f, -5615.5f) }; // where the light of those in the lower house is: on its table, over its hearth, in its loft

struct NaturalPlants::Craft
{
	NaturalPlants& To;
	uint32_t& Chance;
	const float Light; // around it
	float Grain = 0.0f; // of a skin that is not wood: how much of it goes to a unit
	float Metal = 0.0f; // of what is being made: up to 1 = how polished, 2 = it glows in its own colour

	Craft(NaturalPlants& to, uint32_t& chance) : To(to), Chance(chance), Light(to.Look.y) {}
	float R(float lo = 0.0f, float hi = 1.0f) { return lo + (hi - lo) * Random(Chance); }
	vec2 Bare(float open) const { return vec2(-10.0f - open, Light); } // UV of what has a colour and no texture; open = how much light gets to it
	static vec4 Plank(float which) { return vec4(0.02f + 0.25f * std::floor(which * 3.99f), 0.21f, which * 7.0f, 1.0f / 105.0f); } // one of the four boards of Rotwood2
	void Both(std::initializer_list<uint32_t> list) { To.Indices.insert(To.Indices.end(), list); To.Simple.insert(To.Simple.end(), list); }

	// Whatever is round: poles, logs, pots, barrels, walls. path = xyz, radius; skin = where in the texture: from, how wide (1 and more = goes round so many times), from, per unit of length; below 0 = the same around it as along it
	void Turn(const std::vector<vec4>& path, int sides, vec4 skin, const vec3& tint, float rough = 0.0f, float open = 0.85f)
	{
		if (skin.w < 0.0f)
		{
			float most = 0.0f;
			for (const vec4& p : path) most = std::max(most, p.w);
			skin = vec4(R(), clamp(-3.14159f * most * skin.w, 0.02f, 0.98f), R(), -skin.w);
		}
		const uint32_t first = (uint32_t)To.Vertices.size();
		const int last = (int)path.size() - 1;
		vec3 along = Up;
		for (int i = 1; i <= last; i++)
			if (length(path[i].xyz() - path[0].xyz()) > 0.05f) { along = Unit(path[i].xyz() - path[0].xyz()); break; }
		vec3 x = Unit(cross(along, std::abs(along.z) < 0.9f ? Up : vec3(0.31f, 0.95f, 0.02f)));
		float run = 0.0f;
		for (int i = 0; i <= last; i++)
		{
			const vec4 &a = path[std::max(i - 1, 0)], &b = path[std::min(i + 1, last)];
			const vec3 step = b.xyz() - a.xyz();
			if (length(step) > 0.05f && dot(Unit(step), along) > -0.5f) along = Unit(step);
			x = Unit(x - along * dot(x, along));
			const vec3 y = cross(along, x);
			if (i) run += length(vec2(length(path[i].xyz() - path[i - 1].xyz()), path[i].w - path[i - 1].w));
			const float ds = std::max(dot(step, along), 0.0f), dr = b.w - a.w, l = std::max(std::sqrt(ds * ds + dr * dr), 1e-4f);
			for (int k = 0; k <= sides; k++)
			{
				const float t = (float)k / sides;
				const vec3 out = x * std::cos(t * 6.2831853f) + y * std::sin(t * 6.2831853f), n = Unit(out * (ds / l) - along * (dr / l));
				vec3 p = path[i].xyz() + out * path[i].w;
				if (rough > 0.0f)
					p += n * (rough * (NaturalRock::Noise(p * 0.09f) + 0.5f * NaturalRock::Noise(p * 0.31f)));
				To.Add(p, n, vec4(tint, -Metal), skin.y == 0.0f ? Bare(open) : vec2(skin.x + skin.y * (skin.y >= 1.0f ? t : 1.0f - std::abs(2.0f * t - 1.0f)), skin.z + run * skin.w));
			}
		}
		To.Lattice(first, last, sides, last % 2 ? 1 : 2, sides % 2 || sides < 8 ? 1 : 2);
	}
	void Pole(const vec3& a, const vec3& b, float ra, float rb, const vec3& tint = OldOak, float bend = 0.0f)
	{
		std::vector<vec4> path;
		const vec3 side = Scatter(Chance) * (length(b - a) * bend);
		const int parts = length(b - a) > 30.0f ? 4 : 1;
		for (int i = 0; i <= parts; i++)
		{
			const float t = (float)i / parts;
			path.push_back(vec4(mix(a, b, t) + side * (4.0f * t * (1.0f - t)), mix(ra, rb, t)));
		}
		Turn(path, ra > 3.0f ? 10 : 6, Plank(R()), tint * R(0.8f, 1.15f));
	}
	void Disc(const vec3& at, const vec3& n, float r, const vec3& middle, const vec3& rim, int sides = 12)
	{
		const vec3 x = Unit(cross(n, vec3(0.31f, 0.83f, 0.46f))), y = cross(n, x);
		const uint32_t first = To.Add(at, n, vec4(middle, 0.0f), Bare(0.9f));
		for (int k = 0; k <= sides; k++)
		{
			const float a = 6.2831853f * k / sides;
			To.Add(at + (x * std::cos(a) + y * std::sin(a)) * r, n, vec4(rim, 0.0f), Bare(0.9f));
			if (k) Both({ first, first + (uint32_t)k, first + (uint32_t)k + 1 });
		}
	}
	void Log(const vec3& a, const vec3& b, float r, const vec3& tint)
	{
		Turn({ vec4(a, r), vec4(mix(a, b, 0.5f) + Scatter(Chance) * (r * 0.2f), r * R(0.94f, 1.05f)), vec4(b, r * R(0.88f, 1.0f)) }, r > 9.0f ? 18 : 10, Plank(R()), tint, r * 0.1f);
		const vec3 way = Unit(b - a), wood = vec3(0.33f, 0.26f, 0.17f) * R(0.65f, 1.1f);
		const float dark = std::min(tint.x * 1.6f, 1.0f);
		Disc(a, way * -1.0f, r * 0.98f, wood * dark, wood * (0.45f * dark), r > 9.0f ? 18 : 10);
		Disc(b, way, r * 0.92f, wood * dark, wood * (0.45f * dark), r > 9.0f ? 18 : 10);
	}
	// A board or a squared timber from a to b; face = where its broad side looks
	void Beam(const vec3& a, const vec3& b, const vec3& face, float wide, float thick, const vec3& tint)
	{
		const vec3 along = Unit(b - a), y = Unit(face - along * dot(face, along)), x = cross(along, y);
		const vec4 skin = Grain > 0.0f ? vec4(R(), wide * Grain, 0.0f, Grain) : Plank(R());
		const float l = length(b - a), v0 = R(), v1 = v0 + l * skin.w, tone = R(0.82f, 1.14f), twist = R(-0.03f, 0.03f), skew = R(-0.35f, 0.35f);
		auto corner = [&](float end, float sx, float sy) { return a + along * (l * end + (end * 2.0f - 1.0f) * skew * sx) + x * (sx * wide * 0.5f) + y * ((sy * 0.5f + twist * sx * (end * 2.0f - 1.0f) * 4.0f) * thick); };
		auto side = [&](const vec3& n, float x0, float y0, float x1, float y1, float u0, float u1, float shade)
		{
			const vec4 color(tint * (tone * shade), -Metal);
			const uint32_t f = To.Add(corner(0.0f, x0, y0), n, color, vec2(u0, v0));
			To.Add(corner(0.0f, x1, y1), n, color, vec2(u1, v0));
			To.Add(corner(1.0f, x0, y0), n, color, vec2(u0, v1));
			To.Add(corner(1.0f, x1, y1), n, color, vec2(u1, v1));
			Both({ f, f + 1, f + 2, f + 1, f + 3, f + 2 });
		};
		const float u = skin.x, w = skin.y, edge = std::min(thick / std::max(wide, 1.0f), 1.0f) * w;
		side(y, -1.0f, 1.0f, 1.0f, 1.0f, u, u + w, 1.0f);
		side(y * -1.0f, -1.0f, -1.0f, 1.0f, -1.0f, u, u + w, 0.9f);
		side(x, 1.0f, -1.0f, 1.0f, 1.0f, u + w - edge, u + w, 0.85f);
		side(x * -1.0f, -1.0f, -1.0f, -1.0f, 1.0f, u, u + edge, 0.85f);
		for (float end : { 0.0f, 1.0f })
		{
			const vec4 color(tint * (tone * 0.8f), -Metal);
			const vec3 n = along * (end * 2.0f - 1.0f);
			const uint32_t f = To.Add(corner(end, -1.0f, -1.0f), n, color, vec2(u, v0));
			To.Add(corner(end, 1.0f, -1.0f), n, color, vec2(u + w, v0));
			To.Add(corner(end, -1.0f, 1.0f), n, color, vec2(u, v0 + 0.05f));
			To.Add(corner(end, 1.0f, 1.0f), n, color, vec2(u + w, v0 + 0.05f));
			Both({ f, f + 1, f + 2, f + 1, f + 3, f + 2 });
		}
	}
	void Straw(const vec3& top, const vec3& down, const vec3& out, float reach, float wide, const vec3& color, float lift)
	{
		const vec3 side = Unit(cross(down, out) + down * R(-0.25f, 0.25f) + out * R(-0.5f, 0.5f)) * wide, bent = side * R(-1.3f, 1.3f);
		const uint32_t first = (uint32_t)To.Vertices.size();
		for (int i = 0; i < 3; i++)
		{
			const float t = i * 0.5f;
			const vec3 p = top + down * (reach * t) + out * (lift * t * t) + bent * t;
			for (float s : { -0.5f, 0.5f })
				To.Add(p + side * (s * (1.0f - 0.65f * t)), Unit(out + side * (s * 0.5f / wide) + down * (0.35f * t)), vec4(color * (0.5f + 0.5f * t), 0.0f), Bare(0.55f + 0.45f * t));
		}
		To.Indices.insert(To.Indices.end(), { first, first + 1, first + 2, first + 1, first + 3, first + 2, first + 2, first + 3, first + 4, first + 3, first + 5, first + 4 });
		To.Simple.insert(To.Simple.end(), { first, first + 1, first + 4, first + 1, first + 5, first + 4 });
	}
	vec3 StrawColor(const vec3& tone) { return tone * (R(0.62f, 1.3f) * (R() < 0.06f ? 0.55f : 1.0f)); }
	// Straw over a flat slope, in courses that overlap
	void Thatch(const std::vector<vec3>& slope, const vec3& n, const vec3& tone)
	{
		const vec3 down = Unit(Up * -1.0f + n * n.z), across = cross(n, down), o = slope[0];
		const uint32_t first = (uint32_t)To.Vertices.size(); // what is under it must not show
		for (const vec3& p : slope)
			To.Add(p + n * 2.5f, n, vec4(tone * 0.45f, 0.0f), Bare(0.6f));
		for (uint32_t i = 2; i < slope.size(); i++)
			Both({ first, first + i - 1, first + i });
		vec2 lo(1e30f), hi(-1e30f);
		for (const vec3& p : slope)
		{
			const vec2 q(dot(p - o, across), dot(p - o, down));
			lo = vec2(std::min(lo.x, q.x), std::min(lo.y, q.y));
			hi = vec2(std::max(hi.x, q.x), std::max(hi.y, q.y));
		}
		for (float d = hi.y - 2.0f; d > lo.y - 2.0f; d -= 13.0f)
			for (float s = lo.x; s < hi.x + 5.0f; s += 2.5f)
			{
				const vec3 p = o + across * (s + R(-3.0f, 3.0f)) + down * (d + R(-5.0f, 5.0f));
				if (Inside(slope, n, p))
					Straw(p - down * 22.0f + n * R(2.5f, 4.5f), down, n, R(26.0f, 44.0f), R(2.0f, 4.4f), StrawColor(tone), R(1.0f, 6.5f));
			}
	}
	static bool Inside(const std::vector<vec3>& polygon, const vec3& n, const vec3& p)
	{
		bool left = false, right = false;
		for (size_t i = 0; i < polygon.size(); i++)
		{
			const float side = dot(cross(polygon[(i + 1) % polygon.size()] - polygon[i], p - polygon[i]), n);
			left |= side > 1.0f;
			right |= side < -1.0f;
		}
		return !(left && right);
	}
	// Each tile on its own: some have slipped, a few are gone
	void Tiles(const std::vector<vec3>& slope, const vec3& n)
	{
		const vec3 down = Unit(Up * -1.0f + n * n.z), across = cross(n, down), o = slope[0];
		vec2 lo(1e30f), hi(-1e30f);
		for (const vec3& p : slope)
		{
			const vec2 q(dot(p - o, across), dot(p - o, down));
			lo = vec2(std::min(lo.x, q.x), std::min(lo.y, q.y));
			hi = vec2(std::max(hi.x, q.x), std::max(hi.y, q.y));
		}
		int row = 0;
		for (float d = hi.y + 4.0f; d > lo.y; d -= 19.0f, row++)
			for (float s = std::floor(dot(o + across * lo.x, across) / 23.0f) * 23.0f - dot(o, across) + (row % 2) * 11.5f; s < hi.x + 12.0f; s += 23.0f)
			{
				vec3 p = o + across * s + down * (d - 9.0f);
				if (!Inside(slope, n, p) || R() < 0.012f)
					continue;
				const float slip = R() < 0.05f ? R(3.0f, 11.0f) : R(-0.8f, 0.8f), turn = R(-0.045f, 0.045f) * (slip > 2.0f ? 5.0f : 1.0f), up = R(1.6f, 2.6f), moss = Ramp(0.15f, 0.65f, NaturalRock::Noise(p * 0.012f) + 0.5f * NaturalRock::Noise(p * 0.05f) + R(-0.2f, 0.2f));
				const vec3 way = Unit(down + across * turn), side = cross(way, n) * -1.0f, tint = mix(vec3(R(0.72f, 1.12f)), vec3(0.42f, 0.62f, 0.26f), moss * 0.75f);
				const int c = (int)(R() * 3.99f), r = (int)(R() * 2.99f) + 1;
				const float u0 = (r % 2 ? 0.15f : 0.04f) + 0.245f * c, v0 = 0.205f + 0.255f * (r - 1);
				const uint32_t first = (uint32_t)To.Vertices.size();
				p += way * (9.0f + slip);
				for (int i = 0; i <= 4; i++)
					for (int k = 0; k <= 4; k++)
					{
						const float x = k * 0.5f - 1.0f, t = i * 0.25f, end = 1.0f - 0.32f * x * x; // round below, arched across
						const vec3 q = p - way * (27.0f * (1.0f - t * end)) + side * (x * 11.9f) + n * (up + 2.6f * t + 2.4f * (1.0f - x * x));
						To.Add(q, Unit(n + side * (x * 0.42f) + way * (i == 4 ? 0.9f : 0.05f)), vec4(tint * (i < 2 ? 0.7f : 1.0f), 0.0f), vec2(u0 + 0.235f * (x * 0.5f + 0.5f), v0 + 0.245f * t * end));
					}
				for (int k = 0; k <= 4; k++) // its thickness
				{
					const vec3 q = To.Vertices[first + 20 + k].Position;
					To.Add(q, way, vec4(tint * 0.45f, 0.0f), vec2(u0 + 0.05f * k, v0 + 0.2f));
					To.Add(q - n * 3.4f, way, vec4(tint * 0.3f, 0.0f), vec2(u0 + 0.05f * k, v0 + 0.22f));
				}
				To.Lattice(first, 4, 4, 2, 2);
				for (uint32_t k = 0; k < 4; k++)
				{
					const uint32_t e = first + 25 + k * 2;
					Both({ e, e + 2, e + 1, e + 2, e + 3, e + 1 });
				}
			}
	}
	void Ridge(const vec3& a, const vec3& b, bool straw, const vec3& tone)
	{
		const vec3 way = Unit(b - a), side = Unit(cross(way, Up));
		const float l = length(b - a);
		if (straw)
		{
			Turn({ vec4(a - way * 4.0f, 6.5f), vec4(mix(a, b, 0.5f) + Up * 1.5f, 7.5f), vec4(b + way * 4.0f, 6.5f) }, 10, Plain, tone * 0.6f, 1.6f, 0.8f);
			for (float d = 0.0f; d < l; d += 2.6f)
				for (float s : { -1.0f, 1.0f })
				{
					const vec3 out = Unit(Up + side * (s * 0.7f)), down = Unit(side * s - Up * 0.75f + way * R(-0.2f, 0.2f));
					Straw(a + way * (d + R(-2.0f, 2.0f)) + Up * R(6.0f, 8.5f), down, out, R(20.0f, 32.0f), R(4.0f, 7.0f), StrawColor(tone), R(0.0f, 3.0f));
				}
			for (float d = 24.0f; d < l - 10.0f; d += 52.0f) // held down by crossed sticks
				for (float s : { -1.0f, 1.0f })
					Pole(a + way * (d - s * 6.0f) - side * (s * 26.0f) - Up * 10.0f, a + way * (d + s * 6.0f) + side * (s * 13.0f) + Up * 25.0f, 1.7f, 1.3f);
			return;
		}
		for (float d = 0.0f; d < l; d += 21.0f) // half-round tiles, each over the end of the one before
		{
			const vec3 p = a + way * d + Up * R(1.0f, 2.2f), q = p + way * std::min(26.0f, l - d + 5.0f);
			Turn({ vec4(p, 10.5f), vec4(q, 8.6f), vec4(q, 6.5f) }, 12, vec4(0.16f, 0.2f, 0.48f, 0.008f), vec3(R(0.7f, 1.1f)));
		}
	}
	void Leaves(const std::vector<vec3>& along, float size, const vec3& green, int each)
	{
		for (const vec3& p : along)
			for (int i = 0; i < each; i++)
			{
				To.Look = Bare(R(0.6f, 1.0f));
				const vec3 out = Unit(Scatter(Chance) + Up * 0.1f);
				To.Leaf(p + out * 1.5f, Unit(out - Up * 0.4f), Unit(Up + out * 0.5f), size * R(0.7f, 1.3f), 0.75f, true, green * R(0.7f, 1.3f), 0.5f, R(0.6f, 1.0f));
			}
	}

	// Any surface that bends: at(s, t) from 0 to 1 each way, seen from the side of cross(along s, along t)
	void Fold(int rows, int columns, const std::function<vec3(float s, float t)>& at, const std::function<vec2(float s, float t)>& uv, const std::function<vec3(float s, float t)>& tint, int skip = 2)
	{
		const uint32_t first = (uint32_t)To.Vertices.size();
		for (int i = 0; i <= rows; i++)
			for (int k = 0; k <= columns; k++)
			{
				const float s = (float)i / rows, t = (float)k / columns, d = 0.004f;
				const vec3 n = cross(at(std::min(s + d, 1.0f), t) - at(std::max(s - d, 0.0f), t), at(s, std::min(t + d, 1.0f)) - at(s, std::max(t - d, 0.0f)));
				To.Add(at(s, t), Unit(n * 1000.0f), vec4(tint(s, t), -Metal), uv(s, t));
			}
		To.Lattice(first, rows, columns, rows % skip ? 1 : skip, columns % skip ? 1 : skip);
	}
	// A bar whose section is a line of points, each with the way it faces
	struct Edge { vec3 At, Out; };
	void Extrude(const vec3& a, const vec3& b, const std::vector<Edge>& section, const vec3& tint, float unit, float dent = 0.0f)
	{
		const uint32_t first = (uint32_t)To.Vertices.size();
		const int parts = dent > 0.0f ? std::max((int)(length(b - a) / 45.0f), 1) : 1, last = (int)section.size() - 1;
		const float u0 = R(), v0 = R();
		for (int i = 0; i <= parts; i++)
		{
			float across = 0.0f;
			for (int k = 0; k <= last; k++)
			{
				if (k) across += length(section[k].At - section[k - 1].At);
				vec3 p = mix(a, b, (float)i / parts) + section[k].At;
				if (dent > 0.0f && k && k < last) p += section[k].Out * (dent * NaturalRock::Noise(p * 0.021f));
				To.Add(p, section[k].Out, vec4(tint, -Metal), vec2(u0 + across * unit, v0 + length(b - a) * unit * i / parts));
			}
		}
		To.Lattice(first, parts, last, 1, 1);
	}
	// Around a rectangle with round corners; profile = how far out of it, how high above it
	void Frame(const vec3& at, const vec3& x, const vec3& y, float w, float h, float corner, const std::vector<vec2>& profile, const vec3& tint, float unit, int round = 4)
	{
		const vec3 n = Unit(cross(x, y));
		const uint32_t first = (uint32_t)To.Vertices.size();
		const int last = (int)profile.size() - 1, sides = 4 * (round + 1);
		for (int i = 0; i <= last; i++)
		{
			const vec2 step = profile[std::min(i + 1, last)] - profile[std::max(i - 1, 0)], face = step * (1.0f / std::max(length(step), 0.001f));
			for (int k = 0; k <= sides; k++)
			{
				const int c = (k % sides) / (round + 1);
				const float a = 1.5707963f * (c + (float)((k % sides) % (round + 1)) / round), r = std::max(corner + profile[i].x, 0.0f);
				const vec3 out = x * std::cos(a) + y * std::sin(a), p = at + x * ((c == 0 || c == 3 ? 1.0f : -1.0f) * (w - corner)) + y * ((c < 2 ? 1.0f : -1.0f) * (h - corner)) + out * r + n * profile[i].y;
				To.Add(p, Unit(n * -face.x + out * face.y), vec4(tint, -Metal), unit == 0.0f ? Bare(0.9f) : vec2(dot(p - at, x), dot(p - at, y) + profile[i].y * 1.5f) * unit);
			}
		}
		To.Lattice(first, last, sides, 1, 1);
	}
	void Bolt(const vec3& at, const vec3& n, float r, const vec3& tint) // only seen from near
	{
		const vec3 x = Unit(cross(n, vec3(0.31f, 0.83f, 0.46f))), y = cross(n, x);
		const uint32_t first = To.Add(at + n * (r * 0.62f), n, vec4(tint, 0.0f), Bare(1.0f));
		for (int k = 0; k < 6; k++)
		{
			const vec3 out = x * std::cos(k * 1.0472f) + y * std::sin(k * 1.0472f);
			To.Add(at + out * (r * 0.75f) + n * (r * 0.45f), Unit(out + n), vec4(tint, 0.0f), Bare(1.0f));
			To.Add(at + out * r - n * 0.3f, out, vec4(tint * 0.5f, 0.0f), Bare(0.6f));
		}
		for (uint32_t k = 0; k < 6; k++)
		{
			const uint32_t a = first + 1 + k * 2, b = first + 1 + (k + 1) % 6 * 2;
			To.Indices.insert(To.Indices.end(), { first, a, b, a, a + 1, b, b, a + 1, b + 1 });
		}
	}
	void Cable(const vec3& a, const vec3& b, float sag, float r, const vec3& tint, int parts = 12) // hangs between the two
	{
		std::vector<vec4> path;
		const vec3 side = Scatter(Chance) * (sag * 0.35f);
		for (int i = 0; i <= parts; i++)
		{
			const float t = (float)i / parts;
			path.push_back(vec4(mix(a, b, t) + (side - Up * sag) * (4.0f * t * (1.0f - t)), r));
		}
		Turn(path, 6, Plain, tint);
	}

	// ---- what a homestead is made of

	void HutWall(const vec3& foot, float r, const std::function<float(float)>& tall, const vec4& skin, const vec3& tint, bool ruined)
	{
		const int sides = 56, rows = 12;
		for (int face = 0; face < (ruined ? 3 : 1); face++) // outside; and where one looks in, the inside and the top of it
		{
			const uint32_t first = (uint32_t)To.Vertices.size();
			for (int i = 0; i <= (face == 2 ? 1 : rows); i++)
				for (int k = 0; k <= sides; k++)
				{
					const float a = 6.2831853f * k / sides, top = tall(a), h = face == 2 ? 1.0f : (float)i / rows, z = -14.0f + (top + 14.0f) * h, up = z / 160.0f;
					const vec3 out(std::cos(a), std::sin(a), 0.0f), p0 = foot + out * ((face == 1 || (face == 2 && i)) ? r - 13.0f : r * (1.05f - 0.07f * up)) + Up * z;
					const float bump = 2.2f * NaturalRock::Noise(p0 * 0.055f) + 1.0f * NaturalRock::Noise(p0 * 0.17f);
					float dark = Ramp(-6.0f, 34.0f, z) * 0.45f + 0.55f;
					if (ruined) dark *= mix(1.0f, 0.16f, Ramp(-0.15f, 0.45f, NaturalRock::Noise(p0 * 0.016f + vec3(5.0f)) + h * 0.45f)); // soot
					else dark *= 1.0f - 0.5f * Ramp(top - 34.0f, top - 4.0f, z); // under the eaves
					const vec3 n = face == 2 ? Up : out * (face == 1 ? -1.0f : 1.0f);
					To.Add(p0 + out * bump, n, vec4(tint * dark, 0.0f), vec2(skin.x + std::round(6.2831853f * r * skin.w) * k / sides, z * skin.w + (face == 2 ? 0.1f * i : 0.0f)));
				}
			To.Lattice(first, face == 2 ? 1 : rows, sides, face == 2 ? 1 : 2, 2);
		}
	}
	// The same with a doorway in it, for one to walk in. in = how far its inner face is from the middle, top = how high that goes, within = its colour (black = not seen)
	struct Shell { float Door, Gap, Lintel; vec2 Unit; float Rough; };
	void HutShell(const vec3& foot, float r, const std::function<float(float)>& tall, float in, float top, const Shell& k, const vec3& tint, const vec3& within, bool ruined)
	{
		const float turns = std::max(std::round(6.2831853f * r * k.Unit.x), 1.0f);
		const bool inside = within.x > 0.0f;
		auto point = [&](float a, float z, bool inner, const vec3& n, float extra)
		{
			const float up = z / 160.0f, t = tall(a);
			const vec3 out(std::cos(a), std::sin(a), 0.0f), p = foot + out * (inner ? in : r * (1.05f - 0.07f * up)) + Up * z;
			const float bump = k.Rough * (2.2f * NaturalRock::Noise(p * 0.055f) + NaturalRock::Noise(p * 0.17f));
			float dark = Ramp(-6.0f, 34.0f, z) * (inner ? 0.25f : 0.45f) + (inner ? 0.75f : 0.55f);
			if (ruined) dark *= mix(1.0f, 0.16f, Ramp(-0.15f, 0.45f, NaturalRock::Noise(p * 0.016f + vec3(5.0f)) + z / t * 0.45f)); // soot
			else dark *= 1.0f - 0.5f * Ramp(t - 34.0f, t - 4.0f, z); // under the eaves
			To.Add(p + out * bump, n.z > 5.0f ? out * (inner ? -1.0f : 1.0f) : n, vec4((inner && inside ? within : tint) * dark, 0.0f), vec2(turns * a / 6.2831853f + extra, z * k.Unit.y));
		};
		auto patch = [&](float a0, float a1, int sides, int rows, bool inner, float from)
		{
			const uint32_t first = (uint32_t)To.Vertices.size();
			for (int i = 0; i <= rows; i++)
				for (int s = 0; s <= sides; s++)
				{
					const float a = mix(a0, a1, (float)s / sides), high = inner && !ruined ? top : tall(a);
					point(a, mix(std::min(from, high), high, (float)i / rows), inner, Up * 9.0f, 0.0f);
				}
			To.Lattice(first, rows, sides, rows % 2 ? 1 : 2, sides % 2 ? 1 : 2);
		};
		const float a0 = k.Door + k.Gap, a1 = k.Door - k.Gap + 6.2831853f;
		for (bool inner : { false, true })
		{
			if (inner && !inside) break;
			patch(a0, a1, 52, 12, inner, -14.0f);
			if (tall(k.Door) > k.Lintel) patch(k.Door - k.Gap, a0, 4, 2, inner, k.Lintel);
		}
		for (float a : { a0, a1 }) // the sides of the doorway
		{
			const uint32_t first = (uint32_t)To.Vertices.size();
			const vec3 n = vec3(-std::sin(a), std::cos(a), 0.0f) * (a == a0 ? -1.0f : 1.0f);
			for (int i = 0; i <= 6; i++)
				for (bool inner : { false, true })
					point(a, mix(-14.0f, std::min(k.Lintel, tall(a)), i / 6.0f), inner, n, inner ? 13.0f * k.Unit.x : 0.0f);
			To.Lattice(first, 6, 1, 2, 1);
		}
		if (ruined) // the top of it
		{
			const uint32_t first = (uint32_t)To.Vertices.size();
			for (bool inner : { false, true })
				for (int s = 0; s <= 52; s++) { const float a = mix(a0, a1, s / 52.0f); point(a, tall(a), inner, Up, 0.0f); To.Vertices.back().UV.y += inner ? 0.1f : 0.0f; }
			To.Lattice(first, 1, 52, 1, 2);
		}
	}
	// What one sees of a round roof from below. in = where the wall meets it
	void HutRoof(const vec3& foot, float r, float in, float eaves, float tip, const vec3& tone)
	{
		auto at = [&](float a, float q, float under) { return foot + vec3(std::cos(a) * q, std::sin(a) * q, tip - (tip - eaves) * q / r - under); };
		const uint32_t first = (uint32_t)To.Vertices.size();
		for (int i = 0; i <= 6; i++)
			for (int k = 0; k <= 40; k++)
			{
				const float a = k * 0.1570796f, q = mix(2.0f, in + 8.0f, i / 6.0f);
				To.Add(at(a, q, 5.0f), Unit(vec3(-std::cos(a) * (tip - eaves), -std::sin(a) * (tip - eaves), -r)), vec4(tone * (0.30f + 0.35f * i / 6.0f), 0.0f), Bare(0.5f));
			}
		To.Lattice(first, 6, 40, 2, 2);
		for (int i = 0; i < 700; i++)
		{
			const float a = R(0.0f, 6.2831853f), q = (in + 6.0f) * std::sqrt(R(0.03f, 1.0f));
			const vec3 p = at(a, q, 5.5f), n = Unit(vec3(-std::cos(a) * (tip - eaves), -std::sin(a) * (tip - eaves), -r));
			Straw(p, Unit(at(a, q + 1.0f, 5.5f) - p), n, R(14.0f, 26.0f), R(1.0f, 2.2f), StrawColor(tone) * (0.35f + 0.4f * q / in), R(0.5f, 3.0f));
		}
		for (int i = 0; i < 12; i++)
		{
			const float a = i * 0.5235988f + 0.26f;
			Pole(at(a, in + 4.0f, 9.0f), at(a, 4.0f, 9.0f), 2.8f, 2.0f, OldOak * 0.8f, 0.01f);
		}
		for (float q : { in - 1.0f, in * 0.5f }) // what holds them together
		{
			std::vector<vec4> ring;
			for (int k = 0; k <= 24; k++) ring.push_back(vec4(at(k * 0.2617994f, q, 12.5f), 1.7f));
			Turn(ring, 7, Plank(0.3f), OldOak * 0.8f);
		}
	}
	void Cone(const vec3& foot, float r, float eaves, float tip, const vec3& tone)
	{
		const float slope = length(vec2(r, tip - eaves));
		Turn({ vec4(foot + Up * (eaves - 5.0f), r - 14.0f), vec4(foot + Up * (eaves - 4.0f), r - 1.0f), vec4(foot + Up * (eaves + 3.0f), r - 1.0f), vec4(foot + Up * ((eaves + tip) * 0.5f), r * 0.51f), vec4(foot + Up * tip, 3.0f) }, 40, Plain, tone * 0.45f, 0.0f, 0.5f);
		for (float d = -4.0f; d < slope; d += 12.0f)
		{
			const float t = clamp(d / slope, 0.0f, 1.0f), radius = r * (1.0f - t);
			const int count = std::max((int)(radius * 6.2831853f / 2.3f), 14);
			for (int i = 0; i < count; i++)
			{
				const float a = (i + R(-0.8f, 0.8f)) * 6.2831853f / count;
				const vec3 out(std::cos(a), std::sin(a), 0.0f), down = Unit(out * r - Up * (tip - eaves)), n = Unit(out * (tip - eaves) + Up * r);
				const vec3 p = foot + Up * mix(eaves, tip, t) + out * radius + down * R(-5.0f, 5.0f);
				Straw(p - down * std::min(24.0f, slope - d + 6.0f) + n * R(1.0f, 3.5f), d < 4.0f ? Unit(down - Up * 0.25f) : down, n, R(24.0f, 44.0f) + (d < 4.0f ? R(0.0f, 10.0f) : 0.0f), R(2.0f, 4.2f), StrawColor(tone), R(1.0f, 6.0f));
			}
		}
		for (int i = 0; i < 40; i++) // the knot on top
		{
			const float a = i * 2.4f;
			const vec3 out(std::cos(a), std::sin(a), 0.0f);
			Straw(foot + Up * (tip + 15.0f) + out * 2.0f, Unit(out * R(0.3f, 0.6f) - Up), out, R(22.0f, 34.0f), 5.0f, StrawColor(tone * 1.1f), 3.0f);
		}
		To.Look = Bare(0.9f);
		To.Tube({ vec4(foot + Up * (tip + 4.0f), 6.5f), vec4(foot + Up * (tip + 7.0f), 7.2f), vec4(foot + Up * (tip + 10.0f), 6.2f) }, 10, Hemp, 0.0f);
	}
	static constexpr float DoorHalf = 24.5f; // half of what it leaves free: a Nali is 48 across
	void DoorFrame(const vec3& foot, const vec3& out, float tall, const vec3& tint)
	{
		const vec3 side(-out.y, out.x, 0.0f);
		for (float s : { -1.0f, 1.0f })
			Beam(foot + side * (s * (DoorHalf + 3.6f)) + out * 2.0f - Up * 6.0f, foot + side * (s * (DoorHalf + 3.2f)) - out * 1.0f + Up * (tall + 5.0f), out, 7.0f, 15.0f, tint * 0.9f);
		Beam(foot + side * -(DoorHalf + 9.0f) + Up * (tall + 4.0f), foot + side * (DoorHalf + 9.0f) + Up * (tall + 4.0f), out, 8.0f, 16.0f, tint * 0.9f);
	}
	void DoorLeaf(const vec3& foot, const vec3& out, float tall, const vec3& tint)
	{
		const vec3 side(-out.y, out.x, 0.0f);
		const float wide = DoorHalf * 2.0f / 5.0f;
		for (int i = 0; i < 5; i++)
			Beam(foot + side * (wide * (i - 2.0f)) + Up * 1.5f, foot + side * (wide * (i - 2.0f)) + Up * (tall - R(0.5f, 2.0f)), out, wide - 0.3f, 2.4f, tint * R(0.8f, 1.1f));
		for (float h : { 0.18f, 0.80f })
			for (float s : { -1.0f, 1.0f })
				Beam(foot + side * (1.0f - DoorHalf) + Up * (tall * h) + out * (s * 1.9f), foot + side * (DoorHalf - 1.0f) + Up * (tall * h) + out * (s * 1.9f), out * s, 6.5f, 1.5f, tint * 0.7f);
		for (float s : { -1.0f, 1.0f }) // a ring to pull
		{
			std::vector<vec4> ring;
			for (int k = 0; k <= 10; k++) ring.push_back(vec4(foot - side * (DoorHalf - 6.0f) + side * (2.3f * std::sin(k * 0.6283f)) + Up * (tall * 0.5f - 2.3f + 2.3f * std::cos(k * 0.6283f)) + out * (s * 2.0f), 0.35f));
			Turn(ring, 5, Plain, Iron * 1.6f);
		}
	}
	// Cloth over a box: down on the sides too. x = along it, half its size each way
	void Blanket(const vec3& top, const vec3& x, const vec3& y, float along, float across, float drop, const std::function<vec3(float, float)>& dye)
	{
		const float seed = R(0.0f, 50.0f);
		Fold(30, 34, [=](float s, float t)
		{
			const float q = (0.5f - s) / 0.33f, over = std::max((std::abs(q) - 1.0f) / 0.515f, 0.0f), a = along * (2.0f * t - 1.0f), wave = 0.6f * std::sin(a * 0.23f + seed) + 0.4f * std::sin(a * 0.51f + 2.0f * seed);
			const float b = q > 0.0f ? 1.0f : -1.0f, side = std::min(std::abs(q), 1.0f) * across + over * (2.8f + 0.9f * wave);
			const vec3 p = x * a + y * (b * side);
			return top + p + Up * (1.0f + 0.5f * NaturalRock::Noise(p * 0.09f + vec3(seed)) - over * drop * (1.0f + 0.12f * wave));
		}, [=](float s, float t) { return vec2(s * 1.4f, t * 1.6f); }, dye);
	}
	// Filled with straw or feathers, with the dent of who lay on it. x = along it, half its size each way. Its skin is cloth
	void Cushion(const vec3& o, const vec3& x, const vec3& y, float along, float across, float thick, const vec3& tint)
	{
		for (float side : { 1.0f, -1.0f })
			Fold(12, 16, [=](float s, float t) { const float u = 2.0f * s - 1.0f, v = 2.0f * t - 1.0f, full = std::pow(std::max((1.0f - u * u * u * u) * (1.0f - v * v * v * v), 0.0f), 0.45f), dent = 0.22f * thick * std::exp(-4.0f * (u * u + v * v)); return o + x * (along * u) + y * (across * v) + Up * (thick * 0.5f + side * (thick * 0.5f * full) - (side > 0.0f ? dent : 0.0f)); }, [=](float s, float t) { return vec2(s * along / 30.0f, t * across / 37.0f); }, [=](float, float) { return tint; });
	}
	void Ball(const vec3& p, float r, const vec3& color) { Turn({ vec4(p - Up * r, 0.1f), vec4(p - Up * (r * 0.87f), r * 0.5f), vec4(p - Up * (r * 0.5f), r * 0.87f), vec4(p, r), vec4(p + Up * (r * 0.5f), r * 0.87f), vec4(p + Up * (r * 0.87f), r * 0.5f), vec4(p + Up * (r * 0.96f), 0.1f) }, r < 2.5f ? 8 : 12, Plain, color, r * 0.05f); }
	void Candle(const vec3& foot, float tall, bool lit)
	{
		Turn({ vec4(foot, 1.7f), vec4(foot + Up * 0.5f, 2.7f), vec4(foot + Up * 1.0f, 2.9f), vec4(foot + Up * 0.6f, 2.5f), vec4(foot + Up * 0.5f, 0.1f) }, 12, Plain, Clay * 0.8f);
		Turn({ vec4(foot + Up * 0.5f, 1.3f), vec4(foot + Up * 1.2f, 0.9f), vec4(foot + Up * (tall - 0.3f), 0.8f), vec4(foot + Up * tall, 0.6f), vec4(foot + Up * (tall - 0.3f), 0.1f) }, 8, Plain, vec3(0.62f, 0.55f, 0.40f), 0.15f, 1.0f);
		Turn({ vec4(foot + Up * (tall - 0.3f), 0.12f), vec4(foot + Up * (tall + 0.6f), 0.1f) }, 4, Plain, vec3(0.01f));
		if (!lit) return;
		Metal = 2.0f;
		Turn({ vec4(foot + Up * (tall + 0.3f), 0.1f), vec4(foot + Up * (tall + 0.9f), 0.5f), vec4(foot + Up * (tall + 1.5f), 0.45f), vec4(foot + Up * (tall + 2.9f), 0.04f) }, 7, Plain, vec3(3.4f, 2.0f, 0.62f));
		Metal = 0.0f;
	}
	void Mat(const vec3& o, const vec3& x, const vec3& y, float along, float across) // of reeds
	{
		const int count = (int)(along * 2.0f / 1.5f);
		for (int i = 0; i < count; i++)
		{
			const float u = along * (2.0f * (i + 0.5f) / count - 1.0f);
			Turn({ vec4(o + x * u - y * (across + R(-1.5f, 1.5f)) + Up * 0.7f, 0.8f), vec4(o + x * u + Up * R(0.6f, 1.1f), 0.85f), vec4(o + x * u + y * (across + R(-1.5f, 1.5f)) + Up * 0.7f, 0.8f) }, 5, Plain, (i / 5 % 3 == 1 ? vec3(0.20f, 0.10f, 0.05f) : Hay) * R(0.6f, 0.95f));
		}
	}
	void Herbs(const vec3& top, int kind) // a bundle that hangs to dry
	{
		const vec3 end = top - Up * R(8.0f, 14.0f);
		Turn({ vec4(top, 0.3f), vec4(end, 0.4f) }, 4, Plain, Hemp);
		for (int k = 0; k < 14; k++)
		{
			To.Look = Bare(0.9f);
			To.Leaf(end, Unit(Scatter(Chance) * 0.45f - Up), Unit(Scatter(Chance) + Up * 0.2f), R(11.0f, 18.0f), 0.2f, false, mix(vec3(0.18f, 0.21f, 0.09f), vec3(0.32f, 0.16f, 0.12f), kind % 2 ? R() : 0.2f * R()), 0.0f, 0.8f);
		}
	}
	void Window(const vec3& at, const vec3& out, const vec3& up, const vec3& tint, bool lit)
	{
		const vec3 side = cross(up, out);
		const float w = 17.0f, h = 21.0f;
		for (float s : { -1.0f, 1.0f })
		{
			Beam(at + side * (s * w) - up * (h + 3.0f) + out * 1.0f, at + side * (s * w) + up * (h + 3.0f) + out * 1.0f, out, 6.0f, 7.0f, tint * 0.8f);
			for (int i = 0; i < 2; i++) // shut, but for a gap in the middle
				Beam(at + side * (s * (4.3f + i * 7.3f)) - up * h + out * (2.6f + 0.8f * (1 - i)), at + side * (s * (4.3f + i * 7.3f)) + up * h + out * (2.6f + 0.8f * (1 - i)), out, 7.2f, 1.8f, tint * R(0.8f, 1.2f));
			Beam(at + side * (s * 2.0f) + up * 10.0f + out * 5.2f, at + side * (s * 15.0f) + up * 10.0f + out * 3.6f, out, 4.0f, 1.4f, tint * 0.65f);
			Beam(at + side * (s * 2.0f) - up * 10.0f + out * 5.2f, at + side * (s * 15.0f) - up * 10.0f + out * 3.6f, out, 4.0f, 1.4f, tint * 0.65f);
		}
		Beam(at - side * (w + 7.0f) + up * (h + 4.0f) + out * 1.5f, at + side * (w + 7.0f) + up * (h + 4.0f) + out * 1.5f, out, 7.0f, 9.0f, tint * 0.8f);
		Beam(at - side * (w + 8.0f) - up * (h + 4.0f) + out * 3.0f, at + side * (w + 8.0f) - up * (h + 4.0f) + out * 3.0f, out, 6.0f, 13.0f, tint * 0.8f);
		const uint32_t f = (uint32_t)To.Vertices.size();
		const vec3 glow = lit ? vec3(2.4f, 0.95f, 0.2f) : vec3(0.01f);
		for (int k = 0; k < 4; k++)
			To.Add(at + side * ((k & 1 ? 1.0f : -1.0f) * w) + up * ((k & 2 ? 1.0f : -1.0f) * h) + out * 0.8f, out, vec4(glow, 0.0f), Bare(1.0f));
		Both({ f, f + 1, f + 2, f + 1, f + 3, f + 2 });
	}
	void Lantern(const vec3& at) // hangs from there
	{
		const uint32_t first = (uint32_t)To.Vertices.size();
		Turn({ vec4(at, 0.4f), vec4(at - Up * 9.0f, 0.4f) }, 4, Plain, Iron);
		Turn({ vec4(at - Up * 9.0f, 0.6f), vec4(at - Up * 13.0f, 5.0f), vec4(at - Up * 14.0f, 5.0f) }, 6, Plain, Iron * 1.5f);
		Turn({ vec4(at - Up * 14.0f, 3.6f), vec4(at - Up * 23.0f, 3.9f) }, 6, Plain, vec3(6.0f, 2.6f, 0.6f), 0.0f, 1.0f);
		Turn({ vec4(at - Up * 23.0f, 5.0f), vec4(at - Up * 25.0f, 4.6f), vec4(at - Up * 25.0f, 0.1f) }, 6, Plain, Iron * 1.5f);
		for (int k = 0; k < 6; k++)
		{
			const vec3 out(std::cos(k * 1.0472f), std::sin(k * 1.0472f), 0.0f);
			Turn({ vec4(at - Up * 14.0f + out * 4.2f, 0.45f), vec4(at - Up * 23.0f + out * 4.4f, 0.45f) }, 4, Plain, Iron);
		}
		To.Whole.push_back({ first, (uint32_t)To.Vertices.size() });
	}
	void Pot(const vec3& foot, float size, const vec3& tint, int shape)
	{
		static const float profiles[3][8][2] = { // height, radius
			{ { 0.0f, 0.30f }, { 0.12f, 0.44f }, { 0.42f, 0.56f }, { 0.72f, 0.46f }, { 0.88f, 0.26f }, { 1.0f, 0.34f }, { 0.98f, 0.27f }, { 0.6f, 0.2f } },
			{ { 0.0f, 0.36f }, { 0.1f, 0.44f }, { 0.35f, 0.50f }, { 0.6f, 0.53f }, { 0.68f, 0.58f }, { 0.72f, 0.56f }, { 0.68f, 0.48f }, { 0.3f, 0.4f } },
			{ { 0.0f, 0.18f }, { 0.2f, 0.34f }, { 0.55f, 0.36f }, { 0.85f, 0.18f }, { 1.05f, 0.13f }, { 1.2f, 0.18f }, { 1.19f, 0.12f }, { 0.9f, 0.1f } } };
		std::vector<vec4> path;
		for (const auto& p : profiles[shape % 3])
			path.push_back(vec4(foot + Up * (p[0] * size), p[1] * size));
		Turn(path, 18, vec4(R(), 1.0f, R(), 0.011f), mix(tint, vec3((tint.x + tint.y + tint.z) / 3.0f), 0.55f) * R(3.6f, 5.4f), size * 0.02f);
	}
	void Barrel(const vec3& foot, float size)
	{
		std::vector<vec4> path;
		for (int i = 0; i <= 6; i++)
			path.push_back(vec4(foot + Up * (size * i / 6.0f), size * (0.30f + 0.075f * std::sin(3.14159f * i / 6.0f))));
		Turn(path, 20, vec4(0.0f, 2.0f, 0.0f, 0.012f), OldOak * 1.1f);
		Turn({ vec4(foot + Up * (size * 0.98f), size * 0.27f), vec4(foot + Up * (size * 0.97f), 0.1f) }, 14, vec4(0.0f, 1.0f, 0.1f, 0.02f), OldOak * 0.7f);
		for (float h : { 0.1f, 0.33f, 0.67f, 0.9f })
		{
			const float r = size * (0.305f + 0.075f * std::sin(3.14159f * h));
			Turn({ vec4(foot + Up * (size * h - 1.3f), r), vec4(foot + Up * (size * h - 1.2f), r + 0.7f), vec4(foot + Up * (size * h + 1.2f), r + 0.7f), vec4(foot + Up * (size * h + 1.3f), r) }, 20, Plain, Iron * 1.6f);
		}
	}
	void LogPile(const vec3& foot, const vec3& along, float wide, int courses, float reach, const vec3& tint) // the logs lie across "along"
	{
		const vec3 across(-along.y, along.x, 0.0f);
		float up = 0.0f;
		for (int c = 0; c < courses; c++)
		{
			const float r = 6.6f;
			for (float s = -wide * 0.5f + r + (c % 2) * r; s < wide * 0.5f - r * 0.5f; s += r * 2.02f)
			{
				const vec3 p = foot + along * s + Up * (r + up + R(-0.5f, 0.5f)) + across * R(-3.0f, 3.0f);
				Log(p - across * (reach * 0.5f), p + across * (reach * 0.5f) + along * R(-1.5f, 1.5f), r * R(0.8f, 1.06f), tint * R(0.7f, 1.2f));
			}
			up += r * 1.72f;
		}
		for (float s : { -1.0f, 1.0f })
			for (float d : { -0.32f, 0.32f })
				Pole(foot + along * (s * (wide * 0.5f + 3.0f)) + across * (d * reach) - Up * 8.0f, foot + along * (s * (wide * 0.5f + 5.0f)) + across * (d * reach) + Up * (up + 16.0f), 2.6f, 2.1f);
	}
	void Wattle(const std::vector<vec3>& posts, float tall) // sticks woven around posts
	{
		for (const vec3& p : posts)
			Pole(p - Up * 8.0f, p + Up * (tall + R(2.0f, 8.0f)) + Scatter(Chance) * 2.0f, 2.3f, 1.8f);
		for (float h = 3.0f; h < tall; h += 3.6f)
			for (size_t i = 0; i + 1 < posts.size(); i++)
			{
				const vec3 a = posts[i], b = posts[i + 1], side = Unit(cross(b - a, Up)) * ((i + (int)(h / 3.6f)) % 2 ? 2.7f : -2.7f);
				Turn({ vec4(a + side + Up * (h + R(-0.8f, 0.8f)), 1.5f), vec4(mix(a, b, 0.5f) + Up * (h + R(-0.8f, 0.8f)), 1.6f), vec4(b - side + Up * (h + R(-0.8f, 0.8f)), 1.4f) }, 5, Plank(R()), OldOak * R(0.6f, 1.25f));
			}
	}
	void Rails(const std::vector<vec3>& posts) // some of it is down
	{
		for (size_t i = 0; i < posts.size(); i++)
		{
			const bool down = R() < 0.18f;
			const vec3 top = posts[i] + Up * R(38.0f, 46.0f) + Scatter(Chance) * (down ? 22.0f : 4.0f);
			Pole(posts[i] - Up * 8.0f, top, 3.4f, 2.8f, OldOak, 0.02f);
			if (i + 1 < posts.size())
				for (float h : { 17.0f, 34.0f })
				{
					const float fall = R();
					if (fall < 0.12f) continue;
					Pole(posts[i] + Up * (h + R(-2.0f, 2.0f)), posts[i + 1] + Up * (fall < 0.3f ? 2.0f : h + R(-2.0f, 2.0f)), 2.2f, 1.9f, OldOak * R(0.8f, 1.2f), 0.03f);
				}
		}
	}
	void Flags(const vec3& a, const vec3& b, float sag) // prayers on a line
	{
		static const vec3 colors[5] = { vec3(0.42f, 0.09f, 0.06f), vec3(0.50f, 0.34f, 0.09f), vec3(0.10f, 0.19f, 0.30f), vec3(0.52f, 0.49f, 0.42f), vec3(0.13f, 0.24f, 0.11f) };
		std::vector<vec4> rope;
		const float l = length(b - a);
		const int parts = (int)(l / 22.0f) + 1;
		auto at = [&](float t) { return mix(a, b, t) - Up * (sag * 4.0f * t * (1.0f - t)); };
		for (int i = 0; i <= parts; i++)
			rope.push_back(vec4(at((float)i / parts), 0.55f));
		To.Look = Bare(0.9f);
		To.Tube(rope, 4, Hemp, 0.0f);
		const vec3 way = Unit(vec3(b.x - a.x, b.y - a.y, 0.0f)), out(-way.y, way.x, 0.0f);
		int n = 0;
		for (float d = 16.0f; d < l - 14.0f; d += 21.0f, n++)
		{
			const vec3 p = at(d / l), color = colors[n % 5] * R(0.7f, 1.15f);
			const float w = R(12.0f, 15.0f), h = R(14.0f, 21.0f), curl = R(-3.0f, 3.0f), torn = R() < 0.25f ? 0.6f : 1.0f;
			const uint32_t first = (uint32_t)To.Vertices.size();
			for (int i = 0; i <= 3; i++)
				for (int k = 0; k <= 3; k++)
				{
					const float s = k / 3.0f, t = i / 3.0f;
					To.Add(p + way * (s * w) + out * (curl * std::sin(s * 5.0f + d) * t) - Up * (h * t * (k == 3 ? torn : 1.0f)), out, vec4(color * (0.85f + 0.3f * std::sin(s * 6.0f + t * 2.0f + d) * t), 3.2f * t * t), Bare(1.0f));
				}
			To.Lattice(first, 3, 3, 3, 3);
		}
	}
	void Wheel(const vec3& middle, const vec3& axle, float r)
	{
		const vec3 x = Unit(cross(axle, vec3(0.1f, 0.2f, 0.97f))), y = cross(axle, x);
		const uint32_t first = (uint32_t)To.Vertices.size();
		for (int i = 0; i < 24; i++)
		{
			auto at = [&](int k, float q) { const float a = k * 0.2617994f; return middle + (x * std::cos(a) + y * std::sin(a)) * q; };
			Beam(at(i, r), at(i + 1, r), axle, 5.0f, 5.5f, OldOak);
			if (i % 3 == 0)
				Pole(middle, at(i, r), 1.9f, 1.6f);
		}
		Turn({ vec4(middle - axle * 6.0f, 4.0f), vec4(middle, 5.2f), vec4(middle + axle * 6.0f, 4.0f), vec4(middle + axle * 6.2f, 0.1f) }, 10, Plank(0.6f), OldOak * 0.8f);
		To.Whole.push_back({ first, (uint32_t)To.Vertices.size() });
	}
	void Heap(const vec3& foot, float r, float tall, const vec3& tone) // of hay
	{
		std::vector<vec4> path;
		for (int i = 0; i <= 6; i++)
			path.push_back(vec4(foot + Up * (tall * i / 6.0f - 4.0f), r * std::pow(1.0f - std::pow(i / 6.3f, 2.2f), 0.6f)));
		Turn(path, 24, Plain, tone * 0.5f, 5.0f, 0.6f);
		const int count = (int)(r * tall * 0.13f);
		for (int i = 0; i < count; i++)
		{
			const float h = std::pow((i + 0.5f) / count, 0.85f), a = i * 2.4f + R(), q = r * std::pow(std::max(1.0f - std::pow(h * 0.95f, 2.2f), 0.0f), 0.6f);
			const vec3 out = Unit(vec3(std::cos(a), std::sin(a), h * 0.9f));
			Straw(foot + vec3(out.x * q, out.y * q, h * tall) + out * 1.0f, Unit(Scatter(Chance) * 0.8f - Up + out * (0.6f * h)), out, R(16.0f, 32.0f), R(2.5f, 5.0f), StrawColor(tone), R(0.0f, 6.0f));
		}
	}
};

// Where all of it is handed in
struct NaturalPlants::Site
{
	std::vector<Seed>& Seeds;
	uint32_t Chance;
	UTexture* Steel = nullptr; // a skin that is not wood
	int Thing = -1; // what is made now belongs to it: NaturalPlants::Breaks
	bool Near = false; // and is only to be seen from near

	float R(float lo = 0.0f, float hi = 1.0f) { return lo + (hi - lo) * Random(Chance); }
	void Skip() { Chance = Chance * 1664525u + 1013904223u; } // as if something had been made
	void Apart(int thing, const std::function<void()>& what) // a thing by itself: what comes after it looks as if it were not there
	{
		const uint32_t was = Chance;
		const int whose = Thing;
		Thing = thing;
		Chance += (uint32_t)thing * 2654435761u;
		what();
		Chance = was;
		Thing = whose;
	}
	void Make(const vec3& at, UTexture* skin, const vec3& n, bool indoors, std::function<void(Craft&)> how)
	{
		Seed seed = { Seed::Made };
		seed.Where.Flat = seed.Where.Place = at;
		seed.Where.Normal = n;
		seed.Out = n;
		seed.Size = 90.0f;
		seed.Rough = 0;
		seed.Chance = (Chance = Chance * 1664525u + 1013904223u) | 1u;
		seed.Skin = skin;
		seed.Indoors = indoors;
		seed.Thing = Thing;
		seed.Near = Near;
		seed.Make = [how, steel = skin && skin == Steel](NaturalPlants& to, uint32_t& c) { Craft craft(to, c); craft.Grain = steel ? 1.0f / 190.0f : 0.0f; how(craft); };
		Seeds.push_back(std::move(seed));
	}
};
