
#include "TerrainRefine.h"
#include "ModExport.h"

// Tuning, in world units (the player is about 78 tall)
static const float SmoothRadius = 220.0f;  // how far from an edge the rounding reaches
static const float RoundingLow = 22.5f;    // most a corner may move near a floor, where it can be touched
static const float RoundingHigh = 39.0f;   // and up on the cliffs
static const float RockGrid = 40.0f;
static const float StoneReach = 5.0f, MetalReach = 1.6f; // how far an edge is worn: chipped stone, a thin bevel on metal
static const float SampleSpacing = 40.0f;
static const float SkyDistance = 40000.0f;

// The look of the daylight. It only enters where a map really shows its sky.
vec3 TerrainRefine::SunDirection = vec3(0.0f, 0.0f, 1.0f); // chosen per map
const vec3 TerrainRefine::SunColor = vec3(1.0f, 0.53f, 0.24f) * 0.5f; // dusk
static const float SkyStrength = 0.13f;
static const float BounceStrength = 2.0f;

enum { LT_None, LT_Steady, LT_Pulse, LT_Blink, LT_Flicker };

static float Step(float lo, float hi, float x)
{
	float t = clamp((x - lo) / (hi - lo), 0.0f, 1.0f);
	return t * t * (3.0f - 2.0f * t);
}

static const float GlowSize = 55.0f;

static int MainAxis(const vec3& n)
{
	vec3 a(std::abs(n.x), std::abs(n.y), std::abs(n.z));
	int axis = a.x > a.y && a.x > a.z ? 0 : a.y > a.z ? 1 : 2;
	return axis * 2 + (n[axis] < 0.0f);
}

static uint64_t CellKey(int x, int y, int z)
{
	return ((uint64_t)(x & 0x1fffff) << 42) | ((uint64_t)(y & 0x1fffff) << 21) | (uint64_t)(z & 0x1fffff);
}

static int CellOf(float v) { return (int)std::floor(v / SmoothRadius); }

static float ValueNoise(const vec3& p)
{
	int x = (int)std::floor(p.x), y = (int)std::floor(p.y), z = (int)std::floor(p.z);
	auto corner = [&](int i, int j, int k)
	{
		uint32_t h = (uint32_t)(x + i) * 374761393u + (uint32_t)(y + j) * 668265263u + (uint32_t)(z + k) * 2147483647u;
		h = (h ^ (h >> 13)) * 1274126177u;
		return (float)((h ^ (h >> 16)) & 0xffff) / 32767.5f - 1.0f;
	};
	float fx = Step(0, 1, p.x - x), fy = Step(0, 1, p.y - y), fz = Step(0, 1, p.z - z);
	auto row = [&](int j, int k) { return mix(corner(0, j, k), corner(1, j, k), fx); };
	return mix(mix(row(0, 0), row(1, 0), fy), mix(row(0, 1), row(1, 1), fy), fz);
}

static bool IsOldMasonry(const std::string& texture) // stone, brick and wood chip; metal does not
{
	std::string name = texture;
	for (char& c : name) c = (char)tolower((unsigned char)c);
	for (const char* part : { "brk", "brick", "wood", "wrcs", "wbase", "roof", "step" })
		if (name.find(part) != std::string::npos)
			return true;
	return false;
}

static bool IsRock(const std::string& texture)
{
	// ponytail: by texture name, enough for the outdoor maps; needs a per-map list if a building uses these too
	std::string name = texture;
	for (char& c : name) c = (char)tolower((unsigned char)c);
	for (const char* prefix : { "wrck", "rock", "sroc", "grass", "dirt", "dbottm", "abasic4" }) // the last one is the bed of the upper pond
		if (name.rfind(prefix, 0) == 0)
			return true;
	return false;
}

static std::vector<vec3> NodePolygon(UModel* model, const BspNode* node)
{
	std::vector<vec3> polygon;
	for (int i = 0; i < node->NumVertices; i++)
		polygon.push_back(model->Points[model->Vertices[node->VertPool + i]]);
	return polygon;
}

static vec3 AverageColor(UTexture* texture)
{
	if (!texture || !texture->Readable())
		return vec3(0.35f);
	vec3 sum(0.0f);
	int count = 0;
	for (size_t i = 0; i < texture->Pixels.size(); i += 37, count++)
		sum += texture->Palette[texture->Pixels[i]];
	return sum * (1.0f / std::max(count, 1));
}

// Grit, pits and hairline cracks, seamless: how light each point is
std::vector<uint8_t> TerrainRefine::Grit(int size)
{
	auto random = [](int x, int y, int k) { uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + (uint32_t)k * 2147483647u; h = (h ^ h >> 13) * 1274126177u; return ((h ^ h >> 16) & 0xffff) / 65535.0f; };
	auto noise = [&](float x, float y, int cells, int k) // repeats after that many cells
	{
		int x0 = (int)std::floor(x), y0 = (int)std::floor(y);
		float fx = x - x0, fy = y - y0;
		fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
		auto at = [&](int i, int j) { return random(((i % cells) + cells) % cells, ((j % cells) + cells) % cells, k); };
		return mix(mix(at(x0, y0), at(x0 + 1, y0), fx), mix(at(x0, y0 + 1), at(x0 + 1, y0 + 1), fx), fy) * 2.0f - 1.0f;
	};
	auto plates = [&](float x, float y, int cells, int k, float& tone) // distance to the crack between two broken plates
	{
		int x0 = (int)std::floor(x), y0 = (int)std::floor(y);
		float first = 9.0f, second = 9.0f;
		for (int j = -1; j <= 1; j++)
		for (int i = -1; i <= 1; i++)
		{
			int cx = ((x0 + i) % cells + cells) % cells, cy = ((y0 + j) % cells + cells) % cells;
			float dx = x0 + i + random(cx, cy, k) - x, dy = y0 + j + random(cx, cy, k + 1) - y, d = std::sqrt(dx * dx + dy * dy);
			if (d < first) { second = first; first = d; tone = random(cx, cy, k + 2); }
			else second = std::min(second, d);
		}
		return second - first;
	};
	std::vector<uint8_t> out((size_t)size * size);
	ParallelFor(size, [&](int y)
	{
		for (int x = 0; x < size; x++)
		{
			const float u = (x + 0.5f) / size, v = (y + 0.5f) / size;
			float rough = 0.0f, strength = 0.5f;
			for (int cells = 8, k = 0; cells <= 256; cells *= 2, k++, strength *= 0.68f)
				rough += strength * noise(u * cells, v * cells, cells, 10 + k);
			const float bendX = noise(u * 14, v * 14, 14, 30) * 0.12f + noise(u * 50, v * 50, 50, 31) * 0.05f, bendY = noise(u * 14, v * 14, 14, 32) * 0.12f + noise(u * 50, v * 50, 50, 33) * 0.05f;
			float tone = 0.0f, tone2 = 0.0f;
			const float large = plates(u * 7 + bendX, v * 7 + bendY, 7, 40, tone), small = plates(u * 23 + bendX * 2, v * 23 + bendY * 2, 23, 50, tone2);
			const float open = Step(-0.25f, 0.35f, noise(u * 11, v * 11, 11, 60)) * Step(-0.1f, 0.5f, noise(u * 4, v * 4, 4, 62)); // cracks come and go: whole they would draw rings
			const float crack = (1.0f - Step(0.0f, 0.05f, large)) * open + 0.55f * (1.0f - Step(0.0f, 0.1f, small)) * Step(0.1f, 0.6f, noise(u * 13, v * 13, 13, 61));
			const float pit = Step(0.55f, 0.85f, noise(u * 90, v * 90, 90, 70)) * 0.5f;
			const float color = 0.5f + 0.3f * rough + 0.14f * (tone - 0.5f) + 0.12f * (tone2 - 0.5f) + 0.12f * noise(u * 200, v * 200, 200, 80) - 0.4f * crack - 0.2f * pit;
			out[(size_t)y * size + x] = (uint8_t)(clamp(color, 0.0f, 1.0f) * 255.0f + 0.5f);
		}
	});
	return out;
}

static bool Lasting(const UTexture* texture) { return texture && !texture->Moves && texture->Readable(); }

void TerrainRefine::Load(Casters& casters)
{
	UModel* model = Model;
	std::unordered_map<UTexture*, vec3> colors;
	auto colorOf = [&](UTexture* texture)
	{
		auto it = colors.find(texture);
		return it != colors.end() ? it->second : (colors[texture] = AverageColor(texture));
	};

	std::vector<const BspNode*> patchNodes, flatCasters;
	float skyArea = 0.0f;
	vec3 seenSun(0.0f);
	for (const BspNode& node : model->Nodes)
	{
		if (node.NumVertices < 3 || node.Surf < 0)
			continue;
		const BspSurface& surface = model->Surfaces[node.Surf];
		uint32_t flags = surface.PolyFlags | (surface.Material ? surface.Material->Flags : 0);
		std::vector<vec3> polygon = NodePolygon(model, &node);
		vec3 areaNormal(0.0f);
		for (size_t i = 2; i < polygon.size(); i++)
			areaNormal += cross(polygon[i - 1] - polygon[0], polygon[i] - polygon[0]);
		float area = length(areaNormal) * 0.5f;

		// The sky is a miniature in a room of its own: use its colour, leave its shape and light alone
		if (model->InSky(node))
		{
			std::string name = surface.Material ? surface.Material->Name : "";
			for (char& c : name) c = (char)tolower((unsigned char)c);
			if (name.rfind("flare", 0) == 0) // the sun one sees
			{
				const UActor* eye = model->Zones[model->IsSky(node.Zone0) ? node.Zone0 : node.Zone1];
				vec3 middle(0.0f);
				for (const vec3& p : polygon)
					middle += p * (1.0f / polygon.size());
				middle = normalize(middle - eye->Location);
				if (middle.z < 0.8f) // another one shines straight above, through the clouds
					seenSun = middle;
			}
			SkyColor += colorOf(surface.Material) * area;
			skyArea += area;
			continue;
		}
		if (flags & PF_FakeBackdrop)
		{
			HasSky = true;
			casters.Sky.AddPolygon(polygon);
		}
		if (flags & (PF_FakeBackdrop | PF_Portal | PF_Translucent | PF_NotSolid))
		{
			for (size_t i = 0; i < polygon.size(); i++)
			{
				vec3 a = polygon[i], b = polygon[(i + 1) % polygon.size()];
				int steps = (int)(length(b - a) / 30.0f) + 1;
				for (int j = 0; j < steps; j++)
				{
					vec3 p = mix(a, b, (float)j / steps);
					Rims[CellKey(CellOf(p.x), CellOf(p.y), CellOf(p.z))].push_back(vec4(p, flags & PF_FakeBackdrop ? 1.0f : 0.0f));
				}
			}
		}
		if ((flags & PF_Portal) && !(flags & PF_Invisible) && surface.LightMap >= 0 && node.PlaneZ > 0.9f) // a lake: it takes the light from around like the rest
		{
			LightmapSurface[surface.LightMap] = node.Surf;
			SurfaceNodes[node.Surf].push_back(&node);
		}
		if (flags & (PF_Invisible | PF_FakeBackdrop | PF_Portal | PF_Mirrored))
			continue;
		if (surface.LightMap >= 0 && !(flags & PF_Unlit))
		{
			LightmapSurface[surface.LightMap] = node.Surf;
			SurfaceNodes[node.Surf].push_back(&node);
		}
		if ((flags & PF_Masked) && !(flags & (PF_Translucent | PF_Modulated)))
			flatCasters.push_back(&node);
		if (flags & (PF_Masked | PF_Translucent | PF_Modulated | PF_NotSolid))
			continue;

		int material = -1;
		if (Lasting(surface.Material) && IsRock(surface.Material->Name))
		{
			for (material = 0; material < (int)MaterialList.size() && MaterialList[material].Texture != surface.Material; material++);
			if (material == (int)MaterialList.size())
			{
				MaterialList.push_back({ surface.Material, 0.0f, 0.0f });
				Textures.insert(surface.Material);
			}
			float texels = (length(model->Vectors[surface.vTextureU]) + length(model->Vectors[surface.vTextureV])) * 0.5f;
			float size = surface.Material->Width * surface.Material->Scale / std::max(texels, 0.01f);
			MaterialList[material].Area += area;
			MaterialList[material].Size += area * clamp(size, 64.0f, 1024.0f);
		}
		SurfaceMaterial[node.Surf] = material;
		AddSamples(polygon, vec3(node.PlaneX, node.PlaneY, node.PlaneZ), material, colorOf(surface.Material));
		if (!(flags & (PF_Unlit | PF_AutoUPan | PF_AutoVPan | PF_BigWavy | PF_SmallWavy)) && surface.LightMap >= 0 && Lasting(surface.Material))
		{
			patchNodes.push_back(&node);
			Textures.insert(surface.Material);
		}
		else
			flatCasters.push_back(&node);
	}
	casters.Sky.EndRange();
	if (skyArea > 0.0f)
		SkyColor = SkyColor * (1.0f / skyArea);
	float brightest = std::max(SkyColor.x, std::max(SkyColor.y, SkyColor.z));
	SkyColor = brightest > 0.02f ? SkyColor * (1.0f / brightest) : vec3(0.7f, 0.82f, 1.0f); // its hue; SkyStrength sets the level
	for (Material& m : MaterialList)
		m.Size /= std::max(m.Area, 1.0f);
	FindLamps();

	// The sun stands where this map lets in the most of it
	std::vector<const Sample*> open;
	for (auto& it : Cells)
		for (const Sample& s : it.second)
			open.push_back(&s);
	float bestSun = -1.0f;
	std::vector<uint8_t> lit(open.size() / 23 + 1);
	for (int i = 0; HasSky && i < 24; i++)
	{
		float a = i * 0.2617994f, up = 0.54f, flat = std::sqrt(1.0f - up * up);
		vec3 dir(std::cos(a) * flat, std::sin(a) * flat, up);
		if (dir.x * seenSun.x + dir.y * seenSun.y < 0.8f * flat * std::sqrt(seenSun.x * seenSun.x + seenSun.y * seenSun.y)) // light comes from where the sun is seen, more or less
			continue;
		ParallelFor((int)lit.size(), [&](int j)
		{
			size_t k = (size_t)j * 23;
			lit[j] = k < open.size() && dot(open[k]->Normal, dir) > 0.1f && SeesSky(open[k]->Point + open[k]->Normal * 4.0f, dir);
		});
		float sum = 0.0f;
		for (uint8_t l : lit)
			sum += l;
		if (sum > bestSun) { bestSun = sum; SunDirection = dir; }
	}

	// Direct light on every sample, for the light that bounces
	std::vector<std::vector<Sample>*> cells;
	for (auto& it : Cells)
		cells.push_back(&it.second);
	ParallelFor((int)cells.size(), [&](int i)
	{
		for (Sample& s : *cells[i])
		{
			vec3 start = s.Point + s.Normal * 4.0f, light(0.0f);
			for (const Lamp& lamp : Lamps)
			{
				float amount = lamp.Special && s.Material < 0 ? 0.0f : LampAmount(lamp, s.Point, s.Normal);
				if (amount > 0.01f && Sees(start, lamp.Location))
					light += lamp.Color * amount;
			}
			float sun = dot(s.Normal, SunDirection);
			if (sun > 0.0f && SeesSky(start, SunDirection))
				light += SunColor * sun;
			s.Radiance = light * s.Albedo;
		}
	});
	for (const auto* cell : cells)
	{
		for (const Sample& s : *cell)
		{
			Glow& glow = Glows[CellKey((int)std::floor(s.Point.x / GlowSize), (int)std::floor(s.Point.y / GlowSize), (int)std::floor(s.Point.z / GlowSize))][MainAxis(s.Normal)];
			glow.Sum += s.Radiance * s.Area;
			glow.Area += s.Area;
		}
	}

	{
		std::unordered_map<uint64_t, vec3> own;
		std::vector<std::array<int, 3>> places;
		for (auto& it : Cells)
		{
			vec3 sum(0.0f);
			for (const Sample& s : it.second)
				if (s.Material >= 0 && s.Normal.z < 0.7f)
					sum += s.Normal * s.Area;
			own[it.first] = sum;
			const vec3& p = it.second.front().Point;
			for (int x = -1; x <= 1; x++)
			for (int y = -1; y <= 1; y++)
			for (int z = -1; z <= 1; z++)
			{
				std::array<int, 3> c = { CellOf(p.x) + x, CellOf(p.y) + y, CellOf(p.z) + z };
				if (WallAround.insert({ CellKey(c[0], c[1], c[2]), vec3(0.0f) }).second)
					places.push_back(c);
			}
		}
		ParallelFor((int)places.size(), [&](int i)
		{
			const std::array<int, 3>& c = places[i];
			vec3 sum(0.0f);
			for (int x = -2; x <= 2; x++)
			for (int y = -2; y <= 2; y++)
			for (int z = -2; z <= 2; z++)
			{
				auto it = own.find(CellKey(c[0] + x, c[1] + y, c[2] + z));
				if (it != own.end())
					sum += it->second;
			}
			WallAround.find(CellKey(c[0], c[1], c[2]))->second = sum;
		});
	}

	std::vector<const BspNode*> buildings;
	for (const BspNode* node : patchNodes)
		if (SurfaceMaterial.at(node->Surf) < 0)
			buildings.push_back(node);
	RoundEdges(buildings);
	AddBuildings(buildings);
	patchNodes.erase(std::remove_if(patchNodes.begin(), patchNodes.end(), [&](const BspNode* node) { return SurfaceMaterial.at(node->Surf) < 0; }), patchNodes.end());

	std::vector<std::unique_ptr<Patch>> patches(patchNodes.size());
	for (size_t i = 0; i < patches.size(); i++)
	{
		patches[i] = std::make_unique<Patch>();
		patches[i]->Rock = true;
	}
	std::vector<NaturalTerrain::Source> sources(patches.size());
	ParallelFor((int)patches.size(), [&](int i) { BuildPatch(*patches[i], patchNodes[i], sources[i]); });
	Natural.Build(std::move(sources));
	for (size_t i = 0; i < patches.size(); i++)
	{
		patches[i]->Source = (int)i;
		Patches[patchNodes[i]] = std::move(patches[i]);
	}
	FindWater();
	std::vector<UActor*> plants;
	for (const auto& actor : Map.Actors)
		if (!actor->Hidden && actor->Mesh && (actor->Static || actor->Mesh->Name == "SeaWeedM")) // it only sways
			plants.push_back(actor.get());
	Plants.Build(plants, *this);
	for (auto& it : Patches)
		if (Plants.Gone.count(it.first->Surf) && !it.second->Rock)
			it.second->Indices.clear();
	ModExport::Keep(Plants);
	AddCasters(casters.Level, flatCasters);

	std::vector<int> maps;
	for (auto& it : LightmapSurface)
		maps.push_back(it.first);
	std::vector<std::unique_ptr<Bake>> bakes(maps.size());
	ParallelFor((int)maps.size(), [&](int i) { bakes[i] = std::make_unique<Bake>(); BuildBake(*bakes[i], maps[i]); });
	for (size_t i = 0; i < maps.size(); i++)
		Bakes[maps[i]] = std::move(bakes[i]);
	fprintf(stderr, "Level: %zu lamps, %zu patches, %zu light maps\n", Lamps.size(), Patches.size(), Bakes.size());
}

void TerrainRefine::AddSamples(const std::vector<vec3>& polygon, const vec3& normal, int material, const vec3& albedo)
{
	vec3 areaNormal(0.0f), center(0.0f);
	for (size_t i = 0; i < polygon.size(); i++)
	{
		center += polygon[i] * (1.0f / polygon.size());
		if (i >= 2)
			areaNormal += cross(polygon[i - 1] - polygon[0], polygon[i] - polygon[0]);
	}
	float area = length(areaNormal) * 0.5f;
	if (area < 1.0f)
		return;
	vec3 winding = areaNormal * (0.5f / area);

	std::vector<vec3> found;
	vec3 u = normalize(std::abs(winding.z) < 0.9f ? cross(winding, vec3(0.0f, 0.0f, 1.0f)) : cross(winding, vec3(1.0f, 0.0f, 0.0f)));
	vec3 v = cross(winding, u);
	float minU = 1e30f, maxU = -1e30f, minV = 1e30f, maxV = -1e30f;
	for (const vec3& p : polygon)
	{
		minU = std::min(minU, dot(p - center, u)); maxU = std::max(maxU, dot(p - center, u));
		minV = std::min(minV, dot(p - center, v)); maxV = std::max(maxV, dot(p - center, v));
	}
	for (float a = minU + SampleSpacing * 0.5f; a < maxU; a += SampleSpacing)
	{
		for (float b = minV + SampleSpacing * 0.5f; b < maxV; b += SampleSpacing)
		{
			vec3 p = center + u * a + v * b;
			bool inside = true;
			for (size_t i = 0; i < polygon.size() && inside; i++)
				inside = dot(cross(polygon[(i + 1) % polygon.size()] - polygon[i], p - polygon[i]), winding) >= 0.0f;
			if (inside)
				found.push_back(p);
		}
	}
	if (found.empty())
		found.push_back(center);
	float share = area / found.size();

	auto add = [&](const vec3& p, float sampleArea)
	{
		Cells[CellKey(CellOf(p.x), CellOf(p.y), CellOf(p.z))].push_back({ p, normal, sampleArea, material, albedo, vec3(0.0f) });
	};
	for (const vec3& p : found)
		add(p, share);

	if (material < 0) // mark the outline of buildings too, so the rock touching them is pinned in place
	{
		for (size_t i = 0; i < polygon.size(); i++)
		{
			vec3 a = polygon[i], b = polygon[(i + 1) % polygon.size()];
			int steps = (int)(length(b - a) / 24.0f) + 1;
			for (int j = 0; j < steps; j++)
				add(mix(a, b, (float)j / steps), 0.0f);
		}
	}
}

bool TerrainRefine::Wet(const vec3& p) const
{
	const UActor* zone = Model->FindRegion(p).Actor;
	return zone && zone->Water;
}

TerrainRefine::Around TerrainRefine::LookAround(const vec3& p, const vec3& flatNormal) const
{
	vec3 pull(0.0f), sumNormal(0.0f), shading(0.0f), facing(0.0f);
	float total = 0.0f, floor = 0.0f, level = 0.0f, building = SmoothRadius, eyes = 0.0f;
	int cx = CellOf(p.x), cy = CellOf(p.y), cz = CellOf(p.z);
	for (int x = cx - 1; x <= cx + 1; x++)
	for (int y = cy - 1; y <= cy + 1; y++)
	for (int z = cz - 1; z <= cz + 1; z++)
	{
		auto it = Cells.find(CellKey(x, y, z));
		if (it == Cells.end())
			continue;
		for (const Sample& s : it->second)
		{
			vec3 d = s.Point - p;
			float r2 = dot(d, d) / (SmoothRadius * SmoothRadius);
			if (r2 >= 1.0f)
				continue;
			float w = std::pow(1.0f - r2, 5.0f) * s.Area; // smooths only what is close: the shape stays that of the original
			pull += d * w;
			sumNormal += s.Normal * w;
			// Outward edges have both sides behind each other, inward ones both in front. Anything else is a floor beyond a thin wall: none of its business.
			vec3 across = s.Point - p;
			float front = dot(across, flatNormal), under = -dot(across, s.Normal);
			float outward = Step(-10.0f, 0.0f, -front) * Step(-10.0f, 0.0f, -under), inward = Step(-10.0f, 0.0f, front) * Step(-10.0f, 0.0f, under);
			float tilt = Step(0.25f, 0.55f, std::abs(s.Normal.z - flatNormal.z));
			shading += s.Normal * (w * (1.0f - (1.0f - std::max(outward, inward)) * tilt));
			facing += s.Normal * (w * (1.0f - (1.0f - outward) * tilt));
			total += w;
			if (s.Normal.z > 0.92f)
				level += w;
			if (s.Normal.z > 0.7f)
			{
				floor += w * Step(-150.0f, -90.0f, d.z);
				eyes = std::max(eyes, Step(-215.0f, -145.0f, d.z) * (1.0f - Step(50.0f, 150.0f, length(d.xy()))));
			}
			if (s.Material < 0)
				building = std::min(building, std::sqrt(r2) * SmoothRadius);
		}
	}
	float len = length(sumNormal), shadingLen = length(shading);
	if (total <= 0.0f || len <= 0.0f || shadingLen <= 0.0f)
		return { vec3(0.0f), flatNormal, flatNormal, flatNormal, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };

	Around a;
	a.Normal = sumNormal * (1.0f / len);
	a.Shading = shading * (1.0f / shadingLen);
	a.Facing = normalize(facing + flatNormal * (total * 0.01f));
	a.Agree = Step(0.02f, 0.16f, len / total); // sharp tips and thin slabs have opposing normals: no bumps there
	a.Beside = Step(28.0f, 130.0f, building);       // rock touching a building is pinned to it
	a.High = (1.0f - Step(0.0f, 0.15f, floor / total)) * (1.0f - eyes); // not where one stands or jumps close by: the eye would end up inside
	if (a.High > 0.0f && Wet(p + a.Normal * 12.0f - vec3(0.0f, 0.0f, 40.0f)))
		a.High = 0.0f;
	a.Level = Step(0.1f, 0.35f, level / total);     // next to a floor one can walk on: worn less, or feet would hang in the air
	const float peak = Step(8.0f, 35.0f, -pull.z / total); // everything around is lower: nobody walks there
	a.Free = a.Beside * (1.0f - 0.85f * Step(0.75f, 0.95f, a.Normal.z) * (1.0f - peak)); // feet follow the original floor
	a.Rounding = pull * (1.0f / total); // towards the middle of the rock nearby: zero on flat ground, inwards on corners
	float size = length(a.Rounding), most = mix(RoundingLow, RoundingHigh, a.High) * (1.0f + 1.5f * peak * (1.0f - Step(0.3f, 0.75f, len / total)))
		* (1.0f - 0.75f * a.Level);
	if (size > 0.0f)
		a.Rounding = a.Rounding * (most * (1.0f - std::exp(-size / most)) / size);
	if (const float out = dot(a.Rounding, a.Normal), room = mix(8.0f, 40.0f, a.High); out > room) // the same for a corner filled up
		a.Rounding = a.Rounding * (room / out);
	return a;
}

TerrainRefine::Shape TerrainRefine::Evaluate(const vec3& p, const vec3& flatNormal) const
{
	Around a = LookAround(p, flatNormal);
	vec3 rounding = a.Rounding * a.Free;
	const float floor = Step(0.75f, 0.95f, a.Normal.z) * (1.0f - Step(8.0f, 35.0f, -a.Rounding.z));
	vec3 around(0.0f), cell = p * (1.0f / SmoothRadius) - vec3(0.5f);
	const int x0 = (int)std::floor(cell.x), y0 = (int)std::floor(cell.y), z0 = (int)std::floor(cell.z);
	for (int i = 0; i < 8; i++)
	{
		int x = x0 + (i & 1), y = y0 + (i >> 1 & 1), z = z0 + (i >> 2);
		auto it = WallAround.find(CellKey(x, y, z));
		if (it != WallAround.end())
			around += it->second * ((1.0f - std::abs(cell.x - x)) * (1.0f - std::abs(cell.y - y)) * (1.0f - std::abs(cell.z - z)));
	}
	const float vast = a.High * Step(350000.0f, 850000.0f, dot(around, a.Normal));
	float rim = SmoothRadius, sky = SmoothRadius;
	for (int x = CellOf(p.x) - 1; x <= CellOf(p.x) + 1; x++)
	for (int y = CellOf(p.y) - 1; y <= CellOf(p.y) + 1; y++)
	for (int z = CellOf(p.z) - 1; z <= CellOf(p.z) + 1; z++)
	{
		auto it = Rims.find(CellKey(x, y, z));
		if (it != Rims.end())
			for (const vec4& r : it->second)
			{
				rim = std::min(rim, length(r.xyz() - p));
				if (r.w > 0.0f) sky = std::min(sky, length(r.xyz() - p));
			}
	}
	// The top of a cliff stays where the sky begins, or there would be nothing between them; it can only rise in front of it
	const float top = 1.0f - Step(20.0f, 150.0f, sky);
	rounding = rounding * (1.0f - top) + (vec3(0.0f, 0.0f, 28.0f + 15.0f * ValueNoise(p * (1.0f / 70.0f)) + 9.0f * ValueNoise(p * (1.0f / 24.0f))) + a.Normal * 6.0f) * (top * a.Beside * (1.0f - Step(0.3f, 0.7f, std::abs(a.Normal.z))));
	const float deep = std::max(rim - 20.0f, 0.0f) * 0.4f + 420.0f * Step(130.0f, SmoothRadius, rim);
	auto bent = [&](const vec3& n) { return normalize(mix(flatNormal, n, a.Beside) + flatNormal * 0.001f); };
	return { rounding, bent(a.Shading), bent(a.Facing), a.Normal * (a.Agree * a.Beside * (1.0f - 0.55f * a.Level * (1.0f - floor))), floor, a.High, vast, deep };
}

void TerrainRefine::MaterialWeights(const vec3& p, std::vector<float>& weights) const
{
	const float radius = 90.0f;
	weights.assign(MaterialList.size(), 0.0f);
	int cx = CellOf(p.x), cy = CellOf(p.y), cz = CellOf(p.z);
	for (int x = cx - 1; x <= cx + 1; x++)
	for (int y = cy - 1; y <= cy + 1; y++)
	for (int z = cz - 1; z <= cz + 1; z++)
	{
		auto it = Cells.find(CellKey(x, y, z));
		if (it == Cells.end())
			continue;
		for (const Sample& s : it->second)
		{
			vec3 d = s.Point - p;
			float r2 = dot(d, d) / (radius * radius);
			if (r2 < 1.0f && s.Material >= 0)
				weights[s.Material] += (1.0f - r2) * (1.0f - r2) * s.Area;
		}
	}
	float total = 0.0f;
	for (size_t m = 0; m < weights.size(); m++)
	{
		if (weights[m] > 0.0f) // ragged border instead of a straight one
			weights[m] *= std::exp(1.1f * ValueNoise(p * (1.0f / 85.0f) + vec3(m * 13.7f, m * 5.1f, m * 29.3f)));
		total += weights[m];
	}
	for (float& w : weights)
		w = total > 0.0f ? w / total : 0.0f;
}

static void SplitByGrid(std::vector<std::vector<vec3>>& polygons, int axis, float gridSize)
{
	std::vector<std::vector<vec3>> result;
	for (std::vector<vec3>& polygon : polygons)
	{
		std::vector<vec3> rest = std::move(polygon);
		while (true)
		{
			float lo = 1e30f, hi = -1e30f;
			for (const vec3& p : rest) { lo = std::min(lo, p[axis]); hi = std::max(hi, p[axis]); }
			float cut = (std::floor((lo + 0.01f) / gridSize) + 1.0f) * gridSize;
			if (rest.size() < 3 || cut >= hi - 0.01f)
				break;
			std::vector<vec3> below, above;
			for (size_t i = 0; i < rest.size(); i++)
			{
				const vec3& a = rest[i];
				const vec3& b = rest[(i + 1) % rest.size()];
				if (a[axis] <= cut) below.push_back(a);
				if (a[axis] >= cut) above.push_back(a);
				if ((a[axis] < cut && b[axis] > cut) || (a[axis] > cut && b[axis] < cut))
				{
					// Always interpolate in the same direction, so both polygons on an edge get the identical point
					const vec3& from = a[axis] < b[axis] ? a : b;
					const vec3& to = a[axis] < b[axis] ? b : a;
					vec3 p = mix(from, to, (cut - from[axis]) / (to[axis] - from[axis]));
					p[axis] = cut;
					below.push_back(p);
					above.push_back(p);
				}
			}
			if (below.size() >= 3)
				result.push_back(std::move(below));
			rest = std::move(above);
		}
		if (rest.size() >= 3)
			result.push_back(std::move(rest));
	}
	polygons = std::move(result);
}

// Rock
void TerrainRefine::BuildPatch(Patch& patch, const BspNode* node, NaturalTerrain::Source& natural) const
{
	const vec3 flatNormal(node->PlaneX, node->PlaneY, node->PlaneZ);
	const std::vector<vec3> polygon = NodePolygon(Model, node);
	for (const vec3& p : polygon)
		patch.Center += p * (1.0f / polygon.size());

	std::vector<std::vector<vec3>> pieces = { polygon };
	for (int axis = 0; axis < 3; axis++)
		SplitByGrid(pieces, axis, RockGrid);

	std::unordered_map<uint64_t, uint32_t> seen;
	std::vector<std::vector<float>> weights;
	std::vector<vec3> axes;
	auto vertex = [&](const vec3& p)
	{
		vec3 local = (p - patch.Center) * 8.0f;
		uint64_t key = CellKey((int)std::lround(local.x), (int)std::lround(local.y), (int)std::lround(local.z));
		auto it = seen.find(key);
		if (it != seen.end())
			return it->second;

		const Shape shape = Evaluate(p, flatNormal);
		patch.Flat.push_back(p);
		patch.Curved.push_back(p + shape.Offset);
		natural.Way.push_back(shape.Way);
		natural.Floor.push_back(shape.Floor);
		natural.High.push_back(shape.High);
		natural.Vast.push_back(shape.Vast);
		natural.Deep.push_back(shape.Deep);
		natural.Facing.push_back(shape.Facing);
		patch.Normals.push_back(vec4(shape.Normal, 1.0f));
		weights.emplace_back();
		MaterialWeights(p, weights.back());
		vec3 axis(std::max(std::abs(shape.Facing.x) - 0.4f, 0.0f), std::max(std::abs(shape.Facing.y) - 0.4f, 0.0f), std::max(std::abs(shape.Facing.z) - 0.4f, 0.0f));
		axis = axis * axis * axis;
		axes.push_back(axis * (1.0f / (axis.x + axis.y + axis.z)));
		return seen[key] = (uint32_t)patch.Flat.size() - 1;
	};
	for (const std::vector<vec3>& piece : pieces)
	{
		uint32_t first = vertex(piece[0]);
		for (size_t i = 2; i < piece.size(); i++)
		{
			uint32_t b = vertex(piece[i - 1]), c = vertex(piece[i]);
			patch.Indices.insert(patch.Indices.end(), { first, b, c });
		}
	}


	patch.Weights.resize(patch.Flat.size(), vec4(1.0f, 0.0f, 0.0f, 0.0f));
	// ponytail: three materials per polygon; a fourth meeting in the same spot is dropped
	std::vector<std::pair<float, int>> best;
	for (int m = 0; m < (int)MaterialList.size(); m++)
	{
		float most = 0.0f;
		for (auto& w : weights)
			most = std::max(most, w[m]);
		best.push_back({ most, m });
	}
	std::sort(best.rbegin(), best.rend());
	best.resize(std::min(best.size(), (size_t)3));
	// Grass holds on to the ledges of any rock
	for (int m = 0; m < (int)MaterialList.size(); m++)
	{
		if (MaterialList[m].Texture->Name != "Grass")
			continue;
		for (size_t k = 0; k < best.size(); k++)
			if (best[k].second == m)
				natural.Grass = (int)k;
		if (natural.Grass < 0 && best.size() == 3 && best[2].first < 0.35f)
			best.pop_back();
		if (natural.Grass < 0 && best.size() < 3)
		{
			natural.Grass = (int)best.size();
			best.push_back({ 0.001f, m });
		}
	}
	for (size_t k = 0; k < best.size(); k++)
	{
		if (best[k].first <= 0.0f)
			continue;
		patch.Materials[k] = MaterialList[best[k].second].Texture;
		patch.Sizes[k] = MaterialList[best[k].second].Size;
	}
	for (size_t i = 0; i < weights.size(); i++)
	{
		vec4 w(0.0f);
		for (size_t k = 0; k < best.size(); k++)
			w[k] = weights[i][best[k].second];
		float total = w.x + w.y + w.z;
		w = total > 0.0f ? w * (1.0f / total) : vec4(1.0f, 0.0f, 0.0f, 0.0f);
		patch.Weights[i] = vec4(w.x, w.y, axes[i].x, axes[i].y);
		natural.Weights.push_back(w.xyz());
	}

	natural.Flat = patch.Flat;
	natural.Smooth = patch.Curved;
	natural.Indices = patch.Indices;
	for (const vec4& n : patch.Normals)
		natural.Normal.push_back(n.xyz());
	// Textures are laid out by the slope the smoothed shape really has: on a sharp peak it is far from that of the surroundings
	std::vector<vec3> slope(patch.Flat.size(), vec3(0.0f));
	for (size_t i = 0; i + 2 < patch.Indices.size(); i += 3)
	{
		const uint32_t* t = &patch.Indices[i];
		vec3 n = cross(patch.Curved[t[1]] - patch.Curved[t[0]], patch.Curved[t[2]] - patch.Curved[t[0]]);
		if (dot(n, flatNormal) < 0.0f)
			n = -n;
		for (int k = 0; k < 3; k++)
			slope[t[k]] += n;
	}
	for (size_t i = 0; i < slope.size(); i++)
		natural.Facing[i] = normalize(normalize(slope[i]) + natural.Facing[i] * 0.35f);

	const BspSurface& surface = Model->Surfaces[node->Surf];
	const LightMapIndex& lm = Model->LightMap[surface.LightMap];
	for (const vec3& p : patch.Flat)
	{
		vec3 d = p - Model->Points[surface.pBase];
		natural.LightUV.push_back(vec2(((dot(Model->Vectors[surface.vTextureU], d) - lm.PanX) / lm.UScale + 0.5f) / lm.UClamp, ((dot(Model->Vectors[surface.vTextureV], d) - lm.PanY) / lm.VScale + 0.5f) / lm.VClamp));
	}
}

void TerrainRefine::RoundEdges(const std::vector<const BspNode*>& nodes)
{
	std::vector<EdgeRounding::Polygon> polygons;
	for (const BspNode* node : nodes)
	{
		polygons.push_back({ NodePolygon(Model, node), vec3(node->PlaneX, node->PlaneY, node->PlaneZ) });
		UTexture* texture = Model->Surfaces[node->Surf].Material;
		if (texture && IsOldMasonry(texture->Name))
		{
			polygons.back().Strip = 14.0f;
			polygons.back().Wear = 1.0f;
		}
		else
			polygons.back().Reach = MetalReach;
	}
	Edges.Build(polygons, StoneReach, true);
}

// Everything solid that is not rock
void TerrainRefine::AddBuildings(const std::vector<const BspNode*>& nodes)
{
	EdgeRounding& shape = Edges;

	// Light from around, for the points on a bend: a lightmap belongs to one flat side and would show the old edge
	std::vector<vec3> flatNormal(shape.Flat.size(), vec3(0.0f));
	for (size_t i = 0; i < nodes.size(); i++)
		for (uint32_t v : shape.Faces[i].Vertices)
			flatNormal[v] = vec3(nodes[i]->PlaneX, nodes[i]->PlaneY, nodes[i]->PlaneZ);
	std::vector<vec4> light(shape.Flat.size());
	const int block = 256;
	ParallelFor((int)(light.size() + block - 1) / block, [&](int b)
	{
		for (size_t v = (size_t)b * block; v < std::min(light.size(), (size_t)(b + 1) * block); v++)
		{
			const vec3 n = shape.Normals[v], start = shape.Curved[v] + n * 4.0f;
			light[v] = flatNormal[v] != vec3(0.0f) && dot(n, flatNormal[v]) < 0.99f ? vec4(Gather(start, &n), 1.0f) : vec4(0.0f);
		}
	});

	for (size_t i = 0; i < nodes.size(); i++)
	{
		std::unique_ptr<Patch> patch = std::make_unique<Patch>();
		patch->Center = shape.Flat[shape.Faces[i].Vertices.empty() ? 0 : shape.Faces[i].Vertices[0]];
		patch->Indices = std::move(shape.Faces[i].Indices);
		for (uint32_t v : shape.Faces[i].Vertices)
		{
			patch->Flat.push_back(shape.Flat[v]);
			patch->Curved.push_back(shape.Curved[v]);
			patch->Normals.push_back(vec4(shape.Normals[v], 0.0f));
			patch->Weights.push_back(light[v]);
		}
		Patches[nodes[i]] = std::move(patch);
	}
}

EdgeRounding TerrainRefine::Worn(const std::vector<Poly>& sides)
{
	std::vector<EdgeRounding::Polygon> polygons;
	for (const Poly& poly : sides)
	{
		polygons.push_back({ poly.Corners, normalize(poly.Normal) });
		if (polygons.back().Points.size() < 3)
			polygons.back().Points.assign(3, vec3(0.0f));
	}
	EdgeRounding shape;
	shape.Build(polygons, MetalReach, false); // doors must still fill their frames
	return shape;
}

// First surface along a ray, walking the level's own BSP tree from near to far. Surfaces seen from behind do not block.
bool TerrainRefine::Walk(int index, const vec3& origin, const vec3& dir, float tmin, float tmax, Hit& hit) const
{
	while (index >= 0)
	{
		const BspNode& node = Model->Nodes[index];
		vec3 n(node.PlaneX, node.PlaneY, node.PlaneZ);
		float d = dot(n, origin) - node.PlaneW, slope = dot(n, dir);
		float a = d + slope * tmin, b = d + slope * tmax;
		if (a > 0.0f && b > 0.0f) { index = node.Front; continue; }
		if (a < 0.0f && b < 0.0f) { index = node.Back; continue; }
		if (std::abs(slope) < 1e-7f)
		{
			if (Walk(node.Front, origin, dir, tmin, tmax, hit)) return true;
			index = node.Back;
			continue;
		}
		float t = clamp(-d / slope, tmin, tmax);
		if (Walk(a >= 0.0f && slope < 0.0f ? node.Front : node.Back, origin, dir, tmin, t, hit))
			return true;
		vec3 p = origin + dir * t;
		for (int i = index; i >= 0; i = Model->Nodes[i].Plane)
		{
			const BspNode& poly = Model->Nodes[i];
			if (poly.NumVertices < 3 || poly.Surf < 0)
				continue;
			uint32_t flags = Model->Surfaces[poly.Surf].PolyFlags;
			if ((flags & PF_FakeBackdrop) == 0 && (flags & (PF_Invisible | PF_NotSolid | PF_Translucent | PF_Masked | PF_Modulated | PF_Portal)))
				continue;
			vec3 face(poly.PlaneX, poly.PlaneY, poly.PlaneZ);
			if (dot(face, dir) > 0.0f && !(flags & PF_TwoSided))
				continue;
			const int* v = &Model->Vertices[poly.VertPool];
			bool left = false, right = false;
			for (int j = 0; j < poly.NumVertices && !(left && right); j++)
			{
				const vec3& from = Model->Points[v[j]];
				const vec3& to = Model->Points[v[(j + 1) % poly.NumVertices]];
				float side = dot(cross(to - from, p - from), face);
				float slack = length(to - from) * 0.05f;
				left = left || side > slack;
				right = right || side < -slack;
			}
			if (!(left && right))
			{
				hit = { t, &poly };
				return true;
			}
		}
		index = a >= 0.0f && slope < 0.0f ? node.Back : node.Front;
		tmin = t;
	}
	return false;
}

bool TerrainRefine::Trace(const vec3& origin, const vec3& dir, float distance, Hit& hit) const
{
	return Walk(0, origin, dir, 0.0f, distance, hit);
}

// Where rays leave a surface. Light is traced against the original flat shape, so on a rounded edge they start a little
// outside of it: otherwise the light would stop dead where the original polygon did.
vec3 TerrainRefine::LiftOff(const vec3& p, const vec3& flatNormal, const vec3& normal) const
{
	vec3 start = p + flatNormal * 4.0f;
	float lift = 110.0f * std::sqrt(std::max(1.0f - dot(flatNormal, normal), 0.0f));
	Hit hit;
	return lift > 4.0f && !Trace(start, normal, lift + 4.0f, hit) ? start + normal * lift : start;
}

bool TerrainRefine::Sees(const vec3& from, const vec3& to) const
{
	float distance = length(to - from);
	Hit hit;
	return distance < 0.01f || !Trace(from, (to - from) * (1.0f / distance), distance - 2.0f, hit);
}

bool TerrainRefine::SeesSky(const vec3& from, const vec3& dir) const
{
	Hit hit;
	return HasSky && Trace(from, dir, SkyDistance, hit) && (Model->Surfaces[hit.Node->Surf].PolyFlags & PF_FakeBackdrop);
}

float TerrainRefine::LampAmount(const Lamp& lamp, const vec3& p, const vec3& normal) const
{
	vec3 to = lamp.Location - p;
	float distance = length(to);
	if (lamp.Effect == LE_Cylinder)
	{
		float d2 = to.x * to.x + to.y * to.y;
		return distance < lamp.Radius ? std::max(1.0f - d2 / (lamp.Radius * lamp.Radius), 0.0f) : 0.0f;
	}
	if (distance >= lamp.Radius || distance < 0.01f)
		return 0.0f;
	vec3 dir = to * (1.0f / distance);
	const float far = std::sqrt(distance * distance / (lamp.Radius * lamp.Radius) + 0.0001f), far2 = far * far, falloff = std::min((1.0f + 2.0f * (far2 * far) - 3.0f * far2) / far, 1.0f);
	if (lamp.Effect == LE_NonIncidence)
		return falloff;
	float amount = falloff * std::max(dot(dir, normal), 0.0f);
	if (lamp.Effect == LE_StaticSpot || lamp.Effect == LE_Spotlight)
	{
		vec3 forward = Turn::Rotate(lamp.Actor->Rotation).X;
		float cone = 1.0f - lamp.Actor->LightCone * (1.0f / 256.0f);
		amount *= Step(cone, std::min(cone + 0.15f, 1.0f), -dot(dir, forward));
	}
	return amount;
}

vec3 TerrainRefine::RadianceAt(const vec3& p, const vec3& normal) const
{
	auto glow = Glows.find(CellKey((int)std::floor(p.x / GlowSize), (int)std::floor(p.y / GlowSize), (int)std::floor(p.z / GlowSize)));
	if (glow != Glows.end())
	{
		const Glow& g = glow->second[MainAxis(normal)];
		if (g.Area > 0.0f)
			return g.Sum * (1.0f / g.Area);
	}

	auto it = Cells.find(CellKey(CellOf(p.x), CellOf(p.y), CellOf(p.z)));
	if (it == Cells.end())
		return vec3(0.0f);
	vec3 sum(0.0f);
	float total = 0.0f;
	for (const Sample& s : it->second)
	{
		if (s.Area <= 0.0f || dot(s.Normal, normal) < 0.7f)
			continue;
		vec3 d = s.Point - p;
		float w = 1.0f / (dot(d, d) + 400.0f);
		sum += s.Radiance * w;
		total += w;
	}
	const vec3 light = total > 0.0f ? sum * (1.0f / total) : vec3(0.0f);
	const vec3 darkest(0.036f, 0.04f, 0.044f); // the eye gets used to a cave: its walls can still be made out
	return vec3(std::max(light.x, darkest.x), std::max(light.y, darkest.y), std::max(light.z, darkest.z));
}

// Sky light and light bounced off surfaces. The rays are the same everywhere, so neighbouring points never differ by noise.
vec3 TerrainRefine::Gather(const vec3& p, const vec3* normal) const
{
	const int count = 96;
	vec3 sum(0.0f);
	float total = 0.0f;
	for (int i = 0; i < count; i++)
	{
		float z = 1.0f - (2.0f * i + 1.0f) / count, a = i * 2.3999632f, s = std::sqrt(1.0f - z * z);
		vec3 dir(std::cos(a) * s, std::sin(a) * s, z);
		float w = normal ? dot(*normal, dir) : 1.0f;
		if (w <= 0.0f)
			continue;
		total += w;
		Hit hit;
		if (!Trace(p, dir, SkyDistance, hit))
			continue;
		const BspSurface& surface = Model->Surfaces[hit.Node->Surf];
		if (surface.PolyFlags & PF_FakeBackdrop)
			sum += SkyColor * (SkyStrength * w * (0.6f + 0.4f * std::max(z, 0.0f)));
		else
			sum += RadianceAt(p + dir * hit.Distance, normalize(Model->Vectors[surface.vNormal])) * (BounceStrength * w);
	}
	return total > 0.0f ? sum * (1.0f / total) : vec3(0.0f);
}

vec3 TerrainRefine::LightAt(const vec3& p) const
{
	vec3 light = Gather(p, nullptr);
	for (const Lamp& lamp : Lamps)
	{
		float amount = 0.5f * LampAmount(lamp, p, normalize(lamp.Location - p));
		if (amount > 0.005f && Sees(p, lamp.Location))
			light += lamp.Color * amount;
	}
	return light;
}

// What the game makes of the three numbers of a light
static vec3 ColorOf(int hue, int saturation, int brightness)
{
	const float value = 6.512735f * std::sqrt((float)brightness) * (1.0f / 255.0f);
	if (saturation >= 250)
		return vec3(value);
	float white = saturation * 0.4f;
	if (white > 32.0f)
		white += 2.0f;
	const float place = hue / 85.0f, part = place - (int)place, low = white * value * (1.0f / 104.0f), a = (1.0f - part) * value + low * part, b = part * value + low * (1.0f - part);
	return hue < 85 ? vec3(a, b, low) : hue < 170 ? vec3(low, a, b) : vec3(b, low, a);
}

static vec3 LampColor(const UActor* light)
{
	if (!light) // a lantern of the villages
		return vec3(0.62f, 0.37f, 0.165f);
	// those that change, as they are on average: what is written down does not change with them
	const vec3 color = light->LightType == LT_None ? vec3(0.0f) : ColorOf(light->LightHue, light->LightSaturation, light->LightType == LT_Pulse ? light->LightBrightness * 65 / 100 : light->LightBrightness);
	return light->LightType == LT_Flicker ? color * 0.5f : color;
}

void TerrainRefine::GetProbe(const vec3& position, vec3& ambient, bool& sun)
{
	// Between the eight points around it, so that it changes smoothly as things move; points behind a wall do not count
	const float size = 96.0f;
	vec3 cell = position * (1.0f / size);
	int x = (int)std::floor(cell.x), y = (int)std::floor(cell.y), z = (int)std::floor(cell.z);
	ambient = vec3(0.0f);
	sun = false;
	float total = 0.0f;
	for (int i = 0; i < 8; i++)
	{
		int cx = x + (i & 1), cy = y + (i >> 1 & 1), cz = z + (i >> 2);
		vec3 corner = vec3((float)cx, (float)cy, (float)cz) * size;
		float w = (1.0f - std::abs(cell.x - cx)) * (1.0f - std::abs(cell.y - cy)) * (1.0f - std::abs(cell.z - cz));
		if (w <= 0.0f || !Sees(position, corner))
			continue;
		uint64_t key = CellKey(cx, cy, cz);
		auto it = Probes.find(key);
		if (it == Probes.end())
			it = Probes.insert({ key, { Gather(corner, nullptr), SeesSky(corner, SunDirection) } }).first;
		ambient += it->second.Ambient * w;
		sun = sun || it->second.Sun;
		total += w;
	}
	if (total > 0.0f)
		ambient *= 1.0f / total;
	else
		ambient = Gather(position, nullptr);
	sun = sun || SeesSky(position, SunDirection);
}

void TerrainRefine::BuildBake(Bake& bake, int lightMap) const
{
	const int surfaceIndex = LightmapSurface.at(lightMap);
	const BspSurface& surface = Model->Surfaces[surfaceIndex];
	const LightMapIndex& lm = Model->LightMap[lightMap];
	const bool lake = (surface.PolyFlags & PF_Portal) != 0; // it glows with the light of every side
	const bool rock = SurfaceMaterial.count(surfaceIndex) && SurfaceMaterial.at(surfaceIndex) >= 0;

	const vec3 U = Model->Vectors[surface.vTextureU], V = Model->Vectors[surface.vTextureV], base = Model->Points[surface.pBase];
	const vec3 N = Model->Vectors[surface.vNormal];
	const BspNode* plane = SurfaceNodes.at(surfaceIndex).front();
	const vec3 normal(plane->PlaneX, plane->PlaneY, plane->PlaneZ);
	const float det = dot(U, cross(V, N));
	if (std::abs(det) < 1e-9f || lm.UClamp <= 0 || lm.VClamp <= 0)
		return;
	const vec3 stepU = cross(V, N) * (1.0f / det), stepV = cross(N, U) * (1.0f / det);

	const int w = lm.UClamp, h = lm.VClamp;
	bake.Width = w;
	bake.Height = h;
	bake.Light.assign((size_t)w * h, vec3(0.0f));

	std::vector<std::vector<vec3>> polygons;
	for (const BspNode* node : SurfaceNodes.at(surfaceIndex))
		polygons.push_back(NodePolygon(Model, node));

	// Texels hanging over the edge of the surface take the light of the nearest point on it
	auto location = [&](float x, float y)
	{
		vec3 p = base + stepU * (lm.PanX + x * lm.UScale) + stepV * (lm.PanY + y * lm.VScale);
		vec3 nearest = p;
		float best = 1e30f;
		for (const std::vector<vec3>& polygon : polygons)
		{
			bool left = false, right = false;
			vec3 closest = p;
			float closestDistance = 1e30f;
			for (size_t i = 0; i < polygon.size(); i++)
			{
				const vec3& a = polygon[i];
				vec3 ab = polygon[(i + 1) % polygon.size()] - a;
				float side = dot(cross(ab, p - a), normal);
				left = left || side > 0.0f;
				right = right || side < 0.0f;
				vec3 q = a + ab * clamp(dot(p - a, ab) / std::max(dot(ab, ab), 1e-6f), 0.0f, 1.0f);
				float d = dot(q - p, q - p);
				if (d < closestDistance) { closestDistance = d; closest = q; }
			}
			if (!(left && right))
				return p;
			if (closestDistance < best) { best = closestDistance; nearest = closest; }
		}
		return nearest;
	};

	// It changes slowly: work it out on a coarse grid and interpolate
	const int coarse = std::max(1, (int)(48.0f / std::max(lm.UScale * length(stepU), 1.0f)));
	std::vector<vec3> grid((size_t)w * h);
	for (int y = 0; y < h; y++)
	for (int x = 0; x < w; x++)
	{
		if ((x % coarse && x != w - 1) || (y % coarse && y != h - 1))
			continue;
		vec3 p = location((float)x, (float)y);
		vec3 n = rock ? Evaluate(p, normal).Normal : normal;
		grid[(size_t)y * w + x] = lake ? LightAt(LiftOff(p, normal, n) + n * 30.0f) : Gather(LiftOff(p, normal, n), &n);
	}
	for (int y = 0; y < h; y++)
	for (int x = 0; x < w; x++)
	{
		int x0 = x / coarse * coarse, y0 = y / coarse * coarse, x1 = std::min(x0 + coarse, w - 1), y1 = std::min(y0 + coarse, h - 1);
		float fx = x1 > x0 ? (float)(x - x0) / (x1 - x0) : 0.0f, fy = y1 > y0 ? (float)(y - y0) / (y1 - y0) : 0.0f;
		bake.Light[(size_t)y * w + x] = mix(mix(grid[(size_t)y0 * w + x0], grid[(size_t)y0 * w + x1], fx), mix(grid[(size_t)y1 * w + x0], grid[(size_t)y1 * w + x1], fx), fy);
	}
}

void TerrainRefine::FindWater()
{
	std::vector<NaturalWater::Sheet> sheets;
	vec3 falls(0.0f);
	int count = 0;
	for (int pass = 0; pass < 2; pass++)
	{
		for (const BspNode& node : Model->Nodes)
		{
			if (node.NumVertices < 3 || node.Surf < 0 || !Model->Surfaces[node.Surf].Material)
				continue;
			const BspSurface& surface = Model->Surfaces[node.Surf];
			const std::string name = surface.Material->Name;
			NaturalWater::Sheet sheet;
			sheet.Node = &node;
			sheet.Polygon = NodePolygon(Model, &node);
			vec3 center(0.0f);
			for (const vec3& p : sheet.Polygon)
				center += p * (1.0f / sheet.Polygon.size());
			if (pass == 0 && name == "WaterFall2" && std::abs(node.PlaneZ) < 0.5f)
			{
				sheet.What = NaturalWater::Fall;
				vec3 out = normalize(vec3(node.PlaneX, node.PlaneY, 0.0f));
				float open = 0.0f; // it falls clear of the rock: which side is that?
				for (float at : { 0.2f, 0.4f, 0.6f, 0.8f })
				{
					vec3 p = center;
					p.z = mix(sheet.Polygon[0].z, sheet.Polygon[sheet.Polygon.size() / 2].z, at);
					Hit hit;
					open += Trace(p, out, 3000.0f, hit) ? hit.Distance : 3000.0f;
					open -= Trace(p, -out, 3000.0f, hit) ? hit.Distance : 3000.0f;
				}
				sheet.Out = open >= 0.0f ? out : -out;
				for (float at : { 0.15f, 0.4f, 0.65f, 0.9f })
				{
					vec3 p = center;
					p.z = mix(sheet.Polygon[0].z, sheet.Polygon[sheet.Polygon.size() / 2].z, at);
					sheet.Light += LightAt(p + sheet.Out * 60.0f) * 0.25f;
				}
				falls += center;
				count++;
			}
			else if (pass == 1 && (name == "WaterRings" || name == "Pond2") && node.PlaneZ > 0.9f && surface.LightMap >= 0)
			{
				sheet.What = NaturalWater::Lake;
			}
			else if (pass == 1 && count > 0 && (name == "WaterRings2" || name == "Smoke1") && length((center - falls * (1.0f / count)).xy()) < 1500.0f)
				sheet.What = NaturalWater::Hidden;
			else if (pass == 1 && name.find("Fire") != std::string::npos)
			{
				float low = 1e30f, high = -1e30f;
				for (const vec3& p : sheet.Polygon) { low = std::min(low, p.z); high = std::max(high, p.z); }
				sheet.What = high - low > 30.0f ? NaturalWater::Fire : NaturalWater::Hidden; // the logs cut the sheets in pieces: one flame for each large one
			}
			if (sheet.What != NaturalWater::None)
				sheets.push_back(std::move(sheet));
		}
	}
	Water.Build(sheets);
}

void TerrainRefine::FindLamps()
{
	for (const auto& actor : Map.Actors)
	{
		// Lights that a switch can turn on count even while they are off
		if ((actor->Static || actor->NoDelete) && !actor->Corona && ((actor->LightType != LT_None && actor->LightBrightness > 0) || (actor->IsA("Light") && !actor->Static)))
			Lamps.push_back({ actor.get(), actor->Location, LampColor(actor.get()), actor->Reach(), actor->LightEffect, actor->SpecialLit });
	}
	for (const vec4& place : NaturalPlants::LanternLights())
		Lamps.push_back({ nullptr, place.xyz(), LampColor(nullptr), place.w, 0, false });
	auto strength = [](const Lamp& lamp) { return lamp.Radius * (32.0f + (lamp.Actor ? lamp.Actor->LightBrightness : 200)); };
	std::stable_sort(Lamps.begin(), Lamps.end(), [&](const Lamp& a, const Lamp& b) { return strength(a) > strength(b); });
}

// Everything that stands still and stops the light
void TerrainRefine::AddCasters(ShadowCasters& level, const std::vector<const BspNode*>& others)
{
	for (const BspNode& node : Model->Nodes)
	{
		auto it = Patches.find(&node);
		if (it == Patches.end() || it->second->Rock)
			continue;
		Patch& patch = *it->second;
		const uint32_t first = (uint32_t)level.Vertices.size();
		for (const vec3& p : patch.Curved)
			level.Vertices.push_back({ p, vec2() });
		patch.Range = level.Ranges.size();
		for (const auto* list : { &patch.Indices, &patch.Cut })
		{
			for (uint32_t i : *list)
				level.Indices.push_back(first + i);
			level.EndRange();
		}
	}
	Natural.AddCasters(level);
	for (const BspNode* node : others)
	{
		const BspSurface& surface = Model->Surfaces[node->Surf];
		const UTexture* skin = surface.Material;
		const bool holes = skin && ((surface.PolyFlags | skin->Flags) & PF_Masked);
		level.AddPolygon(NodePolygon(Model, node));
		level.EndRange(holes);
	}
	Plants.AddCasters(level);
	for (const auto& actor : Map.Actors)
		if (actor->Static && !actor->Hidden && !Plants.Has(actor.get()) && actor->Mesh)
			fprintf(stderr, "Level: nothing is done about the shadow of %s\n", actor->Name.c_str());
}

const TerrainRefine::Patch* TerrainRefine::GetPatch(const BspNode* node) const
{
	auto it = Patches.find(node);
	return it != Patches.end() ? it->second.get() : nullptr;
}
