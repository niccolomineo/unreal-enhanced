#include "ModExport.h"
#include <zlib.h>

static std::string Folder;
static void Save(const std::string& name, const std::string& text)
{
	FILE* f = fopen((Folder + name).c_str(), "wb");
	if (!f || fwrite(text.data(), 1, text.size(), f) != text.size() || fclose(f)) { fprintf(stderr, "Export: cannot write %s%s\n", Folder.c_str(), name.c_str()); exit(1); }
}

static void SavePicture(const std::string& name, int width, int height, const std::vector<uint8_t>& rgb) // as png
{
	auto number = [](uint32_t v) { return std::string{ (char)(v >> 24), (char)(v >> 16), (char)(v >> 8), (char)v }; };
	auto chunk = [&](const std::string& what) { return number((uint32_t)what.size() - 4) + what + number((uint32_t)crc32(0, (const Bytef*)what.data(), (uInt)what.size())); };
	std::string rows;
	for (int y = 0; y < height; y++) { rows += '\0'; rows.append((const char*)&rgb[(size_t)y * width * 3], (size_t)width * 3); }
	std::string packed(compressBound((uLong)rows.size()), 0);
	uLongf size = (uLongf)packed.size();
	compress2((Bytef*)packed.data(), &size, (const Bytef*)rows.data(), (uLong)rows.size(), 6);
	packed.resize(size);
	Save(name, "\x89PNG\r\n\x1a\n" + chunk("IHDR" + number(width) + number(height) + std::string("\x08\x02\0\0\0", 5)) + chunk("IDAT" + packed) + chunk("IEND"));
}

std::vector<NaturalPlants::Vertex> ModExport::Vertices;
std::vector<uint32_t> ModExport::Indices, ModExport::Simple;
void ModExport::Keep(const NaturalPlants& plants) { Vertices = plants.Vertices; Indices = plants.Indices; Simple = plants.Simple; }

static float Ramp(float lo, float hi, float x) { float t = clamp((x - lo) / (hi - lo), 0.0f, 1.0f); return t * t * (3.0f - 2.0f * t); }
static vec3 Unit(const vec3& v) { float l = length(v); return l > 1e-9f ? v * (1.0f / l) : vec3(0.0f, 0.0f, 1.0f); }

// Everything that stops the light, to follow single rays through
struct ModExport::Bvh
{
	struct Node { vec3 Lo, Hi; int First = 0, Count = 0; }; // Count = 0: First and First + 1 are its halves
	struct Tri { vec3 A, B, C; bool Sky, Leafy = false; int Thing = -1; }; // Thing: that it is part of, if that can break or be carried away
	std::vector<Node> Nodes;
	std::vector<Tri> Tris;

	void Build()
	{
		std::vector<vec3> middle(Tris.size());
		std::vector<uint32_t> order(Tris.size());
		for (size_t i = 0; i < Tris.size(); i++) { order[i] = (uint32_t)i; middle[i] = (Tris[i].A + Tris[i].B + Tris[i].C) * (1.0f / 3.0f); }
		Nodes.assign(1, {});
		std::vector<std::array<int, 3>> todo = { { 0, 0, (int)Tris.size() } };
		while (!todo.empty())
		{
			auto [at, from, to] = todo.back();
			todo.pop_back();
			vec3 lo(1e30f), hi(-1e30f), mlo(1e30f), mhi(-1e30f);
			for (int i = from; i < to; i++)
			{
				const Tri& t = Tris[order[i]];
				for (int k = 0; k < 3; k++)
				{
					lo[k] = std::min({ lo[k], t.A[k], t.B[k], t.C[k] });
					hi[k] = std::max({ hi[k], t.A[k], t.B[k], t.C[k] });
					mlo[k] = std::min(mlo[k], middle[order[i]][k]);
					mhi[k] = std::max(mhi[k], middle[order[i]][k]);
				}
			}
			Nodes[at].Lo = lo;
			Nodes[at].Hi = hi;
			int axis = 0;
			for (int k = 1; k < 3; k++) if (mhi[k] - mlo[k] > mhi[axis] - mlo[axis]) axis = k;
			if (to - from <= 4 || mhi[axis] - mlo[axis] < 0.001f)
			{
				Nodes[at].First = from;
				Nodes[at].Count = to - from;
				continue;
			}
			int half = (from + to) / 2;
			std::nth_element(order.begin() + from, order.begin() + half, order.begin() + to, [&](uint32_t a, uint32_t b) { return middle[a][axis] < middle[b][axis]; });
			Nodes[at].First = (int)Nodes.size();
			Nodes.resize(Nodes.size() + 2);
			todo.push_back({ Nodes[at].First, from, half });
			todo.push_back({ Nodes[at].First + 1, half, to });
		}
		std::vector<Tri> sorted;
		sorted.reserve(Tris.size());
		for (uint32_t i : order) sorted.push_back(Tris[i]);
		Tris.swap(sorted);
	}

	// 0 = nothing within that distance, 1 = something, 2 = the nearest is the sky. any: what it is does not matter
	// without: as if that thing were not there. who: the thing it is part of
	int Hit(const vec3& o, const vec3& d, float distance, bool any, float* where = nullptr, int without = -1, int* who = nullptr) const
	{
		int stack[64], count = 1, found = 0;
		stack[0] = 0;
		const vec3 inv(1.0f / (std::abs(d.x) > 1e-9f ? d.x : 1e-9f), 1.0f / (std::abs(d.y) > 1e-9f ? d.y : 1e-9f), 1.0f / (std::abs(d.z) > 1e-9f ? d.z : 1e-9f));
		while (count)
		{
			const Node& node = Nodes[stack[--count]];
			float near = 0.0f, far = distance;
			for (int k = 0; k < 3; k++)
			{
				float a = (node.Lo[k] - o[k]) * inv[k], b = (node.Hi[k] - o[k]) * inv[k];
				near = std::max(near, std::min(a, b));
				far = std::min(far, std::max(a, b));
			}
			if (near > far)
				continue;
			if (!node.Count)
			{
				const int axis = std::abs(Nodes[node.First].Lo.x - Nodes[node.First + 1].Lo.x) > std::abs(Nodes[node.First].Lo.y - Nodes[node.First + 1].Lo.y) ? 0 : 1;
				const int first = (Nodes[node.First].Lo[axis] < Nodes[node.First + 1].Lo[axis]) == (d[axis] > 0.0f) ? 0 : 1;
				stack[count++] = node.First + 1 - first;
				stack[count++] = node.First + first;
				continue;
			}
			for (int i = node.First; i < node.First + node.Count; i++)
			{
				const Tri& t = Tris[i];
				if (any && t.Sky || without >= 0 && t.Thing == without)
					continue;
				const vec3 e1 = t.B - t.A, e2 = t.C - t.A, p = cross(d, e2);
				const float det = dot(e1, p);
				if (std::abs(det) < 1e-12f) continue;
				const vec3 s = o - t.A, q = cross(s, e1);
				const float u = dot(s, p) / det, v = dot(d, q) / det, h = dot(e2, q) / det;
				if (u < 0.0f || v < 0.0f || u + v > 1.0f || h <= 0.0f || h >= distance) continue;
				if (t.Leafy && ((uint32_t)(u * 6.0f) * 73856093u ^ (uint32_t)(v * 6.0f) * 19349663u ^ (uint32_t)i * 83492791u) * 2654435761u >> 24 > 110) continue; // what is between the leaves of the picture
				if (who) *who = t.Thing;
				if (any) return 1;
				distance = h;
				if (where) *where = h;
				found = t.Sky ? 2 : 1;
			}
		}
		return found;
	}
};

// A model with its light: blocks of texels, one for each triangle or group of them, so that what is blended between them is never another's
struct ModExport::Piece
{
	struct Corner { int Point = 0, Normal = 0; vec2 UV; int Block = 0; vec2 At; };
	struct Face { Corner C[3]; int Group; };
	struct Group { std::string Texture; bool Masked, TwoSided; bool operator==(const Group& o) const { return Texture == o.Texture && Masked == o.Masked && TwoSided == o.TwoSided; } };
	struct Block { int Width, Height; std::vector<vec3> Light; int X = 0, Y = 0; };
	std::string Name;
	vec3 Origin, Axis[3] = { vec3(1.0f, 0.0f, 0.0f), vec3(0.0f, 1.0f, 0.0f), vec3(0.0f, 0.0f, 1.0f) };
	vec3 Own(const vec3& v) const { return vec3(dot(v, Axis[0]), dot(v, Axis[1]), dot(v, Axis[2])); }
	std::vector<vec3> Points, Normals;
	std::vector<Group> Groups;
	std::vector<Block> Blocks;
	std::vector<Face> Lods[3];
	std::vector<vec3> Tones; // of grass: the colour of each card; it has no light of its own
	float Until[2] = { 0.0f, 0.0f }; // how far the first and the second of them are used
	int Width = 64, Height = 64;

	int GroupOf(const std::string& texture, bool masked, bool twoSided)
	{
		Group g{ texture, masked, twoSided };
		auto it = std::find(Groups.begin(), Groups.end(), g);
		if (it == Groups.end()) { Groups.push_back(g); return (int)Groups.size() - 1; }
		return (int)(it - Groups.begin());
	}
	int Add(const vec3& p, const vec3& n) { Points.push_back(p); Normals.push_back(n); return (int)Points.size() - 1; }

	void Pack()
	{
		std::vector<Block*> order;
		size_t area = 0;
		for (Block& b : Blocks) { order.push_back(&b); area += (size_t)b.Width * b.Height; }
		std::sort(order.begin(), order.end(), [](const Block* a, const Block* b) { return a->Height != b->Height ? a->Height > b->Height : a->Width > b->Width; });
		while ((size_t)Width * Height < area) (Width <= Height ? Width : Height) *= 2;
		while (true)
		{
			int x = 0, y = 0, row = 0;
			for (Block* b : order)
			{
				if (x + b->Width > Width) { x = 0; y += row; row = 0; }
				b->X = x;
				b->Y = y;
				x += b->Width;
				row = std::max(row, b->Height);
			}
			if (y + row <= Height) return;
			(Width <= Height ? Width : Height) *= 2;
		}
	}

	// A wall hanging down behind the border, where the next model may be coarser
	void AddSkirts(float deep)
	{
		for (std::vector<Face>& lod : Lods)
		{
			auto key = [&](int p) { const vec3 q = Points[p] * 8.0f; return std::array<int, 3>{ (int)std::lround(q.x), (int)std::lround(q.y), (int)std::lround(q.z) }; };
			std::map<std::array<std::array<int, 3>, 2>, std::pair<int, std::pair<const Face*, int>>> edges;
			for (const Face& f : lod)
				for (int k = 0; k < 3; k++)
				{
					auto a = key(f.C[k].Point), b = key(f.C[(k + 1) % 3].Point);
					if (a > b) std::swap(a, b);
					auto& edge = edges[{ a, b }];
					edge.first++;
					edge.second = { &f, k };
				}
			std::vector<Face> more;
			for (const auto& it : edges)
			{
				if (it.second.first != 1) continue;
				const Face& f = *it.second.second.first;
				const int k = it.second.second.second;
				Corner a = f.C[k], b = f.C[(k + 1) % 3], c = b, d = a;
				const vec3 along = Unit(Points[b.Point] - Points[a.Point]), over = Points[f.C[(k + 2) % 3].Point] - Points[a.Point];
				const vec3 in = Unit(over - along * dot(over, along)) * (deep * 0.1f); // leans under the ground: where that ends at a wall it would else lie in the same plane as the wall
				c.Point = Add(Points[b.Point] - Normals[b.Normal] * deep + in, Normals[b.Normal]); c.Normal = b.Normal;
				d.Point = Add(Points[a.Point] - Normals[a.Normal] * deep + in, Normals[a.Normal]); d.Normal = a.Normal;
				more.push_back({ { b, a, c }, f.Group });
				more.push_back({ { a, d, c }, f.Group });
			}
			lod.insert(lod.end(), more.begin(), more.end());
		}
	}

	void Write() // y and z change places in these files, and textures stand on their head
	{
		for (int l = 0; l < 3; l++)
		{
			if (Lods[l].empty()) continue;
			std::string points, uv, light, normals, faces;
			std::vector<int> place(Points.size(), -1), turned(Normals.size(), -1);
			int usedPoints = 0, usedNormals = 0, corners = 0, group = -1, shown = 0;
			char line[200];
			std::stable_sort(Lods[l].begin(), Lods[l].end(), [](const Face& a, const Face& b) { return a.Group < b.Group; });
			for (const Face& f : Lods[l])
			{
				if (f.Group != group) { group = f.Group; snprintf(line, sizeof(line), "g Group%d\nusemtl %d\n", shown, shown); shown++; faces += line; }
				faces += "f";
				for (const Corner& c : { f.C[2], f.C[1], f.C[0] }) // mirrored, so they turn the other way
				{
					if (place[c.Point] < 0)
					{
						place[c.Point] = ++usedPoints;
						const vec3 p = Own(Points[c.Point] - Origin);
						snprintf(line, sizeof(line), "v %.3f %.3f %.3f\n", p.x, p.z, p.y);
						points += line;
					}
					if (turned[c.Normal] < 0)
					{
						turned[c.Normal] = ++usedNormals;
						const vec3 n = Own(Normals[c.Normal]);
						snprintf(line, sizeof(line), "vn %.3f %.3f %.3f\n", n.x, n.z, n.y);
						normals += line;
					}
					const Block& b = Blocks[c.Block];
					snprintf(line, sizeof(line), "vt %.5f %.5f\n", c.UV.x, 1.0f - c.UV.y);
					uv += line;
					snprintf(line, sizeof(line), "vt %.6f %.6f\n", (b.X + c.At.x + 0.5f) / Width, 1.0f - (b.Y + c.At.y + 0.5f) / Height);
					light += line;
					corners++;
					snprintf(line, sizeof(line), " %d/%d/%d", place[c.Point], corners, turned[c.Normal]);
					faces += line;
				}
				faces += "\n";
			}
			const std::string name = "Models/" + Name + char('a' + l);
			Save(name + ".obj", points + uv + normals + faces);
			Save(name + "_uv2.obj", points + light + normals + faces);
		}
		std::vector<uint8_t> rgb((size_t)Width * Height * 3, 0);
		for (const Block& b : Blocks)
			for (int y = 0; y < b.Height; y++)
				for (int x = 0; x < b.Width; x++)
					for (int k = 0; k < 3; k++)
						rgb[((size_t)(b.Y + y) * Width + b.X + x) * 3 + k] = (uint8_t)std::lround(clamp(b.Light[(size_t)y * b.Width + x][k], 0.0f, 1.0f) * 255.0f);
		SavePicture("Textures/" + Name + ".png", Width, Height, rgb);
	}
};

// What the scene shader does, for one point, with single rays instead of shadow maps
struct ModExport::Light
{
	const TerrainRefine& Terrain;
	const Bvh& Scene;
	std::vector<int> Near; // lamps that reach this piece
	void Choose(const vec3& center, float radius)
	{
		Near.clear();
		for (int i = 0; i < (int)Terrain.Lamps.size(); i++)
			if (length(Terrain.Lamps[i].Location - center) < Terrain.Lamps[i].Radius + radius)
				Near.push_back(i);
	}
	static vec3 Expose(const vec3& light) { return light * (6.8f / (1.0f + 0.3f * 6.8f * std::max(light.x, std::max(light.y, light.z)))); }

	// That engine shows a texel as (2 * texture * light) ^ (1 / 1.7): what to put there for a colour to be seen. skin: average of the texture
	// twice: the texture is its own macro texture too, which brings its contrast back; the engine multiplies by it with its value raised by (red - 0.1)
	static vec3 Ink(const vec3& seen, vec3 skin, bool twice)
	{
		const float value = std::max({ skin.x, skin.y, skin.z, 0.03f });
		if (twice) skin = skin * skin * (std::max(value + skin.x - 0.1f, 0.05f) / value);
		auto one = [](float c, float t) { return std::pow(std::max(c, 0.0f), 1.7f) / (2.0f * std::max(t, 0.03f)); };
		return vec3(one(seen.x, skin.x), one(seen.y, skin.y), one(seen.z, skin.z));
	}

	// special: -1 = lit by every lamp, 0 or 1 = by those alone. without: as if that thing were not there. by: the things that take some of the light
	vec3 At(const vec3& p, const vec3& N, const vec3& n, const vec3& around, bool leaf, int special, int without = -1, std::set<int>* by = nullptr) const
	{
		auto hit = [&](const vec3& o, const vec3& d, float distance, bool any)
		{
			int who = -1;
			const int found = Scene.Hit(o, d, distance, any, nullptr, without, by ? &who : nullptr);
			if (found == 1 && who >= 0) by->insert(who);
			return found;
		};
		vec3 light = around * (1.0f + 0.45f * (n.z - N.z));
		if (!leaf) // corners get less of it
		{
			const vec3 x = Unit(cross(N, std::abs(N.z) < 0.9f ? vec3(0.0f, 0.0f, 1.0f) : vec3(1.0f, 0.0f, 0.0f))), y = cross(N, x);
			float open = 0.0f;
			const int count = 14;
			for (int i = 0; i < count; i++)
			{
				const float r = std::sqrt((i + 0.5f) / count), a = i * 2.3999632f;
				open += hit(p + N * 2.0f, x * (r * std::cos(a)) + y * (r * std::sin(a)) + N * std::sqrt(1.0f - r * r), 110.0f, true) ? 0.0f : 1.0f;
			}
			light *= 0.45f + 0.65f * open / count;
		}
		for (int i : Near)
		{
			const TerrainRefine::Lamp& lamp = Terrain.Lamps[i];
			if (special >= 0 && (int)lamp.Special != special) continue;
			const vec3 to = lamp.Location - p;
			const float distance = length(to);
			if (distance >= lamp.Radius || distance < 0.01f) continue;
			const vec3 L = to * (1.0f / distance);
			float amount = leaf && lamp.Effect != LE_Cylinder ? Terrain.LampAmount(lamp, p, L) * std::abs(dot(n, L)) : Terrain.LampAmount(lamp, p, n) * (lamp.Effect == LE_Cylinder || lamp.Effect == LE_NonIncidence ? 1.0f : Ramp(-0.05f, 0.1f, dot(N, L)));
			const float seen = amount * std::max(lamp.Color.x, std::max(lamp.Color.y, lamp.Color.z));
			if (seen < 0.004f) continue;
			amount *= 1.0f - 0.004f / seen;
			const vec3 start = p + (leaf ? L * 2.5f : N * 2.0f + L);
			const float reach = length(lamp.Location - start) - 3.0f;
			if (reach > 0.0f && hit(start, Unit(lamp.Location - start), reach, true)) continue;
			light += lamp.Color * amount;
		}
		if (Terrain.HasSky)
		{
			const vec3 S = TerrainRefine::SunDirection;
			const float amount = leaf ? std::abs(dot(n, S)) : std::max(dot(n, S), 0.0f) * Ramp(-0.05f, 0.1f, dot(N, S));
			if (amount > 0.004f)
			{
				const vec3 x = Unit(cross(S, vec3(0.0f, 0.0f, 1.0f))), y = cross(S, x);
				float lit = 0.0f;
				for (int i = 0; i < 4; i++) // it is not a point
					lit += 0.25f * (hit(p + (leaf ? S * 2.5f : N * 2.0f + S), Unit(S + x * (0.006f * (i & 1 ? 1.0f : -1.0f)) + y * (0.006f * (i & 2 ? 1.0f : -1.0f))), 60000.0f, false) == 2 ? 1.0f : 0.0f);
				light += TerrainRefine::SunColor * (amount * lit);
			}
		}
		return light;
	}
};

static vec3 Unpack(const int16_t* e)
{
	vec3 n(e[0] / 32767.0f, e[1] / 32767.0f, 0.0f);
	n.z = 1.0f - std::abs(n.x) - std::abs(n.y);
	if (n.z < 0.0f) { const float x = n.x; n.x = (1.0f - std::abs(n.y)) * (x < 0.0f ? -1.0f : 1.0f); n.y = (1.0f - std::abs(x)) * (n.y < 0.0f ? -1.0f : 1.0f); }
	return Unit(n);
}

static vec3 Average(UTexture* texture)
{
	if (!texture || !texture->Readable()) return vec3(0.35f);
	vec3 sum(0.0f);
	for (uint8_t i : texture->Pixels) sum += texture->Palette[i];
	return sum * (1.0f / (float)texture->Pixels.size());
}

void ModExport::Write(TerrainRefine& terrain, const Casters& all, const std::string& folder)
{
	Folder = folder + "/";
	const vec3 focus(6100.0f, -7900.0f, -1100.0f); // what is near that place comes in full detail
	UModel* model = terrain.Model;
	auto nameOf = [](UTexture* t) { return t ? t->Package + "." + t->Name : std::string("Plain"); };
	const vec3 hullLooks(0.186f, 0.144f, 0.115f), hullSkin(0.409f, 0.318f, 0.256f); // the averages of hull.py
	// Bright enough to be their own macro texture: for the others the light would have to go beyond its most (measured: at most 16% of their light does, against 36% and more)
	const std::set<std::string> deep = { "UnrealShare.JTree51", "UnrealShare.JTree71", "UnrealShare.JPlant41", "NaliCast.wib", "NaliCast.wbase3", "NaliCast.wood1", "NaliCast.wrcs", "Mine.MBRKWL1A", "Mine.Mbrkbase2", "Mine.Rust2", "GenIn.Rustroof", "GenIn.Rotwood2" };
	auto started = std::chrono::steady_clock::now();
	auto say = [&](const std::string& what) { fprintf(stderr, "Export: %s after %.1f s\n", what.c_str(), std::chrono::duration<float>(std::chrono::steady_clock::now() - started).count()); };

	std::string water; // the lakes and falls: what kind, the light there, and their corners
	for (const NaturalWater::Sheet& sheet : terrain.Water.Sheets)
	{
		const char* kinds[] = { "none", "hidden", "lake", "fall", "fire" };
		char line[200];
		snprintf(line, sizeof(line), "water %s %s %.3f %.3f %.4f %.4f %.4f", kinds[sheet.What], nameOf(model->Surfaces[sheet.Node->Surf].Material).c_str(), sheet.Out.x, sheet.Out.y, sheet.Light.x, sheet.Light.y, sheet.Light.z);
		water += line;
		for (const vec3& p : sheet.Polygon) { snprintf(line, sizeof(line), " %.1f,%.1f,%.1f", p.x, p.y, p.z); water += line; }
		water += "\n";
	}
	Save("water.txt", water);
	std::map<size_t, int> things; // of what casts shadows, whose it is
	for (const NaturalPlants::Clump& clump : terrain.Plants.Clumps)
		if (clump.Shades && clump.Count[1] && clump.Thing >= 0 && terrain.Plants.Things[clump.Thing].Hole < 0) things[clump.Caster] = clump.Thing;
	Bvh scene, open; // open: once the walls that can give way have
	std::set<size_t> walls;
	std::map<size_t, uint32_t> gaps;
	std::set<const BspNode*> weak;
	for (const NaturalPlants::Hole& hole : terrain.Plants.Holes)
		for (const BspNode* node : hole.Faces) { const auto& patch = *terrain.Patches.at(node); walls.insert(patch.Range); gaps[patch.Range + 1] = patch.CutCount; weak.insert(node); }
	for (const ShadowCasters* casters : { &all.Level, &all.Sky })
		for (const ShadowCasters::Range& range : casters->Ranges)
		{
			const size_t which = casters == &all.Level ? &range - casters->Ranges.data() : ~(size_t)0;
			auto gap = gaps.find(which);
			if (range.Holes) continue;
			auto owner = things.find(which);
			const int whose = owner == things.end() ? -1 : owner->second;
			for (uint32_t i = range.First; i + 2 < range.First + (gap != gaps.end() ? gap->second : range.Count); i += 3)
			{
				const Bvh::Tri t = { casters->Vertices[casters->Indices[i]].Point, casters->Vertices[casters->Indices[i + 1]].Point, casters->Vertices[casters->Indices[i + 2]].Point, casters == &all.Sky, casters->Vertices[casters->Indices[i]].UV.x > 0.5f && casters == &all.Level, whose };
				if (gap == gaps.end()) scene.Tris.push_back(t);
				if (!walls.count(which)) open.Tris.push_back(t);
			}
		}
	ParallelFor(2, [&](int i) { (i ? open : scene).Build(); });
	say(std::to_string(scene.Tris.size() / 1000) + "k triangles that cast shadows");

	// How deep the lakes are, from our own rock, and the light on them: a grid for each height of water
	{
		std::map<int, std::vector<const NaturalWater::Sheet*>> levels;
		for (const NaturalWater::Sheet& sheet : terrain.Water.Sheets) if (sheet.What == NaturalWater::Lake) levels[(int)std::lround(sheet.Polygon[0].z)].push_back(&sheet);
		for (const auto& it : levels)
		{
			vec2 lo(1e30f), hi(-1e30f);
			for (const auto* sheet : it.second) for (const vec3& p : sheet->Polygon) { lo.x = std::min(lo.x, p.x); lo.y = std::min(lo.y, p.y); hi.x = std::max(hi.x, p.x); hi.y = std::max(hi.y, p.y); }
			const float step = hi.x - lo.x > 4000.0f ? 16.0f : 8.0f, margin = 64.0f;
			const int nx = (int)((hi.x - lo.x + 2.0f * margin) / step) + 1, ny = (int)((hi.y - lo.y + 2.0f * margin) / step) + 1;
			std::vector<std::array<float, 5>> cells((size_t)nx * ny);
			ParallelFor(ny, [&](int y)
			{
				for (int x = 0; x < nx; x++)
				{
					const vec3 p(lo.x - margin + x * step, lo.y - margin + y * step, (float)it.first);
					auto& cell = cells[(size_t)y * nx + x];
					cell = { -1.0f, 0.0f, 0.0f, 0.0f, 0.0f };
					if (terrain.Water.DepthOf(p - vec3(0.0f, 0.0f, 1.0f)) <= 0.0f) continue;
					float deep = 2000.0f;
					scene.Hit(p, vec3(0.0f, 0.0f, -1.0f), 2000.0f, false, &deep);
					float over = 0.0f; // where the rock above the water leans over it, close: that is under the bank
					if (scene.Hit(p, vec3(0.0f, 0.0f, 1.0f), 24.0f, false, &over) == 1) deep = 0.0f;
					const vec3 a = terrain.LightAt(p + vec3(0.0f, 0.0f, 30.0f));
					cell = { deep, a.x, a.y, a.z, scene.Hit(p + vec3(0.0f, 0.0f, 2.0f), TerrainRefine::SunDirection, 60000.0f, false) == 2 ? 1.0f : 0.0f };
				}
			});
			char line[120];
			snprintf(line, sizeof(line), "%d %g %g %g %d %d\n", it.first, lo.x - margin, lo.y - margin, step, nx, ny);
			std::string text = line;
			for (const auto& c : cells) { snprintf(line, sizeof(line), "%.0f %.4f %.4f %.4f %.0f\n", c[0], c[1], c[2], c[3], c[4]); text += line; }
			Save("lake" + std::to_string(-it.first) + ".txt", text);
		}
		std::string falls; // the light along each fall, from its lip down
		for (const NaturalWater::Sheet& sheet : terrain.Water.Sheets)
		{
			if (sheet.What != NaturalWater::Fall) continue;
			const vec3 side(-sheet.Out.y, sheet.Out.x, 0.0f);
			float left = 1e30f, right = -1e30f, low = 1e30f, high = -1e30f;
			for (const vec3& p : sheet.Polygon) { left = std::min(left, dot(p, side)); right = std::max(right, dot(p, side)); low = std::min(low, p.z); high = std::max(high, p.z); }
			const vec3 top = sheet.Out * dot(sheet.Polygon[0], sheet.Out) + side * ((left + right) * 0.5f);
			char line[200];
			snprintf(line, sizeof(line), "fall %.2f %.2f %.1f %.1f %.1f %.5f %.5f", top.x, top.y, high, low, right - left, sheet.Out.x, sheet.Out.y);
			falls += line;
			for (int i = 0; i < 16; i++)
			{
				vec3 p = top + sheet.Out * 90.0f, a(0.0f);
				p.z = mix(high, low, (i + 0.5f) / 16.0f);
				float sun = 0.0f;
				for (int k = -2; k <= 2; k++)
				{
					const vec3 q = p + side * ((right - left) * 0.2f * k);
					a += terrain.LightAt(q) * 0.2f;
					sun += scene.Hit(q, TerrainRefine::SunDirection, 60000.0f, false) == 2 ? 0.2f : 0.0f;
				}
				snprintf(line, sizeof(line), " %.4f,%.4f,%.4f,%.1f", a.x, a.y, a.z, sun);
				falls += line;
			}
			falls += "\n";
		}
		Save("falls.txt", falls);
		say("lakes");
	}

	std::vector<Piece> pieces;
	auto light = [&](const Piece& piece, bool breached = false)
	{
		Light l{ terrain, breached ? open : scene, {} };
		float radius = 0.0f;
		for (const vec3& p : piece.Points) radius = std::max(radius, length(p - piece.Origin));
		l.Choose(piece.Origin, radius);
		return l;
	};
	auto center = [](Piece& piece)
	{
		vec3 lo(1e30f), hi(-1e30f);
		for (const vec3& p : piece.Points) for (int k = 0; k < 3; k++) { lo[k] = std::min(lo[k], p[k]); hi[k] = std::max(hi[k], p[k]); }
		piece.Origin = vec3(std::round((lo.x + hi.x) * 0.5f), std::round((lo.y + hi.y) * 0.5f), std::round((lo.z + hi.z) * 0.5f));
	};
	auto baked = [&](int lightMap, const vec2& uv)
	{
		auto it = terrain.Bakes.find(lightMap);
		if (it == terrain.Bakes.end() || it->second->Width <= 0) return vec3(0.05f);
		const TerrainRefine::Bake& b = *it->second;
		const float x = clamp(uv.x * b.Width - 0.5f, 0.0f, b.Width - 1.0f), y = clamp(uv.y * b.Height - 0.5f, 0.0f, b.Height - 1.0f);
		const int x0 = (int)x, y0 = (int)y, x1 = std::min(x0 + 1, b.Width - 1), y1 = std::min(y0 + 1, b.Height - 1);
		return mix(mix(b.Light[(size_t)y0 * b.Width + x0], b.Light[(size_t)y0 * b.Width + x1], x - x0), mix(b.Light[(size_t)y1 * b.Width + x0], b.Light[(size_t)y1 * b.Width + x1], x - x0), y - y0);
	};
	std::set<std::string> hidden;
	std::unordered_map<UTexture*, vec3> average;
	for (UTexture* t : terrain.Textures) average[t] = Average(t);

	// The rock. Every model covers a cube of the level; fine near the focus, coarse far from it
	NaturalTerrain& natural = terrain.Natural;
	std::vector<const TerrainRefine::Patch*> patchOf(natural.Sources.size());
	std::vector<int> mapOf(natural.Sources.size(), -1);
	for (auto& it : terrain.Patches)
		if (it.second->Source >= 0) { patchOf[it.second->Source] = it.second.get(); mapOf[it.second->Source] = model->Surfaces[it.first->Surf].LightMap; hidden.insert(nameOf(model->Surfaces[it.first->Surf].Material)); }
	std::vector<NaturalTerrain::Chunk*> chunks;
	for (auto& c : natural.Chunks) chunks.push_back(c.get());
	std::map<const NaturalTerrain::Chunk*, float> walked; // how near one gets to it
	for (auto* c : chunks) walked[c] = 1e30f;
	ParallelFor((int)chunks.size(), [&](int i) { float& near = walked.at(chunks[i]); for (const vec3& e : terrain.Plants.Eyes) near = std::min(near, length(e - chunks[i]->Center) - chunks[i]->Radius); });
	auto levelOf = [&](const NaturalTerrain::Chunk* c) { const float d = length(c->Center - focus) - c->Radius; return d < 1500.0f ? 2 : d < 4200.0f || walked.at(c) < 300.0f ? 1 : 0; };
	std::vector<TerrainVertex> fineVertices;
	std::vector<uint32_t> fineIndices;
	{
		uint32_t vertices = 0, indices = 0;
		for (auto* c : chunks)
			if (levelOf(c) == 2) { auto& m = c->Meshes[2]; natural.Count(*c, 2, m.VertexCount, m.IndexCount); m.FirstVertex = vertices; m.FirstIndex = indices; vertices += m.VertexCount; indices += m.IndexCount; }
		fineVertices.resize(vertices);
		fineIndices.resize(indices);
		ParallelFor((int)chunks.size(), [&](int i) { if (levelOf(chunks[i]) == 2) natural.Generate(*chunks[i], 2, fineVertices, fineIndices); });
	}
	std::map<std::array<int, 4>, std::vector<NaturalTerrain::Chunk*>> cells;
	for (auto* c : chunks) { const int l = levelOf(c); const float size = l == 2 ? 250.0f : l == 1 ? 900.0f : 1800.0f; /* small ones near: a shadow costs as much as all the triangles of the pieces it touches */ cells[{ l, (int)std::floor(c->Center.x / size), (int)std::floor(c->Center.y / size), (int)std::floor(c->Center.z / size) }].push_back(c); }
	std::vector<std::pair<std::array<int, 4>, std::vector<NaturalTerrain::Chunk*>>> rocks;
	for (auto& it : cells) // no model may have more than 65535 points
	{
		size_t points = 0;
		rocks.push_back({ it.first, {} });
		for (auto* c : it.second)
		{
			const size_t more = c->Meshes[it.first[0]].VertexCount;
			if (points + more > 52000) { rocks.push_back({ it.first, {} }); points = 0; }
			points += more;
			rocks.back().second.push_back(c);
		}
	}
	// Where two grounds meet, pictures with some of both (mod.py makes them) instead of a border from one triangle to the next
	struct Cloth { std::string Name; vec3 Average; float Size; };
	std::vector<Cloth> cloths;
	std::map<std::pair<UTexture*, UTexture*>, int> clothOf; // one ground alone, or the first of three with a quarter, a half and three quarters of the second
	auto before = [&](UTexture* a, float sizeA, UTexture* b, float sizeB) { return sizeA != sizeB ? sizeA > sizeB : nameOf(a) < nameOf(b); };
	std::string mixes;
	for (const TerrainRefine::Patch* patch : patchOf)
		for (int a = 0; patch && a < 3; a++)
		{
			if (!patch->Materials[a]) continue;
			UTexture* one = patch->Materials[a];
			const float size = patch->Sizes[a];
			if (clothOf.emplace(std::pair<UTexture*, UTexture*>{ one, nullptr }, (int)cloths.size()).second) cloths.push_back({ nameOf(one), average.at(one), size });
			for (int b = 0; b < 3; b++)
			{
				UTexture* two = b != a && patch->Materials[b] ? patch->Materials[b] : nullptr;
				const float other = patch->Sizes[b];
				if (!two || two == one || !before(one, size, two, other) || !clothOf.emplace(std::pair<UTexture*, UTexture*>{ one, two }, (int)cloths.size()).second) continue;
				for (int q = 1; q < 4; q++)
				{
					char line[200];
					snprintf(line, sizeof(line), "Mix%03d", (int)cloths.size());
					cloths.push_back({ line, mix(average.at(one), average.at(two), q * 0.25f), size });
					snprintf(line, sizeof(line), "mix %s %s %s %d %d\n", cloths.back().Name.c_str(), nameOf(one).c_str(), nameOf(two).c_str(), std::max((int)std::lround(size / other), 1), q);
					mixes += line;
				}
			}
		}
	auto clothAt = [&](const TerrainRefine::Patch& patch, UTexture* const* skins, const vec3& w, const vec3& p)
	{
		int a = -1, b = -1;
		for (int k = 0; k < 3; k++)
			if (skins[k]) { if (a < 0 || w[k] > w[a]) { b = a; a = k; } else if (b < 0 || w[k] > w[b]) b = k; }
		if (b < 0 || w[b] < 0.02f || skins[a] == skins[b]) return clothOf.at({ skins[a], nullptr });
		if (!before(skins[a], patch.Sizes[a], skins[b], patch.Sizes[b])) std::swap(a, b);
		const int of = (int)std::floor(4.0f * (w[b] / (w[a] + w[b]) + 0.14f * NaturalRock::Noise(p * (1.0f / 57.0f))) + 0.5f);
		return of < 1 ? clothOf.at({ skins[a], nullptr }) : of > 3 ? clothOf.at({ skins[b], nullptr }) : clothOf.at({ skins[a], skins[b] }) + of - 1;
	};
	// The ground that lies in the shadow of something that can break or be carried off: how much lighter it is without that, laid over it once it is gone
	struct Lighter { int Thing; vec3 P[3], N[3]; int Width, Height; std::vector<vec3> Times; };
	std::vector<std::vector<Lighter>> lighter(rocks.size());
	auto times = [](const vec3& with, const vec3& without) { vec3 t; for (int k = 0; k < 3; k++) t[k] = clamp(without[k] / std::max(with[k], 0.01f), 1.0f, 2.25f); return t; };
	auto shows = [](const vec3& t) { return std::max(t.x, std::max(t.y, t.z)) > 1.02f; };
	const size_t firstRock = pieces.size();
	pieces.resize(firstRock + rocks.size());
	std::vector<Piece> meadows(rocks.size());
	ParallelFor((int)rocks.size(), [&](int r)
	{
		Piece& piece = pieces[firstRock + r];
		Piece& meadow = meadows[r];
		char name[32];
		snprintf(name, sizeof(name), "Rock%03d", r);
		piece.Name = name;
		snprintf(name, sizeof(name), "Grass%03d", r);
		meadow.Name = name;
		const int level = rocks[r].first[0], n = 1 << level;
		const TerrainVertex* vertices = (level == 2 ? fineVertices : natural.Vertices).data();
		const uint32_t* indices = level == 2 ? fineIndices.data() : natural.Indices.data();
		auto position = [&](const TerrainVertex& v) { return v.Base + vec3(v.Detail[0], v.Detail[1], v.Detail[2]) * (128.0f / 32767.0f); };
		for (auto* c : rocks[r].second)
			for (uint32_t i = 0; i < c->Meshes[level].VertexCount; i++)
				piece.Points.push_back(position(vertices[c->Meshes[level].FirstVertex + i]));
		center(piece);
		Light shade = light(piece);
		piece.Until[0] = level == 2 ? 1500.0f : level == 1 ? 3000.0f : 0.0f;
		piece.Until[1] = level == 2 ? 3500.0f : 0.0f;
		size_t base = 0;
		struct Look { vec3 Seen; int Cloth; }; // of every point: its colour, and what covers it
		std::vector<Look> looks;
		for (auto* c : rocks[r].second)
		{
			const auto& mesh = c->Meshes[level];
			const auto& source = natural.Sources[c->Source];
			const TerrainRefine::Patch& patch = *patchOf[c->Source];
			UTexture* skins[3] = {};
			vec3 averages[3] = {};
			for (int k = 0; k < 3; k++)
				if (patch.Materials[k]) { skins[k] = patch.Materials[k]; averages[k] = average.at(skins[k]); }
			std::vector<vec3> glow(mesh.VertexCount), blend(mesh.VertexCount), weight(mesh.VertexCount);
			std::map<int, std::vector<vec3>> gone; // the light without each of the things around, against that with it
			for (uint32_t i = 0; i < mesh.VertexCount; i++)
			{
				const TerrainVertex& v = vertices[mesh.FirstVertex + i];
				const vec3 n = Unpack(v.Normals + 2), N = Unpack(v.Normals), p = piece.Points[base + i];
				const float hollow = v.Detail[3] / 32767.0f, ground = Ramp(0.75f, 0.95f, N.z);
				const vec3 from = v.Base + vec3(v.Shadow[0], v.Shadow[1], v.Shadow[2]) * (128.0f / 32767.0f), around = baked(mapOf[c->Source], v.LightUV);
				std::set<int> by;
				glow[i] = Light::Expose(shade.At(from, N, n, around, false, -1, -1, &by) * hollow);
				for (int t : by)
				{
					const vec3 more = times(glow[i], Light::Expose(shade.At(from, N, n, around, false, -1, t) * hollow));
					if (shows(more)) gone.emplace(t, std::vector<vec3>(mesh.VertexCount, vec3(1.0f))).first->second[i] = more;
				}
				piece.Normals.push_back(n);
				vec3 w(v.Weights[0] / 255.0f, v.Weights[1] / 255.0f, 0.0f);
				w.z = std::max(1.0f - w.x - w.y, 0.0f);
				for (int k = 0; k < 3; k++) if (!skins[k]) w[k] = 0.0f;
				weight[i] = w * (1.0f / std::max(w.x + w.y + w.z, 0.001f));
				vec3 mixed = averages[0] * weight[i].x + averages[1] * weight[i].y + averages[2] * weight[i].z;
				mixed = vec3(std::pow(mixed.x, 0.85f), std::pow(mixed.y, 0.85f), std::pow(mixed.z, 0.85f));
				mixed = mix(vec3(mixed.x * 0.3f + mixed.y * 0.6f + mixed.z * 0.1f), mixed, mix(0.7f, 0.9f, ground));
				blend[i] = mixed * (1.0f + 0.2f * NaturalRock::Noise(p * (1.0f / 430.0f)) + 0.12f * NaturalRock::Noise(p * (1.0f / 140.0f)));
				looks.push_back({ glow[i] * blend[i], clothAt(patch, skins, weight[i], p) });
			}
			auto row = [](int size, int i, int k) { return k * (size + 1) - k * (k - 1) / 2 + i; };
			std::vector<uint32_t> ids((size_t)(n + 1) * (n + 2) / 2);
			const uint32_t* index = indices + mesh.FirstIndex;
			for (uint32_t t : c->Triangles)
			{
				for (int k = 0; k < n; k++)
					for (int i = 0; i + k < n; i++)
					{
						ids[row(n, i, k)] = index[0];
						ids[row(n, i + 1, k)] = index[1];
						ids[row(n, i, k + 1)] = index[2];
						index += i + k + 1 < n ? 6 : 3;
					}
				const uint32_t* s = &source.Indices[t];
				const vec3 facing = source.Facing[s[0]] + source.Facing[s[1]] + source.Facing[s[2]];
				const int axis = std::abs(facing.z) > std::max(std::abs(facing.x), std::abs(facing.y)) ? 2 : std::abs(facing.x) > std::abs(facing.y) ? 0 : 1;
				std::map<int, int> blocks; // of each ground
				for (int l = 0; l <= level; l++)
				{
					const int step = 1 << l;
					auto emit = [&](std::array<int, 2> a, std::array<int, 2> b, std::array<int, 2> d)
					{
						const std::array<int, 2> at[3] = { a, b, d };
						uint32_t v[3];
						vec3 w(0.0f), middle(0.0f);
						for (int j = 0; j < 3; j++) { v[j] = ids[row(n, at[j][0], at[j][1])]; w += weight[v[j]] * (1.0f / 3.0f); middle += piece.Points[base + v[j]] * (1.0f / 3.0f); }
						const int best = clothAt(patch, skins, w, middle);
						const Cloth& cloth = cloths[best];
						if (blocks.emplace(best, (int)piece.Blocks.size()).second)
						{
							Piece::Block block{ n + 1, n + 1, std::vector<vec3>((size_t)(n + 1) * (n + 1)) };
							auto texel = [&](int i, int k) { const uint32_t id = ids[row(n, i, k)]; return Light::Ink(glow[id] * blend[id], cloth.Average, false); };
							for (int k = 0; k <= n; k++)
								for (int i = 0; i <= n; i++)
								{
									vec3 c1 = i + k <= n ? texel(i, k) : vec3(0.0f);
									if (i + k > n) // beyond the long side: what makes the blend across it straight
									{
										const int over = i + k - n, i0 = std::max(i - (over + 1) / 2, 0), k0 = std::max(n - i0, 0);
										c1 = texel(std::min(i0, n), std::min(k0, n));
									}
									block.Light[(size_t)k * (n + 1) + i] = c1;
								}
							piece.Blocks.push_back(std::move(block));
						}
						Piece::Face face;
						face.Group = piece.GroupOf(cloth.Name, false, false);
						const float size = 1.0f / cloth.Size;
						for (int j = 0; j < 3; j++)
						{
							const vec3& p = piece.Points[base + v[j]];
							const vec2 uv = axis == 0 ? vec2(p.y, -p.z) : axis == 1 ? vec2(p.x, -p.z) : vec2(p.x, p.y);
							face.C[j] = { (int)(base + v[j]), (int)(base + v[j]), uv * size, blocks[best], vec2((float)at[j][0], (float)at[j][1]) };
						}
						piece.Lods[l].push_back(face);
						for (const auto& g : gone)
						{
							const vec3 more[3] = { g.second[v[0]], g.second[v[1]], g.second[v[2]] };
							if (l || !shows(more[0]) && !shows(more[1]) && !shows(more[2])) continue;
							Lighter spot{ g.first, {}, {}, 2, 2, { more[0], more[1], more[2], (more[1] + more[2]) * 0.5f } };
							for (int j = 0; j < 3; j++) { spot.P[j] = piece.Points[base + v[j]]; spot.N[j] = piece.Normals[base + v[j]]; }
							lighter[r].push_back(std::move(spot));
						}
					};
					for (int k = 0; k < n; k += step)
						for (int i = 0; i + k < n; i += step)
						{
							emit({ i, k }, { i + step, k }, { i, k + step });
							if (i + k + step < n) emit({ i + step, k }, { i + step, k + step }, { i, k + step });
						}
				}
			}

			// Grass: cards standing on it, in the colour of the ground they grow from
			for (const auto& tufts : c->Tufts)
				for (const auto& tuft : tufts)
				{
					if (level < 2 && walked.at(c) > 250.0f) break;
					uint32_t seed = tuft.Seed;
					auto random = [&] { seed = (seed ^ seed >> 15) * 2246822519u + 6361u; return (seed >> 8 & 0xffff) / 65535.0f; };
					const uint32_t* s = &source.Indices[tuft.Triangle];
					float a = random(), b = random();
					if (a + b > 1.0f) { a = 1.0f - a; b = 1.0f - b; }
					const float w[3] = { 1.0f - a - b, a, b };
					auto at = [&](const auto& list) { return list[s[0]] * w[0] + list[s[1]] * w[1] + list[s[2]] * w[2]; };
					const vec3 flat = at(source.Flat), up = Unit(at(source.Normal));
					NaturalRock::Ground g;
					g.Floor = at(source.Floor); g.High = at(source.High); g.Vast = at(source.Vast); g.Deep = at(source.Deep);
					const float grass = at(source.Weights)[source.Grass] * g.Floor;
					const float lush = clamp((grass - 0.35f) * 2.5f, 0.0f, 1.0f) * clamp(0.75f + 1.1f * NaturalRock::Noise(flat * (1.0f / 170.0f)) + 0.4f * NaturalRock::Noise(flat * (1.0f / 45.0f)), 0.0f, 1.2f);
					if (lush < random() * 0.6f || random() < 0.1f) continue;
					const vec3 root = at(source.Smooth) + at(source.Way) * NaturalRock::At(flat, g, 2, false).Height - up * 1.5f;
					if (std::any_of(terrain.Plants.Rooms.begin(), terrain.Plants.Rooms.end(), [&](const vec4& r) { return length((root - r.xyz()).xy()) < r.w && std::abs(root.z - r.z) < 80.0f; })) continue;
					const float turn = random() * 6.2831853f, tall = (15.0f + 17.0f * random()) * (0.6f + 0.4f * lush), wide = 17.0f + 9.0f * random(), lean = 5.0f * (random() - 0.5f), chance = random();
					const vec3 across(std::cos(turn) * wide, std::sin(turn) * wide, 0.0f), over(-std::sin(turn) * lean, std::cos(turn) * lean, tall);
					const vec3 corners[4] = { root - across, root + across, root - across + over, root + across + over };
					vec3 tone = averages[source.Grass] * mix(vec3(0.75f, 1.05f, 0.5f), vec3(1.55f, 1.4f, 0.85f), chance);
					const vec3 around = baked(mapOf[c->Source], at(source.LightUV));
					std::set<int> by;
					vec3 light = Light::Expose(shade.At(root + up * 9.0f, up, up, around, false, -1, -1, &by));
					for (int t : by) { const vec3 more = times(light, Light::Expose(shade.At(root + up * 9.0f, up, up, around, false, -1, t))); for (int k = 0; k < 3; k++) light[k] *= std::sqrt(more[k]); } // half of the shadow of what may not stay: it cannot get lighter later
					const vec3 lit = Light::Ink(light * tone, vec3(0.5f), false);
					const int block = (int)meadow.Blocks.size(), first = (int)meadow.Points.size();
					meadow.Blocks.push_back({ 1, 1, { lit } });
					meadow.Tones.push_back(lit);
					for (const vec3& p : corners) meadow.Add(p, up);
					const int group = meadow.GroupOf("GrassCard", true, true), side = (int)(random() * 4.0f) & 3;
					const float u0 = side * 0.25f, u1 = u0 + 0.5f;
					auto corner = [&](int k) { return Piece::Corner{ first + k, first + k, vec2(k & 1 ? u1 : u0, k & 2 ? 0.03f : 0.97f), block, vec2(0.0f) }; };
					const size_t which = meadow.Blocks.size();
					for (int l = 0; l < 3; l++)
						if (l == 0 || which % (l == 1 ? 3 : 12) == 0)
						{
							meadow.Lods[l].push_back({ { corner(0), corner(1), corner(2) }, group });
							meadow.Lods[l].push_back({ { corner(1), corner(3), corner(2) }, group });
						}
				}
			base += mesh.VertexCount;
		}
		// From farther away: the points of each small cube become one. Seen across the valley there would else be millions of triangles of a pixel each
		auto coarser = [&](int from, int to, float size)
		{
			struct Cube { vec3 Sum = vec3(0.0f); int Count = 0, Best = -1; float Off = 1e30f; };
			std::map<std::array<int, 3>, Cube> cubes;
			// The points along its border stay where they are: the next model has the same ones, and no crack opens between the two
			std::map<std::array<int, 3>, int> first;
			auto one = [&](int p) { const vec3 q = piece.Points[p] * 8.0f; return first.emplace(std::array<int, 3>{ (int)std::lround(q.x), (int)std::lround(q.y), (int)std::lround(q.z) }, p).first->second; };
			std::map<std::array<int, 2>, int> sides;
			for (const Piece::Face& f : piece.Lods[from]) for (int k = 0; k < 3; k++) { const int a = one(f.C[k].Point), b = one(f.C[(k + 1) % 3].Point); sides[{ std::min(a, b), std::max(a, b) }]++; }
			std::set<int> edge;
			for (const auto& s : sides) if (s.second == 1) edge.insert(s.first.begin(), s.first.end());
			auto key = [&](int p) { const int w = one(p); if (edge.count(w)) return std::array<int, 3>{ 1 << 30, w, 0 }; const vec3 q = piece.Points[p] * (1.0f / size); return std::array<int, 3>{ (int)std::floor(q.x), (int)std::floor(q.y), (int)std::floor(q.z) }; };
			std::set<int> used;
			for (const Piece::Face& f : piece.Lods[from]) for (const Piece::Corner& c : f.C) used.insert(c.Point);
			for (int p : used) { Cube& c = cubes[key(p)]; c.Sum += piece.Points[p]; c.Count++; }
			for (int p : used) { Cube& c = cubes[key(p)]; const float off = length(piece.Points[p] - c.Sum * (1.0f / c.Count)); if (off < c.Off) { c.Off = off; c.Best = p; } }
			std::set<std::array<int, 3>> made;
			const std::vector<Piece::Face> faces = piece.Lods[from];
			for (const Piece::Face& f : faces)
			{
				int v[3];
				for (int k = 0; k < 3; k++) v[k] = cubes[key(f.C[k].Point)].Best;
				if (v[0] == v[1] || v[1] == v[2] || v[0] == v[2]) continue;
				vec3 flat = cross(piece.Points[v[1]] - piece.Points[v[0]], piece.Points[v[2]] - piece.Points[v[0]]);
				if (dot(flat, cross(piece.Points[f.C[1].Point] - piece.Points[f.C[0].Point], piece.Points[f.C[2].Point] - piece.Points[f.C[0].Point])) < 0.0f) std::swap(v[1], v[2]);
				std::array<int, 3> same = { v[0], v[1], v[2] };
				std::sort(same.begin(), same.end());
				if (!made.insert(same).second) continue;
				const Cloth& cloth = cloths[looks[v[0]].Cloth];
				Piece::Face face;
				face.Group = piece.GroupOf(cloth.Name, false, false);
				const int axis = std::abs(flat.z) > std::max(std::abs(flat.x), std::abs(flat.y)) ? 2 : std::abs(flat.x) > std::abs(flat.y) ? 0 : 1;
				vec3 ink[3];
				for (int k = 0; k < 3; k++)
				{
					const vec3& p = piece.Points[v[k]];
					ink[k] = Light::Ink(looks[v[k]].Seen, cloth.Average, false);
					face.C[k] = { v[k], v[k], (axis == 0 ? vec2(p.y, -p.z) : axis == 1 ? vec2(p.x, -p.z) : vec2(p.x, p.y)) * (1.0f / cloth.Size), (int)piece.Blocks.size(), vec2(k == 1 ? 1.0f : 0.0f, k == 2 ? 1.0f : 0.0f) };
				}
				const vec3 last = ink[1] + ink[2] - ink[0];
				piece.Blocks.push_back({ 2, 2, { ink[0], ink[1], ink[2], vec3(std::max(last.x, 0.0f), std::max(last.y, 0.0f), std::max(last.z, 0.0f)) } });
				piece.Lods[to].push_back(face);
			}
		};
		if (level == 0) { coarser(0, 1, 90.0f); coarser(0, 2, 220.0f); piece.Until[0] = 3300.0f; piece.Until[1] = 8000.0f; }
		if (level == 1) { coarser(1, 2, 120.0f); piece.Until[1] = 5000.0f; }
		piece.AddSkirts(level == 2 ? 7.0f : 16.0f);
		meadow.Until[0] = 900.0f;
		meadow.Until[1] = 1800.0f;
		if (!meadow.Points.empty()) center(meadow);
	});
	say("rock");
	// A cut-out texture cannot have light laid over it in that engine: it comes in so many colours instead, one above the other
	auto nearest = [](const std::vector<vec3>& of, const vec3& c) { int best = 0; for (int i = 1; i < (int)of.size(); i++) if (length(of[i] - c) < length(of[best] - c)) best = i; return best; };
	auto few = [&](std::vector<vec3>& all, int count) // so many colours that stand in for all
	{
		std::vector<vec3> chosen;
		auto bright = [](const vec3& c) { return c.x + c.y + c.z; };
		std::sort(all.begin(), all.end(), [&](const vec3& a, const vec3& b) { return bright(a) < bright(b); });
		for (int i = 0; i < count && !all.empty(); i++) chosen.push_back(all[(size_t)((i + 0.5f) / count * all.size())]);
		for (int round = 0; round < 12; round++)
		{
			std::vector<vec4> sums(chosen.size(), vec4(0.0f));
			for (const vec3& c : all) sums[nearest(chosen, c)] += vec4(c, 1.0f);
			for (size_t i = 0; i < chosen.size(); i++) if (sums[i].w > 0.0f) chosen[i] = sums[i].xyz() * (1.0f / sums[i].w);
		}
		return chosen;
	};
	const int shades = 16;
	std::vector<vec3> palette;
	std::string tinted;
	{
		std::vector<vec3> all;
		for (const Piece& m : meadows) all.insert(all.end(), m.Tones.begin(), m.Tones.end());
		palette = few(all, shades);
		for (Piece& m : meadows)
			for (auto& lod : m.Lods)
				for (Piece::Face& f : lod)
					for (Piece::Corner& c : f.C) c.UV.y = (c.UV.y + nearest(palette, m.Tones[c.Block])) / shades;
	}
	for (Piece& m : meadows) if (!m.Lods[0].empty()) pieces.push_back(std::move(m));

	// Buildings, and whatever else of the map has a surface of its own
	{
		struct Flat { const BspNode* Node; const TerrainRefine::Patch* Patch; };
		std::map<std::array<int, 4>, std::vector<Flat>> places;
		std::set<UTexture*> sky; // what the sky needs must not disappear, nor does what else has it
		for (const BspNode& node : model->Nodes) if (node.Surf >= 0 && model->InSky(node)) sky.insert(model->Surfaces[node.Surf].Material);
		for (const BspNode& node : model->Nodes)
		{
			if (node.NumVertices < 3 || node.Surf < 0) continue;
			const BspSurface& surface = model->Surfaces[node.Surf];
			const uint32_t flags = surface.PolyFlags | (surface.Material ? surface.Material->Flags : 0);
			if (!surface.Material || (flags & (PF_Invisible | PF_FakeBackdrop | PF_Portal | PF_Mirrored | PF_Masked | PF_Translucent | PF_Modulated | PF_Unlit | PF_AutoUPan | PF_AutoVPan | PF_BigWavy | PF_SmallWavy))) continue;
			if (model->InSky(node) || sky.count(surface.Material)) continue;
			const TerrainRefine::Patch* patch = terrain.GetPatch(&node);
			if (patch && patch->Rock) continue;
			hidden.insert(nameOf(surface.Material));
			if (terrain.Plants.Gone.count(node.Surf) || weak.count(&node)) continue;
			vec3 middle(0.0f);
			for (int i = 0; i < node.NumVertices; i++) middle += model->Points[model->Vertices[node.VertPool + i]] * (1.0f / node.NumVertices);
			const bool near = length(middle - focus) < 2600.0f;
			const float size = near ? 800.0f : 3000.0f;
			places[{ near, (int)std::floor(middle.x / size), (int)std::floor(middle.y / size), (int)std::floor(middle.z / size) }].push_back({ &node, near ? patch : nullptr });
		}
		struct House { bool Near; std::vector<Flat> Flats; std::string Name; bool Cut = false; };
		std::vector<House> houses;
		for (auto& it : places)
		{
			size_t points = 0;
			std::set<UTexture*> skins; // that engine gives a model eight of them at most: with more, some surfaces get another's
			std::stable_sort(it.second.begin(), it.second.end(), [&](const Flat& a, const Flat& b) { return nameOf(model->Surfaces[a.Node->Surf].Material) < nameOf(model->Surfaces[b.Node->Surf].Material); });
			houses.push_back({ it.first[0] != 0, {}, "" });
			for (const Flat& f : it.second)
			{
				skins.insert(model->Surfaces[f.Node->Surf].Material);
				if (skins.size() > 8) { houses.push_back({ it.first[0] != 0, {}, "" }); points = 0; skins = { model->Surfaces[f.Node->Surf].Material }; }
				const size_t more = f.Patch ? f.Patch->Curved.size() : f.Node->NumVertices;
				if (points + more > 60000) { houses.push_back({ it.first[0] != 0, {}, "" }); points = 0; }
				points += more;
				houses.back().Flats.push_back(f);
			}
		}
		for (size_t i = 0; i < terrain.Plants.Holes.size() * 2; i++)
		{
			House wall{ true, {}, (i % 2 ? "Gap" : "Wall") + std::to_string(i / 2), i % 2 == 1 };
			for (const BspNode* node : terrain.Plants.Holes[i / 2].Faces) wall.Flats.push_back({ node, terrain.Patches.at(node).get() });
			houses.push_back(std::move(wall));
		}
		const size_t first = pieces.size();
		pieces.resize(first + houses.size());
		lighter.resize(rocks.size() + houses.size());
		ParallelFor((int)houses.size(), [&](int h)
		{
			Piece& piece = pieces[first + h];
			char name[32];
			snprintf(name, sizeof(name), "House%03d", h);
			piece.Name = houses[h].Name.empty() ? name : houses[h].Name;
			struct Part { const Flat* From; int First; int Lod; std::vector<uint32_t> Indices; std::vector<vec4> Own; };
			std::vector<Part> parts;
			const bool plainer = houses[h].Near && houses[h].Name.empty(); // from afar the flat faces of the map are enough
			if (plainer) piece.Until[0] = 1800.0f;
			for (int lod = 0; lod < (plainer ? 2 : 1); lod++)
			for (const Flat& f : houses[h].Flats)
			{
				Part part{ &f, (int)piece.Points.size(), lod };
				if (f.Patch && lod == 0)
				{
					for (size_t i = 0; i < f.Patch->Curved.size(); i++) piece.Add(f.Patch->Curved[i], f.Patch->Normals[i].xyz());
					part.Indices = houses[h].Cut ? f.Patch->Cut : f.Patch->Indices;
					part.Own = f.Patch->Weights;
				}
				else
				{
					for (int i = 0; i < f.Node->NumVertices; i++) piece.Add(model->Points[model->Vertices[f.Node->VertPool + i]], vec3(f.Node->PlaneX, f.Node->PlaneY, f.Node->PlaneZ));
					for (int i = 2; i < f.Node->NumVertices; i++) part.Indices.insert(part.Indices.end(), { 0u, (uint32_t)i - 1, (uint32_t)i });
				}
				parts.push_back(std::move(part));
			}
			center(piece);
			Light shade = light(piece, houses[h].Cut);
			for (const Part& part : parts)
			{
				const float spacing = houses[h].Near && part.Lod == 0 ? 11.0f : 48.0f;
				const BspSurface& surface = model->Surfaces[part.From->Node->Surf];
				const uint32_t flags = surface.PolyFlags | surface.Material->Flags;
				const bool hull = nameOf(surface.Material) == "PlayrShp.Htest10";
				const int group = piece.GroupOf(hull ? "Hull" : nameOf(surface.Material), (flags & PF_Masked) != 0, (flags & PF_TwoSided) != 0);
				const vec3 U = model->Vectors[surface.vTextureU], V = model->Vectors[surface.vTextureV], base = model->Points[surface.pBase];
				const vec3 skin = hull ? hullSkin : Average(surface.Material), looks = hull ? hullLooks : skin;
				const float mu = hull ? 1.0f / (1280.0f * length(U)) : 1.0f / (surface.Material->Width * surface.Material->Scale), mv = hull ? 1.0f / (1280.0f * length(V)) : 1.0f / (surface.Material->Height * surface.Material->Scale);
				for (size_t i = 0; i + 2 < part.Indices.size(); i += 3)
				{
					uint32_t c[3] = { part.Indices[i], part.Indices[i + 1], part.Indices[i + 2] };
					const vec3* p = &piece.Points[part.First];
					auto side = [&](int k) { return length(p[c[(k + 1) % 3]] - p[c[(k + 2) % 3]]); };
					int apex = 0;
					for (int k = 1; k < 3; k++) if (side(k) > side(apex)) apex = k;
					std::rotate(c, c + apex, c + 3);
					const vec3 A = p[c[0]], AB = p[c[1]] - A, AC = p[c[2]] - A;
					const int nu = clamp((int)std::ceil(length(AB) / spacing) + 1, 2, 48), nv = clamp((int)std::ceil(length(AC) / spacing) + 1, 2, 48);
					Piece::Block block{ nu, nv, std::vector<vec3>((size_t)nu * nv) };
					std::map<int, std::vector<vec3>> gone;
					for (int y = 0; y < nv; y++)
						for (int x = 0; x < nu; x++)
						{
							float u = (float)x / (nu - 1), v = (float)y / (nv - 1);
							if (u + v > 1.0f) { const float s = 1.0f / (u + v); u *= s; v *= s; }
							const float w[3] = { 1.0f - u - v, u, v };
							vec3 n(0.0f);
							vec4 own(0.0f);
							for (int k = 0; k < 3; k++) { n += piece.Normals[part.First + c[k]] * w[k]; if (!part.Own.empty()) own += part.Own[c[k]] * w[k]; }
							n = Unit(n);
							const vec3 at = A + AB * u + AC * v;
							vec3 around(0.05f);
							if (surface.LightMap >= 0)
							{
								const LightMapIndex& lm = model->LightMap[surface.LightMap];
								const vec3 d = at - base;
								around = baked(surface.LightMap, vec2(((dot(U, d) - lm.PanX) / lm.UScale + 0.5f) / lm.UClamp, ((dot(V, d) - lm.PanY) / lm.VScale + 0.5f) / lm.VClamp));
							}
							if (own.w > 0.0f) around = mix(around, own.xyz() * (1.0f / own.w), std::min(own.w, 1.0f));
							const int special = (surface.PolyFlags & PF_SpecialLit) ? 1 : 0;
							std::set<int> by;
							const vec3 glow = Light::Expose(shade.At(at, n, n, around, false, special, -1, houses[h].Near && part.Lod == 0 ? &by : nullptr));
							for (int t : by)
							{
								const vec3 more = times(glow, Light::Expose(shade.At(at, n, n, around, false, special, t)));
								if (shows(more)) gone.emplace(t, std::vector<vec3>((size_t)nu * nv, vec3(1.0f))).first->second[(size_t)y * nu + x] = more;
							}
							block.Light[(size_t)y * nu + x] = Light::Ink(glow * looks, skin, deep.count(nameOf(surface.Material)) > 0);
						}
					Piece::Face face;
					face.Group = group;
					const vec2 corners[3] = { vec2(0.0f), vec2(nu - 1.0f, 0.0f), vec2(0.0f, nv - 1.0f) };
					for (int k = 0; k < 3; k++)
					{
						const vec3 d = p[c[k]] - base;
						face.C[k] = { part.First + (int)c[k], part.First + (int)c[k], vec2((dot(U, d) + surface.PanU) * mu, (dot(V, d) + surface.PanV) * mv), (int)piece.Blocks.size(), corners[k] };
					}
					for (auto& g : gone)
					{
						Lighter spot{ g.first, {}, {}, nu, nv, std::move(g.second) };
						for (int k = 0; k < 3; k++) { spot.P[k] = p[c[k]]; spot.N[k] = piece.Normals[part.First + c[k]]; }
						lighter[rocks.size() + h].push_back(std::move(spot));
					}
					piece.Blocks.push_back(std::move(block));
					piece.Lods[part.Lod].push_back(face);
				}
			}
		});
		// Doors and lifts: the surfaces they are made of disappear too. Each becomes a model in its own axes, which the mod moves along with it
		for (const auto& actor : Map.Actors)
		{
			const std::vector<Poly>& polys = actor->Brush;
			if (std::none_of(polys.begin(), polys.end(), [&](const Poly& q) { return q.Texture && hidden.count(nameOf(q.Texture)); })) continue;
			const EdgeRounding shape = TerrainRefine::Worn(polys);
			const Turn turned = Turn::Rotate(actor->Rotation);
			auto turn = [&](const vec3& v) { return turned.Way(v); };
			Piece piece;
			piece.Name = actor->Name;
			for (size_t i = 0; i < shape.Curved.size(); i++) piece.Add(actor->Location + turn((shape.Curved[i] - actor->PrePivot) * actor->MainScale), turn(shape.Normals[i]));
			center(piece);
			vec3 around(0.05f);
			bool sun;
			terrain.GetProbe(piece.Origin, around, sun);
			const Light shade = light(piece); // ponytail: as it is where it stands at first, all the way
			piece.Origin = actor->Location;
			for (int k = 0; k < 3; k++) piece.Axis[k] = turn(vec3(k == 0, k == 1, k == 2));
			for (size_t f = 0; f < polys.size(); f++)
			{
				const Poly& poly = polys[f];
				const uint32_t flags = poly.Flags | (poly.Texture ? poly.Texture->Flags : 0);
				if (!poly.Texture || (flags & (PF_Invisible | PF_Translucent | PF_Modulated))) continue;
				const int group = piece.GroupOf(nameOf(poly.Texture), (flags & PF_Masked) != 0, (flags & PF_TwoSided) != 0);
				const vec3 skin = Average(poly.Texture);
				const float mu = 1.0f / (poly.Texture->Width * poly.Texture->Scale), mv = 1.0f / (poly.Texture->Height * poly.Texture->Scale);
				const EdgeRounding::Face& face = shape.Faces[f];
				for (size_t i = 0; i + 2 < face.Indices.size(); i += 3)
				{
					Piece::Face out;
					out.Group = group;
					vec3 ink[3];
					for (int k = 0; k < 3; k++)
					{
						const int v = (int)face.Vertices[face.Indices[i + k]];
						const vec3 d = shape.Curved[v] - poly.Base;
						ink[k] = Light::Ink(Light::Expose(shade.At(piece.Points[v], piece.Normals[v], piece.Normals[v], around, false, -1)) * skin, skin, deep.count(nameOf(poly.Texture)) > 0);
						out.C[k] = { v, v, vec2((dot(poly.U, d) + poly.PanU) * mu, (dot(poly.V, d) + poly.PanV) * mv), (int)piece.Blocks.size(), vec2(k == 1 ? 1.0f : 0.0f, k == 2 ? 1.0f : 0.0f) };
					}
					piece.Blocks.push_back({ 2, 2, { ink[0], ink[1], ink[2], (ink[1] + ink[2]) * 0.5f } });
					piece.Lods[0].push_back(out);
				}
			}
			if (!piece.Lods[0].empty()) pieces.push_back(std::move(piece));
		}
		say("buildings");
	}
	{
		std::map<int, Piece> spots;
		for (const auto& list : lighter)
			for (const Lighter& l : list)
			{
				Piece& piece = spots[l.Thing];
				if (piece.Points.size() > 60000) continue;
				Piece::Face face;
				face.Group = piece.GroupOf("Plain", false, false);
				const vec2 corners[3] = { vec2(0.0f), vec2(l.Width - 1.0f, 0.0f), vec2(0.0f, l.Height - 1.0f) };
				for (int k = 0; k < 3; k++) { const int at = piece.Add(l.P[k] + l.N[k] * 0.7f, l.N[k]); face.C[k] = { at, at, vec2(0.0f), (int)piece.Blocks.size(), corners[k] }; }
				Piece::Block block{ l.Width, l.Height, l.Times };
				for (vec3& t : block.Light) for (int k = 0; k < 3; k++) t[k] = 0.5f * std::pow(t[k], 0.85f); // drawn twice, modulated: each time what is there becomes (2 * this) ^ (1 / 1.7) as bright
				piece.Blocks.push_back(std::move(block));
				piece.Lods[0].push_back(face);
			}
		size_t triangles = 0;
		for (auto& it : spots)
		{
			char name[32];
			snprintf(name, sizeof(name), "Shad%03d", it.first);
			it.second.Name = name;
			triangles += it.second.Lods[0].size();
			center(it.second);
			pieces.push_back(std::move(it.second));
		}
		say(std::to_string(spots.size()) + " things that leave a shadow, on " + std::to_string(triangles / 1000) + "k triangles");
	}

	// Plants and what people made
	struct Of { int Thing, Bunch; };
	std::vector<Of> of;
	std::vector<int> near; // bunches that are only to be seen from near
	{
		struct Bunch { const uint32_t* First; uint32_t Count, Solid; UTexture* Texture; vec3 Around; const NaturalPlants::Part* Part = nullptr; std::string Name; bool Breached = false; uint64_t Place = 0; bool Coarse = false; };
		std::vector<Bunch> bunches;
		for (const NaturalPlants::Clump& clump : terrain.Plants.Clumps)
		{
			if (clump.Count[1] && clump.Moves != NaturalPlants::Clump::School && length(clump.Box.center() - focus) - length(clump.Box.extents()) < (clump.Made ? 9000.0f : 1e9f))
			{
				if (clump.Near) near.push_back((int)bunches.size());
				if (clump.Thing >= 0) of.push_back({ clump.Thing, (int)bunches.size() });
				bunches.push_back({ &Simple[clump.First[1] - Indices.size()], clump.Count[1], clump.Solid, clump.Texture, clump.Ambient, nullptr, {}, false, clump.Place, clump.Coarse });
			}
		}
		auto placeOf = [](const UActor* a) { return const_cast<UActor*>(a)->Location; };
		std::vector<std::pair<const UActor*, std::decay_t<decltype(terrain.Plants.Plants)>::mapped_type>> plants(terrain.Plants.Plants.begin(), terrain.Plants.Plants.end());
		std::sort(plants.begin(), plants.end(), [&](const auto& a, const auto& b) { const vec3 p = placeOf(a.first), q = placeOf(b.first); return std::tie(p.x, p.y, p.z) < std::tie(q.x, q.y, q.z); }); // by address it would be another order every time
		for (const auto& it : plants)
		{
			vec3 around;
			bool sun;
			const vec3 place = placeOf(it.first);
			terrain.GetProbe(place + vec3(0.0f, 0.0f, 40.0f), around, sun);
			bunches.push_back({ &Simple[it.second.FirstSimple - Indices.size()], it.second.SimpleCount, it.second.SimpleCount, it.second.Texture, around, nullptr, {}, false, ((uint64_t)(int)std::floor(place.x / 1040.0f) << 40 ^ (uint64_t)(uint32_t)(int)std::floor(place.y / 1040.0f) << 16 ^ (uint32_t)(int)std::floor(place.z / 1040.0f)) | 1, false });
		}
		std::vector<std::vector<uint32_t>> lists;
		for (const NaturalPlants::Thing& thing : terrain.Plants.Things) for (const NaturalPlants::Part& part : thing.Parts) { lists.emplace_back(); for (uint32_t i : part.Triangles) lists.back().push_back(part.First + i); }
		size_t list = 0;
		for (size_t t = 0; t < terrain.Plants.Things.size(); t++)
		{
			const NaturalPlants::Thing& thing = terrain.Plants.Things[t];
			size_t n = 0;
			if (thing.Hole < 0 && std::none_of(of.begin(), of.end(), [&](const Of& o) { return o.Thing == (int)t; })) { list += thing.Parts.size(); continue; } // too far away to be there
			for (int c : thing.Clumps) // its parts are in the order of its clumps
			{
				const NaturalPlants::Clump& clump = terrain.Plants.Clumps[c];
				for (uint32_t done = 0; done < clump.BrokenCount && n < thing.Parts.size(); n++, list++)
				{
					char name[32];
					snprintf(name, sizeof(name), "Part%03zu_%02zu", t, n);
					bunches.push_back({ lists[list].data(), (uint32_t)lists[list].size(), (uint32_t)lists[list].size(), clump.Texture, clump.Ambient, &thing.Parts[n], name, thing.Hole >= 0 });
					done += (uint32_t)lists[list].size();
				}
			}
		}
		{
			size_t triangles = 0, kept = 0;
			for (const NaturalPlants::Clump& clump : terrain.Plants.Clumps) triangles += clump.Count[1] / 3;
			for (const Bunch& b : bunches) kept += b.Count / 3;
			say(std::to_string(terrain.Plants.Clumps.size()) + " clumps, " + std::to_string(triangles / 1000) + "k triangles; of these, with what things break into, " + std::to_string(kept / 1000) + "k");
		}
		// The points of each small cube become one, and what has no size any more goes. Faces keep the light and the texture they had
		auto fewer = [](Piece& piece, int lod, float size)
		{
			std::vector<Piece::Face>& faces = piece.Lods[lod];
			if (faces.empty()) faces = piece.Lods[lod - 1];
			if (faces.size() < 300) return;
			struct Cube { vec3 Sum = vec3(0.0f); int Count = 0, Best = -1; float Off = 1e30f; };
			std::map<std::array<int, 3>, Cube> cubes;
			auto key = [&](int p) { const vec3 q = piece.Points[p] * (1.0f / size); return std::array<int, 3>{ (int)std::floor(q.x), (int)std::floor(q.y), (int)std::floor(q.z) }; };
			std::set<int> used;
			for (const Piece::Face& f : faces) for (const Piece::Corner& c : f.C) used.insert(c.Point);
			for (int p : used) { Cube& c = cubes[key(p)]; c.Sum += piece.Points[p]; c.Count++; }
			for (int p : used) { Cube& c = cubes[key(p)]; const float off = length(piece.Points[p] - c.Sum * (1.0f / c.Count)); if (off < c.Off) { c.Off = off; c.Best = p; } }
			std::set<std::array<int, 3>> made;
			std::vector<Piece::Face> kept;
			for (Piece::Face f : faces)
			{
				std::array<int, 3> v;
				for (int k = 0; k < 3; k++) v[k] = f.C[k].Point = cubes[key(f.C[k].Point)].Best;
				std::sort(v.begin(), v.end());
				if (v[0] != v[1] && v[1] != v[2] && made.insert(v).second) kept.push_back(f);
			}
			if (!kept.empty()) faces.swap(kept);
		};
		const size_t first = pieces.size();
		pieces.resize(first + bunches.size() * 3);
		ParallelFor((int)bunches.size() * 3, [&](int b) // what has no texture of the game goes apart: its light can be its texture, and it is drawn once instead of twice. And so do pictures of leaves
		{
			const Bunch& bunch = bunches[b / 3];
			const int sort = b % 3;
			if (bunch.Part && sort) return;
			Piece& piece = pieces[first + b];
			char name[32];
			snprintf(name, sizeof(name), sort == 2 ? "Card%04d" : sort ? "Leaf%04d" : "Plant%04d", b / 3);
			piece.Name = bunch.Part ? bunch.Name : name;
			std::unordered_map<uint32_t, int> used;
			std::vector<vec3> glow;
			auto point = [&](uint32_t i) { auto it = used.find(i); if (it != used.end()) return it->second; return used[i] = piece.Add(Vertices[i].Position, Unit(Vertices[i].Normal)); };
			auto here = [&](uint32_t i) { const NaturalPlants::Vertex& v = Vertices[bunch.First[i]]; return bunch.Part || (v.Card.z >= 0.0f ? 2 : v.UV.x < -5.0f && v.Color.w >= -2.5f ? 1 : 0) == sort; };
			for (uint32_t i = 0; i + 2 < bunch.Count; i += 3)
				if (here(i)) for (int k = 0; k < 3; k++) point(bunch.First[i + k]);
			if (piece.Points.empty()) return;
			if (piece.Points.size() > 65000) { fprintf(stderr, "Export: %s is too large, %zu points\n", name, piece.Points.size()); return; }
			center(piece);
			Light shade = light(piece, bunch.Breached);
			if (bunch.Part) { piece.Origin = bunch.Part->Middle; for (int k = 0; k < 3; k++) piece.Axis[k] = bunch.Part->Axis[k]; }
			glow.resize(piece.Points.size());
			const vec3 skin = Average(bunch.Texture);
			float green = 0.0f;
			for (uint32_t i = bunch.Solid; i < bunch.Count; i++) { const vec4& c = Vertices[bunch.First[i]].Color; green += c.y - c.x; }
			const bool growing = green > 0.0f && !bunch.Part; // ponytail: thatch is told from leaves by its colour, the clumps do not say what they are
			for (const auto& it : used)
			{
				const NaturalPlants::Vertex& v = Vertices[it.first];
				const bool plain = v.UV.x < -5.0f, leaf = plain || v.UV.x > 5.0f, own = v.UV.x < -9.5f;
				const vec3 n = Unit(v.Normal);
				if (v.Color.w < -2.5f) // the hull of the ship: its tone and its light, no colour
				{
					glow[it.second] = Light::Ink(Light::Expose(shade.At(v.Position, n, n, bunch.Around * v.Color.y, false, -1)) * hullLooks * v.Color.x, hullSkin, false);
					continue;
				}
				vec3 around = bunch.Around * ((1.0f + 0.25f * n.z) * (own ? v.UV.y : 1.0f));
				glow[it.second] = Light::Ink(Light::Expose(shade.At(v.Position, n, n, around, leaf, -1) * (own ? clamp(-10.0f - v.UV.x, 0.0f, 1.0f) : 1.0f)) * v.Color.xyz() * (plain ? vec3(1.0f) : skin), plain ? vec3(0.5f) : skin, !plain && deep.count(nameOf(bunch.Texture)) > 0);
			}
			if (sort == 2)
			{
				std::map<uint32_t, std::pair<vec4, int>> whole; // one tone for each of them
				for (const auto& it : used) whole[it.first - (uint32_t)Vertices[it.first].Card.w].first += vec4(glow[it.second], 1.0f);
				for (auto& it : whole)
				{
					const vec3 tone = it.second.first.xyz() * (1.0f / it.second.first.w);
					it.second.second = (int)piece.Blocks.size();
					piece.Blocks.push_back({ 1, 1, { tone } });
					piece.Tones.push_back(tone);
				}
				for (uint32_t i = 0; i + 2 < bunch.Count; i += 3)
				{
					if (!here(i)) continue;
					Piece::Face face;
					const int block = whole[bunch.First[i] - (uint32_t)Vertices[bunch.First[i]].Card.w].second;
					face.Group = piece.GroupOf("Card" + std::to_string((int)Vertices[bunch.First[i]].Card.z), true, true);
					for (int k = 0; k < 3; k++) { const int p = used[bunch.First[i + k]]; face.C[k] = { p, p, Vertices[bunch.First[i + k]].Card.xy(), block, vec2(0.0f) }; }
					piece.Lods[0].push_back(face);
					for (int l = 1; l < 3; l++) // from afar fewer, but larger
					{
						if (i < bunch.Solid) { if (l == 1 || (bunch.First[i] - (uint32_t)Vertices[bunch.First[i]].Card.w) * 2654435761u >> 31) piece.Lods[l].push_back(face); continue; }
						const uint32_t which = (i - bunch.Solid) / 6;
						if (which % (l == 1 ? 2 : 5) != 0) continue;
						const uint32_t* c = &bunch.First[bunch.Solid + which * 6]; // its corners: 0 1 2, 1 3 2
						const vec3 middle = (Vertices[c[0]].Position + Vertices[c[1]].Position + Vertices[c[2]].Position + Vertices[c[4]].Position) * 0.25f;
						Piece::Face larger = face;
						for (Piece::Corner& q : larger.C) q.Point = q.Normal = piece.Add(middle + (piece.Points[q.Point] - middle) * (l == 1 ? 1.35f : 1.9f), vec3(piece.Normals[q.Normal]));
						piece.Lods[l].push_back(larger);
					}
				}
				piece.Until[0] = 900.0f;
				piece.Until[1] = 2200.0f;
				return;
			}
			for (uint32_t i = 0; i + 2 < bunch.Count; i += 3)
			{
				if (!here(i)) continue;
				Piece::Face face;
				const NaturalPlants::Vertex* v[3] = { &Vertices[bunch.First[i]], &Vertices[bunch.First[i + 1]], &Vertices[bunch.First[i + 2]] };
				const bool plain = v[0]->UV.x < -5.0f, leaf = plain || v[0]->UV.x > 5.0f;
				face.Group = v[0]->Color.w < -2.5f ? piece.GroupOf("Hull", false, true) : plain ? piece.GroupOf("Plain", false, true) : piece.GroupOf(nameOf(bunch.Texture), false, true);
				int c[3];
				for (int k = 0; k < 3; k++) c[k] = used[bunch.First[i + k]];
				const vec3 flat = cross(piece.Points[c[1]] - piece.Points[c[0]], piece.Points[c[2]] - piece.Points[c[0]]), side(std::abs(flat.x), std::abs(flat.y), std::abs(flat.z));
				for (int k = 0; k < 3; k++)
				{
					const vec3 p = piece.Points[c[k]] * (1.0f / 48.0f);
					const vec2 uv = !plain ? leaf ? v[k]->UV - vec2(10.0f, 0.0f) : v[k]->UV : side.z > std::max(side.x, side.y) ? vec2(p.x, p.y) : side.x > side.y ? vec2(p.y, p.z) : vec2(p.x, p.z);
					face.C[k] = { c[k], c[k], uv, (int)piece.Blocks.size(), vec2(k == 1 ? 1.0f : 0.0f, k == 2 ? 1.0f : 0.0f) };
				}
				const vec3 last = glow[c[1]] + glow[c[2]] - glow[c[0]];
				piece.Blocks.push_back({ 2, 2, { glow[c[0]], glow[c[1]], glow[c[2]], vec3(std::max(last.x, 0.0f), std::max(last.y, 0.0f), std::max(last.z, 0.0f)) } });
				piece.Lods[0].push_back(face);
				if (!growing) continue;
				for (int l = 1; l < 3; l++) // from afar fewer leaves, but larger
				{
					if (v[0]->Color.x > v[0]->Color.y * 1.15f) { piece.Lods[l].push_back(face); continue; } // straw
					if (i < bunch.Solid)
					{
						const vec3 &p0 = piece.Points[c[0]], &p1 = piece.Points[c[1]], &p2 = piece.Points[c[2]];
						const float thin = length(flat) / std::max({ length(p1 - p0), length(p2 - p1), length(p0 - p2), 0.01f });
						if (!sort || thin > (l == 1 ? 0.9f : 2.5f)) piece.Lods[l].push_back(face); // stems would be less than a pixel wide
						continue;
					}
					const uint32_t leaf0 = (i - bunch.Solid) / 6;
					if (leaf0 % (l == 1 ? 3 : 9) != 0) continue;
					vec3 middle(0.0f);
					int count = 0;
					for (uint32_t k = bunch.Solid + leaf0 * 6; k < std::min(bunch.Solid + leaf0 * 6 + 6, bunch.Count); k++) { middle += Vertices[bunch.First[k]].Position; count++; }
					middle = middle * (1.0f / count);
					Piece::Face larger = face;
					for (Piece::Corner& q : larger.C) q.Point = q.Normal = piece.Add(middle + (piece.Points[q.Point] - middle) * (l == 1 ? 1.3f : 1.9f), vec3(piece.Normals[q.Normal]));
					piece.Lods[l].push_back(larger);
				}
			}
			if (!bunch.Part) for (int l = 1; l < 3; l++) fewer(piece, l, l == 1 ? 2.5f : 7.0f);
			piece.Until[0] = 900.0f;
			piece.Until[1] = 2200.0f;
		});
		// What stands together becomes one: a model costs more to draw than what is in it
		std::map<std::tuple<int, uint64_t, bool>, size_t> wholes;
		std::set<size_t> grown;
		for (size_t b = 0; b < bunches.size() * 3; b++)
		{
			const Bunch& bunch = bunches[b / 3];
			Piece& from = pieces[first + b];
			if (!bunch.Place || from.Lods[0].empty()) continue;
			auto [it, fresh] = wholes.try_emplace({ (int)(b % 3), bunch.Place, bunch.Coarse }, first + b);
			if (fresh) continue;
			Piece& to = pieces[it->second];
			if (to.Points.size() + from.Points.size() > 60000) { it->second = first + b; continue; }
			grown.insert(it->second);
			const int points = (int)to.Points.size(), blocks = (int)to.Blocks.size();
			for (int l = 1; l < 3; l++) if (from.Lods[l].empty() != to.Lods[l].empty()) { Piece& bare = from.Lods[l].empty() ? from : to; bare.Lods[l] = bare.Lods[l - 1]; }
			to.Points.insert(to.Points.end(), from.Points.begin(), from.Points.end());
			to.Normals.insert(to.Normals.end(), from.Normals.begin(), from.Normals.end());
			to.Blocks.insert(to.Blocks.end(), from.Blocks.begin(), from.Blocks.end());
			to.Tones.insert(to.Tones.end(), from.Tones.begin(), from.Tones.end());
			for (int l = 0; l < 3; l++)
				for (Piece::Face f : from.Lods[l])
				{
					const Piece::Group& g = from.Groups[f.Group];
					f.Group = to.GroupOf(g.Texture, g.Masked, g.TwoSided);
					for (Piece::Corner& c : f.C) { c.Point += points; c.Normal += points; c.Block += blocks; }
					to.Lods[l].push_back(f);
				}
			from = {};
		}
		for (size_t g : grown) center(pieces[g]);
		for (int kind = 0; kind < 6; kind++) // as for the grass: each picture comes in so many colours
		{
			const std::string name = "Card" + std::to_string(kind);
			std::vector<Piece*> mine;
			std::vector<vec3> all;
			auto each = [&](Piece& piece, auto&& what) { for (auto& lod : piece.Lods) for (Piece::Face& f : lod) if (piece.Groups[f.Group].Texture == name) what(f); };
			for (size_t b = first; b < pieces.size(); b++)
				if (std::any_of(pieces[b].Groups.begin(), pieces[b].Groups.end(), [&](const Piece::Group& g) { return g.Texture == name; }))
				{
					mine.push_back(&pieces[b]);
					std::set<int> blocks;
					each(pieces[b], [&](Piece::Face& f) { blocks.insert(f.C[0].Block); });
					for (int i : blocks) all.push_back(pieces[b].Tones[i]);
				}
			const std::vector<vec3> tints = few(all, 32);
			for (const vec3& c : tints) { char line[80]; snprintf(line, sizeof(line), "tint %d %.4f %.4f %.4f\n", kind, c.x, c.y, c.z); tinted += line; }
			ParallelFor((int)mine.size(), [&](int m)
			{
				each(*mine[m], [&](Piece::Face& f)
				{
					const int i = nearest(tints, mine[m]->Tones[f.C[0].Block]);
					for (Piece::Corner& c : f.C) c.UV = vec2((i % 8 + 0.01f + 0.98f * c.UV.x) / 8.0f, (i / 8 + 0.01f + 0.98f * c.UV.y) / 4.0f);
				});
			});
		}
		say("plants");
	}

	pieces.erase(std::remove_if(pieces.begin(), pieces.end(), [](const Piece& p) { return p.Lods[0].empty(); }), pieces.end());

	// What can be seen from where: that engine draws whatever lies ahead, also behind a hill or a wall. For each cube of the level a few eyes, and from each of them a few lines to every model
	std::string seen;
	{
		struct Target { const Piece* Of; vec3 Lo, Hi; };
		std::vector<Target> targets;
		vec3 lo(1e30f), hi(-1e30f);
		for (const Piece& p : pieces)
		{
			if (p.Name.compare(0, 4, "Part") == 0 || p.Name.compare(0, 4, "Shad") == 0) continue;
			Target t{ &p, vec3(1e30f), vec3(-1e30f) };
			for (const vec3& q : p.Points) for (int k = 0; k < 3; k++) { t.Lo[k] = std::min(t.Lo[k], q[k]); t.Hi[k] = std::max(t.Hi[k], q[k]); lo[k] = std::min(lo[k], q[k]); hi[k] = std::max(hi[k], q[k]); }
			targets.push_back(t);
			char line[200];
			snprintf(line, sizeof(line), "see %s %.0f %.0f %.0f %.0f %.0f %.0f\n", p.Name.c_str(), t.Lo.x, t.Lo.y, t.Lo.z, t.Hi.x, t.Hi.y, t.Hi.z);
			seen += line;
		}
		// The old surfaces are enough to stand in the way: a few thousand polygons against millions. Leaves and furniture hide little
		Bvh solid;
		for (const BspNode& node : model->Nodes)
		{
			if (node.NumVertices < 3 || node.Surf < 0 || weak.count(&node) || terrain.Plants.Gone.count(node.Surf)) continue;
			const BspSurface& surface = model->Surfaces[node.Surf];
			if ((surface.PolyFlags | (surface.Material ? surface.Material->Flags : 0)) & (PF_Invisible | PF_FakeBackdrop | PF_Portal | PF_Mirrored | PF_Masked | PF_Translucent | PF_Modulated)) continue;
			auto at = [&](int i) { return model->Points[model->Vertices[node.VertPool + i]]; };
			for (int i = 2; i < node.NumVertices; i++) solid.Tris.push_back({ at(0), at(i - 1), at(i), false });
		}
		solid.Build();
		const float size = 512.0f;
		int count[3];
		for (int k = 0; k < 3; k++) { lo[k] = std::floor(lo[k] / size) * size; count[k] = (int)std::ceil((hi[k] - lo[k]) / size); }
		char line[160];
		snprintf(line, sizeof(line), "grid %.0f %.0f %.0f %.0f %d %d %d\n", lo.x, lo.y, lo.z, size, count[0], count[1], count[2]);
		seen += line;
		struct Cell { int At[3]; std::vector<vec3> Eyes; std::string Seen; };
		std::vector<Cell> all((size_t)count[0] * count[1] * count[2]), cubes;
		auto random = [](uint32_t& seed) { seed = (seed ^ seed >> 15) * 2246822519u + 6361u; return (seed >> 8 & 0xffffff) / 16777216.0f; };
		ParallelFor((int)all.size(), [&](int i)
		{
			Cell& c = all[i];
			c.At[0] = i % count[0]; c.At[1] = i / count[0] % count[1]; c.At[2] = i / count[0] / count[1];
			uint32_t seed = i * 977u + 5u;
			for (int n = 0; n < 96 && c.Eyes.size() < 24; n++)
			{
				const vec3 p = lo + vec3(c.At[0] + 1.06f * random(seed) - 0.03f, c.At[1] + 1.06f * random(seed) - 0.03f, c.At[2] + 1.06f * random(seed) - 0.03f) * size;
				const UModel::Region region = model->FindRegion(p);
				if (region.Zone != 0 && region.Leaf >= 0 && !model->IsSky(region.Zone)) c.Eyes.push_back(p);
				if (n == 95 || c.Eyes.size() == 24) // nobody gets where there is no ground anywhere near below
				{
					if (std::none_of(c.Eyes.begin(), c.Eyes.end(), [&](const vec3& e) { return solid.Hit(e, vec3(0.0f, 0.0f, -1.0f), 900.0f, true); })) c.Eyes.clear();
					break;
				}
			}
		});
		for (Cell& c : all) if (!c.Eyes.empty()) cubes.push_back(std::move(c));
		std::atomic<size_t> lines{ 0 }, sum{ 0 };
		ParallelFor((int)cubes.size(), [&](int i)
		{
			Cell& c = cubes[i];
			uint32_t seed = i * 1009u + 77u;
			size_t cast = 0;
			const vec3 from = lo + vec3((float)c.At[0], (float)c.At[1], (float)c.At[2]) * size - vec3(60.0f), to = from + vec3(size + 120.0f);
			for (const Target& t : targets)
			{
				bool found = true;
				for (int k = 0; k < 3; k++) found &= t.Lo[k] < to[k] && t.Hi[k] > from[k];
				const auto& faces = t.Of->Lods[0];
				const float off = length((t.Lo + t.Hi) * 0.5f - (from + to) * 0.5f);
				for (int n = 0; n < (off < 8000.0f ? 240 : 80) && !found; n++)
				{
					const vec3& eye = c.Eyes[n % c.Eyes.size()];
					const Piece::Face& f = faces[std::min((size_t)(random(seed) * faces.size()), faces.size() - 1)];
					const vec3 &a = t.Of->Points[f.C[0].Point], &b = t.Of->Points[f.C[1].Point], &d = t.Of->Points[f.C[2].Point], p = (a + b + d) * (1.0f / 3.0f), way = p - eye;
					if (!t.Of->Groups[f.Group].TwoSided && dot(t.Of->Normals[f.C[0].Normal], way) > 0.3f * length(way)) continue;
					cast++;
					const float far = length(way);
					found = far < 220.0f || !solid.Hit(eye, way * (1.0f / far), far - 170.0f, true); // the rounded rock lies well behind the old surface in places
				}
				c.Seen += found ? '1' : '0';
				sum += found;
			}
			lines += cast;
		});
		for (const Cell& c : cubes) { snprintf(line, sizeof(line), "cell %d %d %d ", c.At[0], c.At[1], c.At[2]); seen += line + c.Seen; snprintf(line, sizeof(line), " %.0f %.0f %.0f\n", c.Eyes[0].x, c.Eyes[0].y, c.Eyes[0].z); seen += line; }
		say(std::to_string(cubes.size()) + " cubes of " + std::to_string(all.size()) + ", " + std::to_string(lines / 1000000) + "M lines, on average " + std::to_string(sum / std::max(cubes.size(), (size_t)1)) + " of " + std::to_string(targets.size()) + " models in sight");
		Save("seen.txt", seen);
	}

	// That engine leaves out a model that lies wholly inside what its map holds for solid rock, as many do now that the rock is rounded.
	// So each reaches out to the open with specks no one sees: on every side that it faces, as far as needed
	ParallelFor((int)pieces.size(), [&](int i)
	{
		Piece& piece = pieces[i];
		if (piece.Name.compare(0, 4, "Part") == 0 || piece.Name.compare(0, 5, "Mover") == 0) return;
		struct Side { size_t Faces = 0; float Far = 1e9f; vec3 At, Normal; Piece::Face Like; } sides[6];
		const std::vector<Piece::Face>& all = piece.Lods[0];
		const size_t step = std::max(all.size() / 400, (size_t)1);
		for (size_t f = 0; f < all.size(); f += step)
		{
			const vec3 &a = piece.Points[all[f].C[0].Point], &b = piece.Points[all[f].C[1].Point], &c = piece.Points[all[f].C[2].Point], n = piece.Normals[all[f].C[0].Normal], at = (a + b + c) * (1.0f / 3.0f);
			const int axis = std::abs(n.x) > std::max(std::abs(n.y), std::abs(n.z)) ? 0 : std::abs(n.y) > std::abs(n.z) ? 1 : 2;
			Side& s = sides[axis * 2 + (n[axis] < 0.0f)];
			s.Faces++;
			for (float far = 2.0f; far < std::min(s.Far, 400.0f); far += 8.0f)
				if (model->FindRegion(at + n * far).Zone != 0) { s.Far = far; s.At = at + n * (far + 4.0f); s.Normal = n; s.Like = all[f]; break; }
		}
		for (const Side& s : sides)
		{
			if (s.Faces * step * 20 < all.size() || s.Far < 3.0f || s.Far > 1e8f) continue;
			Piece::Face speck = s.Like;
			for (int k = 0; k < 3; k++) { speck.C[k].Point = piece.Add(s.At + vec3(k == 1 ? 0.04f : 0.0f, k == 2 ? 0.04f : 0.0f, 0.0f), s.Normal); speck.C[k].Normal = speck.C[k].Point; }
			for (auto& lod : piece.Lods) if (!lod.empty()) lod.push_back(speck);
		}
	});
	ParallelFor((int)pieces.size(), [&](int i) { pieces[i].Pack(); pieces[i].Write(); });
	{
		const int size = 1024;
		std::vector<uint8_t> rgb;
		for (uint8_t tone : TerrainRefine::Grit(size)) rgb.insert(rgb.end(), 3, tone);
		SavePicture("Textures/Grit.png", size, size, rgb);
	}
	// How light it is around the things that one can carry, so that they look right elsewhere: three letters for each cube, in rows
	std::string rows;
	{
		struct Around { vec3 Lo, Hi; };
		std::vector<Around> places;
		for (const NaturalPlants::Thing& thing : terrain.Plants.Things)
		{
			if (!thing.Light) continue;
			Around a{ thing.Box.min - vec3(700.0f, 700.0f, 150.0f), thing.Box.max + vec3(700.0f, 700.0f, 200.0f) };
			for (size_t i = 0; i < places.size();)
			{
				bool meets = true;
				for (int k = 0; k < 3; k++) meets &= places[i].Lo[k] < a.Hi[k] && places[i].Hi[k] > a.Lo[k];
				if (!meets) { i++; continue; }
				for (int k = 0; k < 3; k++) { a.Lo[k] = std::min(a.Lo[k], places[i].Lo[k]); a.Hi[k] = std::max(a.Hi[k], places[i].Hi[k]); }
				places.erase(places.begin() + i);
				i = 0;
			}
			places.push_back(a);
		}
		const float step = 64.0f;
		for (const Around& a : places)
		{
			int n[3];
			for (int k = 0; k < 3; k++) n[k] = (int)std::ceil((a.Hi[k] - a.Lo[k]) / step);
			std::vector<std::string> text((size_t)n[1] * n[2], std::string(n[0] * 3, '0'));
			ParallelFor((int)text.size(), [&](int i)
			{
				for (int x = 0; x < n[0]; x++)
				{
					const vec3 p = a.Lo + vec3(x + 0.5f, i % n[1] + 0.5f, i / n[1] + 0.5f) * step;
					if (model->FindRegion(p).Zone == 0) continue;
					const vec3 around = terrain.Gather(p, nullptr);
					vec3 sum(0.0f);
					Light shade{ terrain, scene, {} };
					shade.Choose(p, 1.0f);
					for (int k = 0; k < 6; k++) { vec3 d(0.0f); d[k / 2] = k & 1 ? -1.0f : 1.0f; sum += Light::Expose(shade.At(p, d, d, around, false, -1)) * (1.0f / 6.0f); }
					for (int k = 0; k < 3; k++) text[i][x * 3 + k] = (char)('1' + clamp((int)std::lround(12.0f * std::log2(std::max(sum[k], 0.01f) / 0.02f)), 0, 74)); // twelve steps are twice as much
				}
			});
			char line[160];
			snprintf(line, sizeof(line), "lit %.0f %.0f %.0f %.0f %d %d %d\n", a.Lo.x, a.Lo.y, a.Lo.z, step, n[0], n[1], n[2]);
			rows += line;
			for (const std::string& t : text) rows += "row " + t + "\n";
		}
		say(std::to_string(places.size()) + " places with things to carry");
	}
	std::string list;
	std::map<std::string, std::array<size_t, 5>> sums;
	for (const Piece& p : pieces)
	{
		char line[200];
		snprintf(line, sizeof(line), "piece %s %.0f %.0f %.0f %.0f %.0f\n", p.Name.c_str(), p.Origin.x, p.Origin.y, p.Origin.z, p.Until[0], p.Until[1]);
		list += line;
		auto& sum = sums[p.Name.substr(0, 4)];
		sum[0]++;
		for (int l = 0; l < 3; l++)
		{
			sum[1 + l] += p.Lods[l].size();
			if (p.Lods[l].empty()) continue;
			list += "lod";
			std::set<int> groups;
			for (const Piece::Face& f : p.Lods[l]) groups.insert(f.Group);
			for (int g : groups) list += " " + p.Groups[g].Texture + "," + (p.Groups[g].Masked ? "M" : "") + (p.Groups[g].TwoSided ? "T" : "");
			list += "\n";
		}
		sum[4] += (size_t)p.Width * p.Height;
	}
	for (const vec3& c : palette) { char line[80]; snprintf(line, sizeof(line), "shade %.4f %.4f %.4f\n", c.x, c.y, c.z); list += line; }
	{ const vec3& s = TerrainRefine::SunDirection; char line[80]; snprintf(line, sizeof(line), "sun %.4f %.4f %.4f\n", s.x, s.y, s.z); list += line; }
	list += tinted + rows;
	for (const Of& o : of)
		for (const char* kind : { "Plant", "Leaf", "Card" })
		{
			char name[32];
			snprintf(name, sizeof(name), "%s%04d", kind, o.Bunch);
			if (std::any_of(pieces.begin(), pieces.end(), [&](const Piece& p) { return p.Name == name; })) list += "of " + std::to_string(o.Thing) + " " + name + "\n";
		}
	for (size_t t = 0; t < terrain.Plants.Things.size(); t++)
	{
		const NaturalPlants::Thing& thing = terrain.Plants.Things[t];
		char line[300];
		const vec3 c = thing.Box.center(), e = thing.Box.extents();
		snprintf(line, sizeof(line), "thing %zu %d %.1f %d %.1f %.1f %.1f %.1f %.1f %.1f %d\n", t, (int)thing.Of, thing.Health, thing.Hole, c.x, c.y, c.z, e.x, e.y, e.z, (int)thing.Light);
		list += line;
		for (size_t n = 0; n < thing.Parts.size(); n++)
		{
			const NaturalPlants::Part& part = thing.Parts[n];
			snprintf(line, sizeof(line), "part %zu Part%03zu_%02zu %.2f %.2f %.2f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.2f %.2f %.2f %d %d\n", t, t, n, part.Middle.x, part.Middle.y, part.Middle.z, part.Axis[0].x, part.Axis[0].y, part.Axis[0].z, part.Axis[1].x, part.Axis[1].y, part.Axis[1].z, part.Axis[2].x, part.Axis[2].y, part.Axis[2].z, part.Half.x, part.Half.y, part.Half.z, part.Rooted, part.Wood);
			list += line;
		}
	}
	for (int b : near)
		for (const char* kind : { "Plant", "Leaf", "Card" }) { char line[40]; snprintf(line, sizeof(line), "near %s%04d\n", kind, b); list += line; }
	for (const NaturalPlants::Block& b : terrain.Plants.Blocks) { char line[200]; snprintf(line, sizeof(line), "block %.1f %.1f %.1f %.1f %.1f %.1f %.5f %d\n", b.Middle.x, b.Middle.y, b.Middle.z, b.Half.x, b.Half.y, b.Half.z, b.Turn, b.Thing); list += line; }
	for (const NaturalPlants::Hinge& h : terrain.Plants.Hinges) { char line[200]; snprintf(line, sizeof(line), "hinge %d %d %.1f %.1f %.1f %.5f %.5f %.5f %.3f\n", h.Thing, h.With, h.At.x, h.At.y, h.At.z, h.Axis.x, h.Axis.y, h.Axis.z, h.Angle); list += line; }
	for (const NaturalPlants::Bole& b : terrain.Plants.Boles) { char line[160]; snprintf(line, sizeof(line), "bole %.1f %.1f %.1f %.1f %.1f %d\n", b.Foot.x, b.Foot.y, b.Foot.z, b.Radius, b.Tall, b.Thing); list += line; }
	for (const vec3& c : terrain.Plants.Crowns) { char line[80]; snprintf(line, sizeof(line), "crown %.0f %.0f %.0f\n", c.x, c.y, c.z); list += line; }
	for (const vec4& f : terrain.Plants.Fires) { char line[80]; snprintf(line, sizeof(line), "fire %d %.1f %.1f %.1f\n", (int)f.w, f.x, f.y, f.z); list += line; }
	for (const NaturalPlants::Hole& h : terrain.Plants.Holes) { char line[240]; snprintf(line, sizeof(line), "hole %d %.2f %.2f %.2f %.5f %.5f %.5f %.1f %.1f %.2f\n", h.Thing, h.Foot.x, h.Foot.y, h.Foot.z, h.Out.x, h.Out.y, h.Out.z, h.Half, h.Tall, h.Deep); list += line; }
	for (const std::string& name : deep) list += "deep " + name + "\n";
	list += mixes;
	for (const std::string& name : hidden) list += "hide " + name + "\n";
	Save("pieces.txt", list);
	for (const auto& it : sums)
		fprintf(stderr, "Export: %s %zu models, %zuk/%zuk/%zuk triangles, %.1f M texels\n", it.first.c_str(), it.second[0], it.second[1] / 1000, it.second[2] / 1000, it.second[3] / 1000, it.second[4] / 1e6);
	say("all");
}
