
#include "NaturalPlants.h"
#include "NaturalGround.h"

NaturalPlants::Skin::Skin(UTexture* texture)
{
	if (!texture || !texture->Readable())
		return;
	Width = texture->Width;
	Height = texture->Height;
	for (uint8_t index : texture->Pixels)
		Pixels.push_back(vec4(texture->Palette[index], index ? 1.0f : 0.0f));
}

void NaturalPlants::Tube(const std::vector<vec4>& path, int sides, const vec3& color, float sway)
{
	uint32_t first = (uint32_t)Vertices.size();
	for (size_t i = 0; i < path.size(); i++)
	{
		vec3 along = normalize(path[std::min(i + 1, path.size() - 1)].xyz() - path[i ? i - 1 : 0].xyz());
		vec3 x = normalize(cross(along, std::abs(along.z) < 0.9f ? vec3(0.0f, 0.0f, 1.0f) : vec3(1.0f, 0.0f, 0.0f))), y = cross(along, x);
		const float t = (float)i / (path.size() - 1);
		for (int k = 0; k < sides; k++)
		{
			float a = 6.2831853f * k / sides;
			vec3 n = x * std::cos(a) + y * std::sin(a);
			Add(path[i].xyz() + n * path[i].w, n, vec4(color, sway * t * t), Look);
		}
	}
	for (uint32_t i = 0; i + 1 < path.size(); i++)
		for (uint32_t k = 0; k < (uint32_t)sides; k++)
		{
			uint32_t a = first + i * sides + k, b = first + i * sides + (k + 1) % sides;
			Indices.insert(Indices.end(), { a, b, a + sides, b, b + sides, a + sides });
		}
	const uint32_t last = (uint32_t)path.size() - 1, skip = std::max(last / 3, 1u);
	for (uint32_t i = 0; i < last; i += skip)
		for (uint32_t k = 0; k < (uint32_t)sides; k++)
		{
			uint32_t a = first + i * sides + k, b = first + i * sides + (k + 1) % sides, up = (std::min(i + skip, last) - i) * sides;
			Simple.insert(Simple.end(), { a, b, a + up, b, b + up, a + up });
		}
}

void NaturalPlants::Frond(const Bend& bend, const Style& style, uint32_t& seed)
{
	// The curve through its three points; Mid is a little before the middle
	const float at = 0.45f;
	const vec3 control = (bend.Mid - bend.Base * ((1.0f - at) * (1.0f - at)) - bend.Tip * (at * at)) * (1.0f / (2.0f * at * (1.0f - at)));
	auto point = [&](float s) { return bend.Base * ((1.0f - s) * (1.0f - s)) + control * (2.0f * s * (1.0f - s)) + bend.Tip * (s * s); };
	auto along = [&](float s) { return normalize((control - bend.Base) * (1.0f - s) + (bend.Tip - control) * s); };
	const float size = length(bend.Mid - bend.Base) + length(bend.Tip - bend.Mid), sway = size * 0.03f;
	if (style.Of != NoPicture) // folded along its rib, both sides hanging
	{
		const int rows = Rough > 1 ? 3 : Rough ? 4 : 6;
		std::vector<vec3> points;
		for (int i = 0; i <= rows; i++)
		{
			const float s = (float)i / rows;
			const vec3 ahead = along(s), side = normalize(bend.Side - ahead * dot(bend.Side, ahead)) * (bend.Half * 1.45f), fall = vec3(0.0f, 0.0f, bend.Half * 1.45f * style.Droop * (0.3f + 0.7f * s));
			for (float x : { -1.0f, 0.0f, 1.0f })
				if (x != 0.0f || Rough < 2) points.push_back(point(s) + side * x - fall * std::abs(x));
		}
		const float old = Random(seed) < 0.12f ? 0.6f : 0.05f;
		Sheet(style.Of, points, Rough < 2 ? 3 : 2, vec3(0.0f, 0.0f, 1.0f), mix(style.Green, style.Brown, old) * (0.75f + 0.45f * Random(seed)));
		return;
	}

	const int joints = Rough > 1 ? 4 : Rough ? 6 : 12, pairs = std::max(style.Pairs / (Rough == 3 ? 6 : Rough == 2 ? 3 : 1), 4);
	std::vector<vec4> rib;
	for (int i = 0; i <= joints; i++)
		rib.push_back(vec4(point((float)i / joints), style.Rib * (1.0f - 0.85f * i / joints)));
	Tube(rib, Rough ? 3 : 4, mix(style.Brown, style.Green, 0.45f) * (0.9f + 0.2f * Random(seed)), sway);

	const vec3 tone = style.Green * (0.85f + 0.3f * Random(seed));
	for (int i = 0; i < pairs; i++)
	{
		for (int sign = -1; sign <= 1; sign += 2)
		{
			const float s = 0.12f + 0.88f * (i + 0.5f + 0.35f * (Random(seed) - 0.5f) + 0.25f * sign) / pairs;
			const vec3 ahead = along(s), side = normalize(bend.Side - ahead * dot(bend.Side, ahead)) * (float)sign;
			vec3 up = cross(ahead, side);
			if (up.z < 0.0f)
				up = -up;
			const float shape = (0.3f + 0.7f * std::sin(3.14159f * std::min(0.12f + 0.84f * s, 1.0f))) * (1.0f - s * s * s * s * s * s * 0.6f);
			const float reach = bend.Half * 1.3f * shape * (0.88f + 0.24f * Random(seed)), droop = style.Droop * (0.7f + 0.6f * Random(seed));
			const vec3 way = normalize(side + ahead * (style.Forward * (0.5f + s)) + up * (0.35f * (1.0f - s)));
			const float wide = style.Wide * size * (0.6f + 0.4f * shape) * style.Pairs / pairs * (Rough ? 0.8f : 1.0f);
			const vec3 root = point(std::min(s, 1.0f));
			const float old = Random(seed) < 0.12f ? 0.75f : 0.1f; // a few are withering
			const vec3 mine = tone * (0.72f + 0.56f * Random(seed));
			static const float steps[4] = { 0.0f, 0.3f, 0.68f, 1.0f }, widths[4] = { 0.4f, 1.0f, 0.75f, 0.0f };
			uint32_t first = (uint32_t)Vertices.size();
			for (int k = 0; k < 4; k++)
			{
				if (Rough && (k == 0 || k == 2)) // a triangle is enough
					continue;
				const float t = steps[k];
				const vec3 p = root + way * (reach * t) - vec3(0.0f, 0.0f, reach * droop * t * t), here = normalize(way - vec3(0.0f, 0.0f, 2.0f * droop * t));
				vec3 across = normalize(cross(here, up)), n = normalize(cross(across, here));
				if (dot(n, up) < 0.0f) { n = -n; }
				const vec4 color(mix(mine * (0.8f + 0.3f * t), style.Brown * 0.9f, old * t * t), sway * s * s + reach * 0.05f * t);
				if (k == 3)
				{
					Add(p, n, color, Look);
					break;
				}
				Add(p - across * (wide * widths[k]), normalize(n - across * 0.4f), color, Look); // folded along its middle
				Add(p + across * (wide * widths[k]), normalize(n + across * 0.4f), color, Look);
			}
			if (Rough)
			{
				for (std::vector<uint32_t>* to : { &Indices, &Simple })
					to->insert(to->end(), { first, first + 1, first + 2 });
				continue;
			}
			for (uint32_t k : { 0, 1, 2, 1, 3, 2, 2, 3, 4, 3, 5, 4, 4, 5, 6 })
				Indices.push_back(first + k);
			for (uint32_t k : { 0, 3, 2, 2, 3, 6 })
				Simple.push_back(first + k);
		}
	}
}

void NaturalPlants::Blade(const vec3* points, const vec2* uvs, const vec3& up)
{
	const vec3 &base = points[0], &left = points[1], &right = points[2], &centre = points[3], &tip = points[4];
	const vec3 half = (right - left) * 0.5f, control = centre * 2.0f - (base + tip) * 0.5f;
	const vec2 halfUV = (uvs[2] - uvs[1]) * 0.5f, controlUV = uvs[3] * 2.0f - (uvs[0] + uvs[4]) * 0.5f;
	const float size = length(tip - base);
	const int rows = Rough > 1 ? 4 : Rough ? 8 : 14, columns = Rough > 1 ? 2 : Rough ? 4 : 8;
	std::vector<vec3> grid;
	std::vector<vec2> gridUV;
	for (int i = 0; i <= rows; i++)
	{
		const float s = (float)i / rows, s1 = 1.0f - s;
		const float outline = std::pow(std::sin(3.14159f * std::pow(s, 0.8f)), 0.75f) * (1.0f - 0.35f * s * s); // round behind, pointed ahead
		const vec3 middle = base * (s1 * s1) + control * (2.0f * s * s1) + tip * (s * s) - vec3(0.0f, 0.0f, size * 0.02f * s * s * s);
		for (int k = 0; k <= columns; k++)
		{
			const float q = 2.0f * k / columns - 1.0f, wave = std::sin(s * 17.0f + q * 2.0f) * q * q * 0.02f;
			grid.push_back(middle + half * (q * outline * 1.08f) + up * (size * (0.09f * std::abs(q) * outline - 0.1f * q * q * outline + wave)));
			gridUV.push_back(uvs[0] * (s1 * s1) + controlUV * (2.0f * s * s1) + uvs[4] * (s * s) + halfUV * (q * outline * 0.94f));
		}
	}
	const int stride = columns + 1;
	uint32_t first = (uint32_t)Vertices.size();
	for (int i = 0; i <= rows; i++)
		for (int k = 0; k <= columns; k++)
		{
			vec3 a = grid[std::min(i + 1, rows) * stride + k] - grid[std::max(i - 1, 0) * stride + k], b = grid[i * stride + std::min(k + 1, columns)] - grid[i * stride + std::max(k - 1, 0)];
			vec3 n = cross(a, b);
			if (dot(n, n) < 1e-6f)
				n = cross(a, half);
			n = normalize(n);
			if (n.z < 0.0f)
				n = -n;
			const float s = (float)i / rows;
			Add(grid[i * stride + k], n, vec4(1.0f, 1.0f, 1.0f, size * 0.04f * s * s), gridUV[i * stride + k] + vec2(10.0f, 0.0f));
		}
	Lattice(first, rows, columns, 2, 2);
}

void NaturalPlants::Lattice(uint32_t first, int rows, int columns, int skipRows, int skipColumns)
{
	auto lay = [&](std::vector<uint32_t>& to, int down, int across)
	{
		for (int i = 0; i + down <= rows; i += down)
			for (int k = 0; k + across <= columns; k += across)
			{
				uint32_t a = first + i * (columns + 1) + k, b = a + down * (columns + 1);
				to.insert(to.end(), { a, a + across, b, a + across, b + across, b });
			}
	};
	lay(Indices, 1, 1);
	lay(Simple, skipRows, skipColumns);
}

// across, along: where the bark is in the texture; x..y at the bottom, z..w at the top. lying: it is drawn on its side there
void NaturalPlants::Trunk(const std::vector<vec4>& path, const Skin& skin, const vec4& across, const vec4& along, float relief, int sides, int rows, bool lying)
{
	if (Rough && rows > 18) // not one of those already made simple
	{
		sides = Rough == 3 ? 6 : Rough == 2 ? 10 : 16;
		rows = Rough == 3 ? 6 : Rough == 2 ? 18 : 48;
	}
	auto turn = [&](float x, float y) { return lying ? vec2(y, x) : vec2(x, y); };
	std::vector<vec3> grid;
	std::vector<vec2> uvs;
	std::vector<float> lengths = { 0.0f };
	for (size_t i = 1; i < path.size(); i++)
		lengths.push_back(lengths.back() + length(path[i].xyz() - path[i - 1].xyz()));
	auto at = [&](float h)
	{
		const float d = h * lengths.back();
		size_t i = 1;
		while (i + 1 < path.size() && lengths[i] < d) i++;
		const float t = (d - lengths[i - 1]) / std::max(lengths[i] - lengths[i - 1], 0.01f);
		const vec4 &p1 = path[i - 1], &p2 = path[i], &p0 = i > 1 ? path[i - 2] : p1, &p3 = i + 1 < path.size() ? path[i + 1] : p2; // Catmull-Rom: no elbow where the original has one
		return p1 + (p2 - p0) * (0.5f * t) + (p0 * 2.0f - p1 * 5.0f + p2 * 4.0f - p3) * (0.5f * t * t) + (p1 * 3.0f - p0 - p2 * 3.0f + p3) * (0.5f * t * t * t);
	};
	float mean = 0.0f;
	for (int i = 0; i < 64; i++)
	{
		const vec2 uv = turn(mix(across.x, across.y, (i % 8 + 0.5f) / 8), mix(along.x, along.y, (i / 8 + 0.5f) / 8));
		mean += skin.Bright(uv.x, uv.y) / 64.0f;
	}
	for (int i = 0; i <= rows; i++)
	{
		const float h = (float)i / rows;
		const vec4 p = at(h);
		const vec3 up = normalize(at(std::min(h + 0.01f, 1.0f)).xyz() - at(std::max(h - 0.01f, 0.0f)).xyz()), x = normalize(cross(up, vec3(0.13f, 0.99f, 0.05f))), y = cross(up, x);
		for (int k = 0; k <= sides; k++)
		{
			const float a = (float)k / sides, there = 1.0f - std::abs(2.0f * a - 1.0f); // there and back, so that the bark has no seam
			const vec2 uv = turn(mix(mix(across.x, across.z, h), mix(across.y, across.w, h), there), mix(along.x, along.y, h));
			const float texel = 0.8f / skin.Width;
			const float bright = (skin.Bright(uv.x - texel, uv.y) + skin.Bright(uv.x, uv.y) + skin.Bright(uv.x + texel, uv.y)) / 3.0f;
			const float r = p.w * (1.0f + 0.3f * std::exp(-h * 16.0f)) + relief * clamp((bright / mean - 1.0f) * 1.2f, -1.0f, 1.0f);
			grid.push_back(p.xyz() + (x * std::cos(a * 6.2831853f) + y * std::sin(a * 6.2831853f)) * r);
			uvs.push_back(uv);
		}
	}
	const int stride = sides + 1;
	uint32_t first = (uint32_t)Vertices.size();
	for (int i = 0; i <= rows; i++)
		for (int k = 0; k <= sides; k++)
		{
			const vec3 a = grid[std::min(i + 1, rows) * stride + k] - grid[std::max(i - 1, 0) * stride + k], b = grid[i * stride + (k + 1) % sides] - grid[i * stride + (k + sides - 1) % sides];
			Add(grid[i * stride + k], normalize(cross(b, a)), vec4(1.0f, 1.0f, 1.0f, 0.0f), uvs[i * stride + k]);
		}
	Lattice(first, rows, sides, rows % 3 ? 2 : 3, 2);
}

void NaturalPlants::Grow(UActor* actor, UTexture* texture)
{
	UMesh* mesh = actor->Mesh;
	const std::string name = mesh->Name;
	const Turn toWorld = Turn::Move(actor->Location + actor->PrePivot) * Turn::Rotate(actor->Rotation) * Turn::Scale(vec3(actor->DrawScale)), meshToWorld = toWorld * mesh->ToObject();
	const float scale = actor->DrawScale;
	uint32_t seed = (uint32_t)(int)(actor->Location.x * 7.0f + actor->Location.y * 13.0f) | 1u;

	struct Corner { vec3 Point; vec2 UV; };
	std::vector<Corner> solid, leaves; // three to a triangle
	for (const UMesh::Part& part : mesh->Parts)
		for (const UMesh::Corner& c : part.Corners)
			((part.Flags & PF_Masked) ? leaves : solid).push_back({ meshToWorld * c.Point, c.UV });
	const Skin skin(texture);
	if (skin.Pixels.empty())
		return;
	auto same = [&](const vec3& a, const vec3& b) { vec3 d = a - b; return dot(d, d) < 0.01f; };

	// The triangles of one leaf share edges with each other
	const int count = (int)leaves.size() / 3;
	std::vector<int> group(count);
	for (int i = 0; i < count; i++)
	{
		group[i] = i;
		for (int j = 0; j < i; j++)
		{
			int shared = 0;
			for (int a = 0; a < 3; a++)
				for (int b = 0; b < 3; b++)
					shared += same(leaves[i * 3 + a].Point, leaves[j * 3 + b].Point);
			if (shared < 2)
				continue;
			const int from = group[i], to = group[j];
			for (int k = 0; k <= i; k++)
				if (group[k] == from) group[k] = to;
		}
	}
	std::map<int, std::vector<Corner>> parts; // the distinct points of each leaf
	std::map<int, std::vector<int>> uses;     // and in how many of its triangles
	for (int i = 0; i < count * 3; i++)
	{
		std::vector<Corner>& part = parts[group[i / 3]];
		std::vector<int>& use = uses[group[i / 3]];
		size_t k = 0;
		while (k < part.size() && !same(part[k].Point, leaves[i].Point)) k++;
		if (k == part.size()) { part.push_back(leaves[i]); use.push_back(0); }
		use[k]++;
	}

	if (name == "Plant3M") // broad leaves, each a fan of four triangles
	{
		float ground = 1e30f;
		vec3 middle(0.0f);
		for (const Corner& c : solid) { ground = std::min(ground, c.Point.z); middle += c.Point * (1.0f / solid.size()); }
		const vec3 brown = skin.Average([](const vec4& p) { return p.x > p.y && p.x > 0.25f; }) * 0.7f;
		for (auto& it : parts)
		{
			std::vector<Corner>& p = it.second;
			std::vector<int>& use = uses[it.first];
			if (p.size() != 5)
				continue;
			int centre = (int)(std::max_element(use.begin(), use.end()) - use.begin());
			int tip = centre ? 0 : 1; // the farthest from the middle of the leaf; the base is across from it
			for (int k = 0; k < 5; k++)
				if (k != centre && length(p[k].Point - p[centre].Point) > length(p[tip].Point - p[centre].Point)) tip = k;
			int base = -1;
			const vec3 ahead = normalize(p[tip].Point - p[centre].Point);
			for (int k = 0; k < 5; k++)
				if (k != centre && k != tip && (base < 0 || dot(normalize(p[k].Point - p[centre].Point), ahead) < dot(normalize(p[base].Point - p[centre].Point), ahead))) base = k;
			int left = 0;
			while (left == centre || left == tip || left == base) left++;
			int right = left + 1;
			while (right == centre || right == tip || right == base) right++;
			const vec3 points[5] = { p[base].Point, p[left].Point, p[right].Point, p[centre].Point, p[tip].Point };
			const vec2 uvs[5] = { p[base].UV, p[left].UV, p[right].UV, p[centre].UV, p[tip].UV };
			Blade(points, uvs);
			std::vector<vec4> stalk;
			const vec3 foot(mix(middle.x, points[0].x, 0.35f), mix(middle.y, points[0].y, 0.35f), ground - 4.0f);
			for (int k = 0; k <= 6; k++)
			{
				const float t = k / 6.0f;
				vec3 q = mix(foot, points[0], t) + vec3(0.0f, 0.0f, std::sin(t * 3.14159f) * (points[0].z - ground) * 0.25f);
				stalk.push_back(vec4(q, scale * (0.55f - 0.3f * t)));
			}
			Tube(stalk, 6, brown, 0.0f);
		}
		return;
	}

	if (name == "Plant4M" || name == "Plant5M") // broad leaves hanging from the ends of bent stems
	{
		typedef std::vector<vec4> Path; // x, y, z of the original, and how thick
		static const std::vector<Path> stems4 = {
			{ { -1.6f, -8.0f, -38.0f, 1.9f }, { -5.0f, -6.8f, -24.0f, 1.3f }, { -8.7f, -4.3f, -8.3f, 1.0f }, { -13.0f, -1.8f, 6.0f, 0.75f }, { -14.8f, -1.2f, 13.8f, 0.5f } },
			{ { 0.4f, -8.4f, -38.0f, 1.9f }, { 3.6f, -6.4f, -21.0f, 1.3f }, { 7.3f, -3.2f, -3.6f, 1.0f }, { 11.4f, 0.8f, 15.0f, 0.75f }, { 12.1f, 2.2f, 24.2f, 0.5f } } };
		static const std::vector<Path> stems5 = {
			{ { 4.4f, -9.8f, -45.0f, 2.6f }, { 4.2f, -8.8f, -36.0f, 1.7f }, { -1.5f, -8.0f, -23.0f, 1.2f }, { -7.1f, -7.3f, -8.9f, 1.0f }, { -14.0f, -6.0f, 6.0f, 0.75f }, { -16.4f, -6.2f, 14.0f, 0.5f } },
			{ { 4.4f, -9.8f, -45.0f, 2.6f }, { 4.4f, -8.8f, -36.0f, 1.7f }, { 7.0f, -6.3f, -22.0f, 1.2f }, { 10.6f, -3.4f, -6.7f, 1.0f }, { 14.4f, 2.0f, 12.0f, 0.75f }, { 15.4f, 4.2f, 19.8f, 0.5f } },
			{ { 4.4f, -9.8f, -45.0f, 2.6f }, { 4.5f, -9.2f, -16.0f, 1.7f }, { 4.7f, -8.6f, 9.8f, 1.3f }, { 6.6f, -3.4f, 26.0f, 0.8f }, { 7.8f, -0.4f, 36.6f, 0.5f } },
			{ { 4.4f, -9.8f, -45.0f, 2.6f }, { 4.3f, -9.4f, -16.0f, 1.7f }, { 3.8f, -8.4f, 9.8f, 1.3f }, { -1.8f, -1.8f, 29.0f, 0.8f }, { -5.0f, 1.2f, 43.2f, 0.5f } } };
		const bool four = name == "Plant4M";
		const vec4 root = (four ? stems4 : stems5).front().front();
		const vec3 foot = toWorld * root.xyz();
		const float turn = 1.6f + 0.5f * Random(seed), small = 0.62f + 0.16f * Random(seed);
		for (int copy = 0; copy < 2; copy++) // it comes with a younger one, turned to the gaps
		{
			const float size = copy ? small : 1.0f, c = copy ? std::cos(turn) : 1.0f, s = copy ? std::sin(turn) : 0.0f;
			auto put = [&](const vec3& p) { const vec3 d = (p - foot) * size; return foot + vec3(d.x * c - d.y * s, d.x * s + d.y * c, d.z); };
			for (const Path& stem : four ? stems4 : stems5)
			{
				Path path;
				for (const vec4& p : stem)
					path.push_back(vec4(put(toWorld * p.xyz()), p.w * scale * size));
				Trunk(path, skin, vec4(0.44f, 0.5f, 0.44f, 0.5f), vec4(0.06f, 0.9f, 0.0f, 0.0f), scale * size * 0.16f, 10, 30, true);
			}
			for (int i = 0; four && i < 3; i++) // leaves not yet unrolled
			{
				const float tall = i == 0 ? 73.0f : 34.0f + 14.0f * Random(seed), lean = i == 0 ? 0.03f : 0.2f, way = 2.2f * i + 0.7f;
				Path path;
				for (int k = 0; k <= 4; k++)
				{
					const float t = k / 4.0f, out = tall * lean * t * t;
					const vec3 p(root.x + 1.0f + std::cos(way) * (out + 1.2f), root.y + std::sin(way) * (out + 1.2f), root.z + tall * t);
					path.push_back(vec4(put(toWorld * p), scale * size * (0.12f + (i == 0 ? 1.9f : 1.3f) * std::pow(1.0f - t, 0.7f) * (0.6f + 0.8f * t))));
				}
				Trunk(path, skin, vec4(0.53f, 0.6f, 0.53f, 0.6f), vec4(0.03f, 0.6f, 0.0f, 0.0f), scale * size * 0.1f, 10, 24, true);
			}
			for (auto& it : parts)
			{
				const std::vector<Corner>& p = it.second;
				if (p.size() < 7)
					continue;
				int base = 0, tip = 0, left = 0, right = 1;
				for (int k = 0; k < (int)p.size(); k++)
				{
					if (p[k].Point.z > p[base].Point.z) base = k;
					if (p[k].Point.z < p[tip].Point.z) tip = k;
					for (int j = 0; j < k; j++)
						if (std::abs(p[j].Point.z - p[k].Point.z) < scale && length(p[j].Point - p[k].Point) > length(p[left].Point - p[right].Point) * (std::abs(p[left].Point.z - p[right].Point.z) < scale ? 1.0f : 0.0f)) { left = j; right = k; }
				}
				const vec3 side = p[right].Point - p[left].Point, along = p[tip].Point - p[base].Point;
				vec3 out = normalize(cross(along, side)), middle = (p[left].Point + p[right].Point) * 0.5f;
				if (dot(out, middle - foot) < 0.0f)
					out = -out;
				middle += out * (length(along) * 0.07f); // arched, as its weight has it
				const vec3 points[5] = { put(p[base].Point), put(p[left].Point), put(p[right].Point), put(middle), put(p[tip].Point - out * (length(along) * 0.05f)) };
				const vec2 heart = (p[left].UV + p[right].UV) * 0.5f;
				auto inside = [&](int k, float t) { return heart + (p[k].UV - heart) * t; }; // the picture of the leaf is narrower than the leaf was
				const vec2 uvs[5] = { inside(base, 0.86f), inside(left, 0.72f), inside(right, 0.72f), heart, inside(tip, 0.86f) };
				Blade(points, uvs, vec3(out.x * c - out.y * s, out.x * s + out.y * c, out.z));
			}
		}
		return;
	}

	if (name == "SeaWeedM") // diamonds on strings: long leaves on stalks that rise as high
	{
		const vec3 leaf = skin.Average([](const vec4& p) { return p.y > 0.15f; });
		const Style style{ 15, 0.013f, -0.25f, 1.3f, scale * 0.22f, mix(leaf, vec3(leaf.y * 0.75f, leaf.y * 0.8f, leaf.y * 0.3f), 0.6f), leaf * 0.5f, NoPicture };
		for (int i = 0; i < 4; i++)
		{
			const float turn = i * 1.7f + Random(seed), tall = 77.0f * scale * (1.0f - 0.18f * i), away = scale * (4.0f + 8.0f * Random(seed));
			const vec3 way(std::cos(turn), std::sin(turn), 0.0f), foot = toWorld.At;
			Bend bend;
			bend.Base = foot + way * (scale * 2.0f);
			bend.Mid = foot + way * away + vec3(0.0f, 0.0f, tall * 0.48f);
			bend.Tip = foot - way * (away * 0.6f) + vec3(0.0f, 0.0f, tall);
			bend.Side = vec3(std::cos(turn * 2.3f), std::sin(turn * 2.3f), 0.0f);
			bend.Half = scale * 9.0f;
			Frond(bend, style, seed);
		}
		return;
	}

	if (name == "Plant6M" || name == "Plant7M") // a few cut-outs crossing each other: a tuft of lobed leaves as wide and as tall
	{
		vec3 low(1e30f), high(-1e30f);
		for (const Corner& c : leaves)
			for (int k = 0; k < 3; k++) { low[k] = std::min(low[k], c.Point[k]); high[k] = std::max(high[k], c.Point[k]); }
		if (leaves.empty())
			return;
		const float reach = std::max(high.x - low.x, high.y - low.y) * 0.5f, tall = high.z - low.z;
		const vec3 heart((low.x + high.x) * 0.5f, (low.y + high.y) * 0.5f, low.z - tall * 0.02f);
		const vec3 leaf = skin.Average([](const vec4& p) { return p.y > p.x * 1.1f; });
		const Style style{ 15, 0.034f, 0.3f, 0.8f, tall * 0.011f, leaf * 1.25f, skin.Average([](const vec4& p) { return p.x > p.y; }) };
		for (int i = 0; i < 13; i++)
		{
			const float out = 0.25f + 0.75f * i / 12.0f, turn = i * 2.4f + 0.5f * Random(seed), size = 0.8f + 0.3f * Random(seed);
			const vec3 way(std::cos(turn), std::sin(turn), 0.0f);
			Bend bend;
			bend.Base = heart + way * (reach * 0.06f);
			bend.Mid = heart + way * (reach * 0.4f * out * size) + vec3(0.0f, 0.0f, tall * (0.62f - 0.25f * out) * size);
			bend.Tip = heart + way * (reach * 1.05f * out * size) + vec3(0.0f, 0.0f, tall * (1.05f - 0.75f * out) * size);
			bend.Side = vec3(-way.y, way.x, 0.0f);
			bend.Half = tall * 0.13f * size;
			Frond(bend, style, seed);
		}
		return;
	}

	const bool palm = name == "Tree5M";
	vec3 green = skin.Average([](const vec4& p) { return p.y > p.x * 1.25f && p.y > 0.12f; });
	green = mix(green, vec3(green.y * 0.8f, green.y * 0.85f, green.y * 0.35f), 0.45f); // the palette of the texture is that of a toy
	const vec3 brown = skin.Average([](const vec4& p) { return p.x > p.y * 1.35f && p.x > 0.2f; });
	Style style = palm ? Style{ 40, 0.0085f, 0.42f, 0.75f, scale * 0.95f, green * 1.1f, brown * 0.85f, PalmLeaf } : Style{ 22, 0.027f, 0.3f, 0.5f, scale * 0.5f, green * 1.05f, brown * 0.8f };

	// Leaves start on the trunk, spread at two points and end at a third; some have a shoot beside them, one lone triangle
	struct Crown { vec3 Place; std::vector<Bend> Bends; };
	std::vector<Crown> crowns;
	for (auto& it : parts)
	{
		std::vector<Corner> starts, rest, shoots;
		for (size_t k = 0; k < it.second.size(); k++)
		{
			const Corner& c = it.second[k];
			bool onTrunk = std::any_of(solid.begin(), solid.end(), [&](const Corner& s) { return same(s.Point, c.Point); });
			if (onTrunk && starts.size() < 2) { starts.push_back(c); continue; }
			rest.push_back(c);
		}
		if (starts.empty() || rest.size() < 3)
			continue;
		const vec3 base = (starts.front().Point + starts.back().Point) * 0.5f;
		std::sort(rest.begin(), rest.end(), [&](const Corner& a, const Corner& b) { return length(a.Point - base) > length(b.Point - base); });
		const vec3 tip = rest[0].Point;
		// The two it is widest at lie to either side of the way to the tip
		size_t a = 1, b = 2;
		if (rest.size() > 3)
		{
			float widest = -1.0f;
			for (size_t i = 1; i < rest.size(); i++)
				for (size_t j = i + 1; j < rest.size(); j++)
				{
					vec3 d = rest[i].Point - rest[j].Point;
					if (length(d) > widest) { widest = length(d); a = i; b = j; }
				}
		}
		Bend bend;
		bend.Base = base;
		bend.Mid = (rest[a].Point + rest[b].Point) * 0.5f;
		bend.Tip = tip;
		bend.Side = normalize(rest[a].Point - rest[b].Point);
		bend.Half = length(rest[a].Point - rest[b].Point) * 0.5f;
		size_t c = 0;
		while (c < crowns.size() && length(crowns[c].Place - base) > 25.0f * scale * 0.5f) c++;
		if (c == crowns.size())
			crowns.push_back({ base, {} });
		crowns[c].Bends.push_back(bend);
	}
	for (Crown& crown : crowns)
	{
		std::vector<Bend>& bends = crown.Bends;
		vec3 heart(0.0f);
		for (const Bend& bend : bends)
			heart += bend.Base * (1.0f / bends.size());
		auto heading = [](const Bend& b) { return std::atan2(b.Tip.y - b.Base.y, b.Tip.x - b.Base.x); };
		std::sort(bends.begin(), bends.end(), [&](const Bend& a, const Bend& b) { return heading(a) < heading(b); });
		auto grown = [&](float turn, float reach, float rise, float fall) // one more, that many times as long as its neighbours
		{
			float size = 0.0f, half = 0.0f;
			for (const Bend& bend : bends) { size += length(bend.Tip - bend.Base) / bends.size(); half += bend.Half / bends.size(); }
			const vec3 out(std::cos(turn), std::sin(turn), 0.0f);
			Bend bend;
			bend.Base = heart + out * (scale * 1.5f);
			bend.Mid = heart + out * (size * reach * 0.45f) + vec3(0.0f, 0.0f, size * rise);
			bend.Tip = heart + out * (size * reach * (fall < -0.5f ? 0.5f : 0.95f)) + vec3(0.0f, 0.0f, size * fall);
			bend.Side = vec3(-out.y, out.x, 0.0f);
			bend.Half = half * (0.8f + 0.2f * reach);
			return bend;
		};
		const size_t original = bends.size();
		for (size_t i = 0; i < original; i++)
			Frond(bends[i], style, seed);
		for (size_t i = 0; i < original; i++) // the gaps between them, with younger ones standing higher
		{
			const float from = heading(bends[i]), to = i + 1 < original ? heading(bends[i + 1]) : heading(bends[0]) + 6.2831853f;
			const int more = std::max(1, (int)((to - from) / 0.75f));
			for (int k = 1; k <= more; k++)
				Frond(grown(mix(from, to, k / (more + 1.0f)) + 0.2f * (Random(seed) - 0.5f), 0.75f + 0.25f * Random(seed), 0.16f + 0.2f * Random(seed), -0.05f + 0.3f * Random(seed)), style, seed);
		}
		if (palm) // and a few old ones hanging along the trunk
		{
			Style old = style;
			old.Green = mix(style.Green, brown, 0.75f);
			old.Droop = 0.8f;
			old.Pairs = 26;
			const float turn = Random(seed) * 6.28f;
			for (int k = 0; k < 3; k++)
				Frond(grown(turn + k * 2.1f + 0.5f * Random(seed), 0.6f, -0.12f, -0.62f), old, seed);
		}
	}

	auto place = [&](float x, float y, float z, float radius) { return vec4(toWorld * vec3(x, y, z), radius * scale); };
	if (palm)
		Trunk({ place(-0.8f, -0.8f, -88.0f, 12.0f), place(-0.8f, -1.6f, -50.0f, 9.6f), place(0.6f, -3.6f, 0.0f, 7.2f), place(-0.2f, -7.4f, 70.0f, 5.0f), place(-0.2f, -8.0f, 78.0f, 1.0f) }, skin, vec4(0.505f, 0.985f, 0.66f, 0.845f), vec4(0.93f, 0.065f, 0.0f, 0.0f), scale * 1.1f);
	else // the two stems of Tree7M
	{
		Trunk({ place(0.5f, 2.6f, -70.0f, 4.6f), place(0.8f, 9.0f, -44.0f, 3.8f), place(1.6f, 22.0f, -8.0f, 3.6f), place(1.6f, 28.0f, 6.0f, 2.8f), place(1.6f, 30.0f, 11.0f, 0.6f) }, skin, vec4(0.76f, 0.97f, 0.76f, 0.97f), vec4(0.97f, 0.35f, 0.0f, 0.0f), scale * 0.45f);
		Trunk({ place(0.3f, -1.4f, -70.0f, 4.6f), place(2.0f, -8.0f, -36.0f, 4.0f), place(6.0f, -26.0f, 20.0f, 3.6f), place(11.6f, -46.4f, 71.0f, 3.0f), place(12.6f, -50.0f, 82.0f, 0.6f) }, skin, vec4(0.76f, 0.97f, 0.76f, 0.97f), vec4(0.97f, 0.03f, 0.0f, 0.0f), scale * 0.45f);
	}
}

void NaturalPlants::Build(const std::vector<UActor*>& actors, const TerrainRefine& terrain)
{
	for (UActor* actor : actors)
	{
		Plant plant;
		plant.Name = actor->Mesh->Name;
		const std::string& name = plant.Name;
		if (name != "Tree5M" && name != "Tree7M" && name != "Plant3M" && name != "Plant4M" && name != "Plant5M" && name != "Plant6M" && name != "Plant7M" && name != "SeaWeedM")
			continue;
		plant.First = (uint32_t)Indices.size();
		plant.FirstSimple = (uint32_t)Simple.size();
		plant.FirstVertex = (uint32_t)Vertices.size();
		if (actor->Mesh->Parts.empty())
			continue;
		plant.Texture = actor->Mesh->Parts.front().Texture;
		Grow(actor, plant.Texture);
		plant.Count = (uint32_t)Indices.size() - plant.First;
		plant.SimpleCount = (uint32_t)Simple.size() - plant.FirstSimple;
		plant.VertexCount = (uint32_t)Vertices.size() - plant.FirstVertex;
		if (plant.Count)
			Plants[actor] = plant;
		if (name == "Tree5M" || name == "Tree7M")
			Crowns.push_back(std::max_element(Vertices.begin() + plant.FirstVertex, Vertices.end(), [](const Vertex& a, const Vertex& b) { return a.Position.z < b.Position.z; })->Position);
	}
	const size_t original = Indices.size();
	Overgrow(terrain);

	for (auto& it : Plants)
		it.second.FirstSimple += (uint32_t)Indices.size();
	for (Clump& clump : Clumps)
		clump.First[1] += (uint32_t)Indices.size();
	fprintf(stderr, "Level: %zu plants, %zuk triangles; %zu clumps more, %zuk triangles, %zuk when far, %zuk vertices\n", Plants.size(), original / 3000, Clumps.size(), (Indices.size() - original) / 3000, Simple.size() / 3000, Vertices.size() / 1000);
}

void NaturalPlants::AddCasters(ShadowCasters& casters)
{
	auto add = [&](const std::vector<uint32_t>& from, size_t first, size_t count)
	{
		for (size_t i = first; i < first + count; i++)
		{
			casters.Indices.push_back((uint32_t)casters.Vertices.size());
			casters.Vertices.push_back({ Vertices[from[i]].Position, vec2(Vertices[from[i]].Card.z + 1.0f, 0.0f) }); // the exporter must know leaves, which let light through
		}
		casters.EndRange();
	};
	for (const auto& it : Plants)
		add(Indices, it.second.First, it.second.Count);
	for (Clump& clump : Clumps)
		if (clump.Shades)
		{
			clump.Caster = casters.Ranges.size();
			add(Simple, clump.First[1] - Indices.size(), clump.Count[1]);
		}
	Vertices = {};
	Indices = {};
	Simple = {};
}

