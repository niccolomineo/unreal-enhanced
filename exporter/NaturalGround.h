#pragma once

#include "TerrainRefine.h"

// What the plants (NaturalGrowth.cpp) and the villages (NaturalVillage.cpp) share: the ground they stand on

static const float FaceCell = 48.0f;
static const vec3 Up(0.0f, 0.0f, 1.0f);

// The texture of an original plant, to read its colours and the relief of its bark
struct NaturalPlants::Skin
{
	int Width = 0, Height = 0;
	std::vector<vec4> Pixels; // w = 0 where it is see-through

	explicit Skin(UTexture* texture);
	float Bright(float u, float v) const // between the texels
	{
		float x = u * Width - 0.5f, y = v * Height - 0.5f;
		int x0 = (int)std::floor(x), y0 = (int)std::floor(y);
		auto at = [&](int i, int j) { const vec4& p = Pixels[(size_t)((j % Height + Height) % Height) * Width + clamp(i, 0, Width - 1)]; return p.x * 0.3f + p.y * 0.6f + p.z * 0.1f; };
		return mix(mix(at(x0, y0), at(x0 + 1, y0), x - x0), mix(at(x0, y0 + 1), at(x0 + 1, y0 + 1), x - x0), y - y0);
	}
	template<typename Test> vec3 Average(const Test& test) const
	{
		vec3 sum(0.0f);
		float count = 0.0f;
		for (const vec4& p : Pixels)
			if (p.w > 0.5f && test(p)) { sum += p.xyz(); count += 1.0f; }
		return count > 0.0f ? sum * (1.0f / count) : vec3(0.2f, 0.25f, 0.1f);
	}
};

inline uint64_t KeyOf(const vec3& p, float size)
{
	return ((uint64_t)((int)std::floor(p.x / size) & 0x1fffff) << 42) | ((uint64_t)((int)std::floor(p.y / size) & 0x1fffff) << 21) | (uint64_t)((int)std::floor(p.z / size) & 0x1fffff);
}

inline vec3 Unit(const vec3& v) { const float l = length(v); return l > 1e-5f ? v * (1.0f / l) : vec3(0.0f, 0.0f, 1.0f); }
inline float Ramp(float lo, float hi, float x) { const float t = clamp((x - lo) / (hi - lo), 0.0f, 1.0f); return t * t * (3.0f - 2.0f * t); }

struct NaturalPlants::Seed
{
	enum { Creeper, Vine, Fern, Bush, Tree, Reeds, Lilies, Copy, Weed, Fish, Stone, Log, Made } Kind;
	Spot Where;
	vec3 Out; // away from the wall beside it
	float Size;
	uint32_t Chance;
	int Rough;
	const Plant* Model = nullptr;
	std::function<void(NaturalPlants& to, uint32_t& chance)> Make = {}; // Made: something people built
	UTexture* Skin = nullptr;
	bool Indoors = false, Casts = true; // Casts: a shadow
	int Thing = -1; // of those that can break
	bool Near = false; // only to be seen from near
};

// The rock as it is now, found from any point near it
class NaturalPlants::Ground
{
public:
	struct Face { uint32_t Source, First; };
	const std::vector<NaturalTerrain::Source>& Rock;
	const TerrainRefine& Terrain;
	std::unordered_map<uint64_t, std::vector<Face>> Cells;
	std::vector<std::pair<vec3, vec3>> Ways; // where creatures walk
	std::vector<vec4> Doors;
	std::vector<NaturalTerrain::Source> Walls; // of the houses, for what climbs them
	void AddWall(NaturalTerrain::Source&& wall)
	{
		const uint32_t source = (uint32_t)(Rock.size() + Walls.size());
		Walls.push_back(std::move(wall));
		const NaturalTerrain::Source& s = Walls.back();
		for (uint32_t t = 0; t + 2 < s.Indices.size(); t += 3) // large ones are known in every cell they pass through
		{
			const vec3 a = s.Flat[s.Indices[t]], ab = s.Flat[s.Indices[t + 1]] - a, ac = s.Flat[s.Indices[t + 2]] - a;
			const int steps = (int)(std::max(std::max(length(ab), length(ac)), length(ac - ab)) / (FaceCell * 0.6f)) + 1;
			for (int i = 0; i <= steps; i++)
				for (int k = 0; k <= steps - i; k++)
				{
					auto& cell = Cells[KeyOf(a + ab * ((float)i / steps) + ac * ((float)k / steps), FaceCell)];
					if (cell.empty() || cell.back().Source != source || cell.back().First != t)
						cell.push_back({ source, t });
				}
		}
	}
	const NaturalTerrain::Source& Piece(uint32_t i) const { return i < Rock.size() ? Rock[i] : Walls[i - Rock.size()]; }

	explicit Ground(const TerrainRefine& terrain) : Rock(terrain.Natural.GetSources()), Terrain(terrain) {}

	Spot At(const vec3& p, const vec3& facing) const // nearest point of the rock that faces that way, more or less
	{
		float best = 1e30f, w[3] = {};
		const NaturalTerrain::Source* source = nullptr;
		const uint32_t* corners = nullptr;
		for (int i = 0; i < 27; i++)
		{
			auto it = Cells.find(KeyOf(p + vec3((float)(i % 3 - 1), (float)(i / 3 % 3 - 1), (float)(i / 9 - 1)) * FaceCell, FaceCell));
			if (it == Cells.end())
				continue;
			for (const Face& face : it->second)
			{
				const NaturalTerrain::Source& s = Piece(face.Source);
				const uint32_t* c = &s.Indices[face.First];
				if (dot(s.Normal[c[0]], facing) < -0.1f)
					continue;
				float u, v;
				const vec3 a = s.Flat[c[0]], d = p - Nearest(p, a, s.Flat[c[1]] - a, s.Flat[c[2]] - a, u, v);
				const float distance = dot(d, d);
				if (distance >= best)
					continue;
				best = distance;
				source = &s;
				corners = c;
				w[0] = 1.0f - u - v; w[1] = u; w[2] = v;
			}
		}
		return source ? Of(*source, corners, w) : Spot();
	}

	static Spot Of(const NaturalTerrain::Source& s, const uint32_t* c, const float* w)
	{
		auto at = [&](const auto& list) { return list[c[0]] * w[0] + list[c[1]] * w[1] + list[c[2]] * w[2]; };
		Spot spot;
		NaturalRock::Ground ground;
		ground.Floor = spot.Floor = at(s.Floor);
		ground.High = spot.High = at(s.High);
		ground.Vast = at(s.Vast);
		ground.Deep = at(s.Deep);
		spot.Flat = at(s.Flat);
		spot.Normal = Unit(at(s.Normal));
		spot.Grass = s.Grass >= 0 ? at(s.Weights)[s.Grass] : 0.0f;
		const float height = std::max(NaturalRock::At(spot.Flat, ground, 1, false).Height, NaturalRock::At(spot.Flat, ground, 3, false).Height); // from afar the rock is simpler: out of either shape
		spot.Place = at(s.Smooth) + at(s.Way) * height;
		spot.Found = true;
		return spot;
	}

	// How far the nearest wall is on the level, up to 260, and which way is away from it
	float Beside(const vec3& p, vec3& out, bool& building) const
	{
		float near = 260.0f;
		out = vec3(0.0f);
		building = false;
		for (int i = 0; i < 12; i++)
		{
			const float a = i * 0.5235988f;
			const vec3 way(std::cos(a), std::sin(a), 0.0f);
			TerrainRefine::Hit hit;
			if (!Terrain.Trace(p + Up * 40.0f, way, 260.0f, hit))
				continue;
			out -= way * (1.0f - hit.Distance / 270.0f);
			if (hit.Distance < near)
			{
				near = hit.Distance;
				auto material = Terrain.SurfaceMaterial.find(hit.Node->Surf);
				building = material == Terrain.SurfaceMaterial.end() || material->second < 0;
			}
		}
		out = near < 260.0f ? Unit(out) : vec3(0.0f);
		return near;
	}

	bool Indoors(const vec3& p) const // under a ceiling somebody built
	{
		TerrainRefine::Hit hit;
		if (!Terrain.Trace(p + Up * 20.0f, Up, 600.0f, hit))
			return false;
		auto material = Terrain.SurfaceMaterial.find(hit.Node->Surf);
		return material == Terrain.SurfaceMaterial.end() || material->second < 0;
	}

	bool Clear(const vec3& p, float room) const
	{
		for (const auto& way : Ways)
		{
			const vec3 ab = way.second - way.first, d = p - way.first - ab * clamp(dot(p - way.first, ab) / std::max(dot(ab, ab), 1.0f), 0.0f, 1.0f);
			if (std::abs(d.z) < 160.0f && d.x * d.x + d.y * d.y < room * room)
				return false;
		}
		for (const vec4& door : Doors)
			if (length(p - door.xyz()) < door.w + room)
				return false;
		return true;
	}

	static float Lush(const vec3& p) // 0 = bare, 1 = overgrown
	{
		return Ramp(-0.12f, 0.55f, NaturalRock::Noise(p * (1.0f / 850.0f) + vec3(3.3f, 8.1f, 1.7f)) + 0.5f * NaturalRock::Noise(p * (1.0f / 310.0f) + vec3(7.0f)));
	}

private:
	static vec3 Nearest(const vec3& p, const vec3& a, const vec3& ab, const vec3& ac, float& u, float& v)
	{
		const vec3 ap = p - a;
		const float d1 = dot(ab, ap), d2 = dot(ac, ap), aa = dot(ab, ab), bb = dot(ac, ac), cc = dot(ab, ac), det = aa * bb - cc * cc;
		u = det > 1e-6f ? (bb * d1 - cc * d2) / det : 0.0f;
		v = det > 1e-6f ? (aa * d2 - cc * d1) / det : 0.0f;
		if (u < 0.0f || v < 0.0f || u + v > 1.0f) // outside: the nearest point of the three edges
		{
			auto along = [](float d, float l) { return l > 1e-6f ? clamp(d / l, 0.0f, 1.0f) : 0.0f; };
			const vec3 bc = ac - ab;
			const float s1 = along(d1, aa), s2 = along(d2, bb), s3 = along(dot(ap - ab, bc), dot(bc, bc));
			const vec3 e1 = ap - ab * s1, e2 = ap - ac * s2, e3 = ap - ab - bc * s3;
			const float l1 = dot(e1, e1), l2 = dot(e2, e2), l3 = dot(e3, e3);
			if (l1 <= l2 && l1 <= l3) { u = s1; v = 0.0f; }
			else if (l2 <= l3) { u = 0.0f; v = s2; }
			else { u = 1.0f - s3; v = s3; }
		}
		return a + ab * u + ac * v;
	}
};

inline vec3 Scatter(uint32_t& seed) // in a ball
{
	auto one = [&] { seed = (seed ^ seed >> 15) * 2246822519u + 6361u; return (seed >> 8 & 0xffff) / 32767.5f - 1.0f; };
	const float x = one(), y = one(), z = one();
	return vec3(x, y, z) * 0.75f;
}
