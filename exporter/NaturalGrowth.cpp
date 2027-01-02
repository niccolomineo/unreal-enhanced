#include "NaturalPlants.h"
#include "NaturalGround.h"

// What settles by itself on the bare rock of the map. Where: worked out from the shape of the ground, always the same way.
// Thick in some places and none in others; never on the ways the game walks, nor before doors.

static const float SeenCell = 256.0f, ClumpCell = 520.0f;
// Nobody gets near enough to most of it to tell one leaf from another: there leaves are fewer, larger and simpler (NaturalPlants::Rough)
static const float RoughFrom[3] = { 60.0f, 550.0f, 1900.0f }, Larger[4] = { 1.0f, 1.35f, 2.0f, 3.2f };

void NaturalPlants::Leaf(const vec3& root, const vec3& way, const vec3& face, float size, float wide, bool lobed, const vec3& color, float sway, float open)
{
	const vec3 across = Unit(cross(way, face));
	vec3 n = cross(across, way);
	if (dot(n, face) < 0.0f)
		n = -n;
	const vec2 uv(-10.0f - clamp(open, 0.05f, 1.0f), Look.y);
	const uint32_t first = (uint32_t)Vertices.size();
	size *= Larger[Rough];
	auto put = [&](float x, float y, float bright) // folded along its rib, the tip hanging
	{
		const vec3 p = root + (across * (x * wide) + way * y - n * (std::abs(x) * wide * 0.35f + y * y * 0.16f)) * size;
		Add(p, Unit(n - across * (x * 0.8f) + way * (y * 0.3f)), vec4(color * bright, sway), uv);
	};
	if (Rough)
	{
		put(0.0f, 0.0f, 0.85f);
		put(-0.5f, 0.4f, 1.0f);
		put(0.5f, 0.4f, 1.0f);
		put(0.0f, 1.0f, 1.05f);
		Loose.push_back((uint32_t)Simple.size());
		for (std::vector<uint32_t>* to : { &Indices, &Simple })
			to->insert(to->end(), { first, first + 1, first + 3, first, first + 3, first + 2 });
		return;
	}
	if (lobed)
	{
		put(0.0f, 0.34f, 1.12f);
		put(0.0f, 0.06f, 0.95f);
		static const float half[4][2] = { { 0.36f, -0.06f }, { 0.54f, 0.3f }, { 0.25f, 0.46f }, { 0.0f, 1.0f } };
		for (int k = 0; k < 4; k++) put(-half[k][0], half[k][1], 0.9f);
		for (int k = 2; k >= 0; k--) put(half[k][0], half[k][1], 0.9f);
		for (uint32_t k = 1; k <= 8; k++)
			Indices.insert(Indices.end(), { first, first + k, first + k % 8 + 1 });
		Loose.push_back((uint32_t)Simple.size());
		Simple.insert(Simple.end(), { first + 1, first + 3, first + 5, first + 1, first + 5, first + 7 });
		return;
	}
	put(0.0f, 0.0f, 0.8f);
	put(-0.5f, 0.42f, 0.95f);
	put(0.5f, 0.42f, 0.95f);
	put(0.0f, 0.45f, 1.1f);
	put(0.0f, 1.0f, 1.05f);
	for (uint32_t k : { 0, 1, 3, 0, 3, 2, 1, 4, 3, 3, 4, 2 })
		Indices.push_back(first + k);
	Loose.push_back((uint32_t)Simple.size());
	for (uint32_t k : { 0, 1, 4, 0, 4, 2 })
		Simple.push_back(first + k);
}

void NaturalPlants::Sheet(Picture of, const std::vector<vec3>& points, int columns, const vec3& face, const vec3& color)
{
	const uint32_t first = (uint32_t)Vertices.size();
	const int rows = (int)points.size() / columns;
	for (int i = 0; i < rows; i++)
		for (int k = 0; k < columns; k++)
		{
			const vec3 along = points[std::min(i + 1, rows - 1) * columns + k] - points[std::max(i - 1, 0) * columns + k], across = points[i * columns + std::min(k + 1, columns - 1)] - points[i * columns + std::max(k - 1, 0)];
			vec3 n = Unit(cross(across, along));
			if (dot(n, face) < 0.0f) n = -n;
			Vertices.push_back({ points[i * columns + k], n, vec4(color, 0.0f), Look, vec4((float)k / (columns - 1), 1.0f - (float)i / (rows - 1), (float)of, (float)(i * columns + k)) });
		}
	if (rows == 2 && columns == 2) Loose.push_back((uint32_t)Simple.size());
	for (std::vector<uint32_t>* to : { &Indices, &Simple })
		for (int i = 0; i + 1 < rows; i++)
			for (int k = 0; k + 1 < columns; k++)
			{
				const uint32_t a = first + i * columns + k, b = a + columns;
				to->insert(to->end(), { a, a + 1, b, a + 1, b + 1, b });
			}
}

void NaturalPlants::Spray(Picture of, const vec3& root, const vec3& way, const vec3& face, float tall, float wide, const vec3& color)
{
	const vec3 across = Unit(cross(way, face)) * (wide * 0.5f);
	Sheet(of, { root - across, root + across, root - across + way * tall, root + across + way * tall }, 2, face, color);
}

// Ivy: climbs along the rock, branching, with leaves on both sides that hang away from it
void NaturalPlants::Creep(const Ground& ground, Spot at, vec3 way, float length_, const vec3& tone, uint32_t& seed, int depth)
{
	const float step = 10.0f * Larger[Rough];
	std::vector<vec4> stem;
	int stuck = 0;
	float light = -1.0f;
	for (float walked = 0.0f; walked < length_; walked += step)
	{
		const float left = 1.0f - walked / length_;
		if (light < 0.0f || Random(seed) < 0.12f)
		{
			const vec3 here = ground.Terrain.Gather(at.Flat + at.Normal * 18.0f, &at.Normal);
			const float bright = here.x * 0.3f + here.y * 0.6f + here.z * 0.1f;
			light = light < 0.0f ? bright : mix(light, bright, 0.5f);
		}
		Look = vec2(-10.5f, light);
		stem.push_back(vec4(at.Place + at.Normal * 0.8f, (depth ? 0.9f : 1.6f) * left + 0.35f));
		const vec3 side = Unit(cross(at.Normal, way));
		const float reach = 5.0f + 17.0f * std::sqrt(left);
		const int leaves = (int)(0.45f + 1.1f * Random(seed));
		for (int i = 0; i < leaves; i++)
		{
			const float off = (Random(seed) + Random(seed) - 1.0f) * reach * 0.8f;
			const Spot s = ground.At(at.Flat + side * off + way * (step * (Random(seed) - 0.5f)), at.Normal);
			if (!s.Found || ground.Terrain.Water.DepthOf(s.Place) > 0.0f)
				continue;
			const float lift = Random(seed), tall = (21.0f + 13.0f * Random(seed)) * (0.6f + 0.4f * std::sqrt(left)) * Larger[Rough];
			const vec3 face = Unit(s.Normal + Up * 0.12f + Scatter(seed) * 0.35f); // its stem goes the way of this one, more or less: the leaves in the picture hang
			vec3 along = Unit(way * 0.5f + side * (off > 0.0f ? 0.35f : -0.35f) + (Up - s.Normal * s.Normal.z) * 0.9f);
			along = Unit(along - face * dot(along, face));
			Look.x = -10.5f - 0.5f * lift;
			Spray(Ivy, s.Place + s.Normal * (2.5f + 4.5f * lift) - along * (tall * 0.5f), along, face, tall, tall * (Random(seed) < 0.5f ? 1.0f : -1.0f), tone * (0.8f + 0.4f * Random(seed)));
		}

		way = Unit(way + side * (Random(seed) - 0.5f) * 0.8f + (Up - at.Normal * at.Normal.z) * 0.1f);
		const Spot next = ground.At(at.Flat + way * step, at.Normal);
		if (!next.Found || ground.Terrain.Water.DepthOf(next.Place) > 0.0f)
			break;
		if (length(next.Flat - at.Flat) < step * 0.35f)
		{
			if (++stuck > 3)
				break;
			way = Unit(side * (Random(seed) < 0.5f ? 1.0f : -1.0f) + way * 0.2f); // along the edge it came to
		}
		at = next;
		way = Unit(way - at.Normal * dot(way, at.Normal));
		if (depth < 2 && left > 0.25f && Random(seed) < 0.055f * Larger[Rough])
			Creep(ground, at, Unit(way + side * (Random(seed) < 0.5f ? 0.9f : -0.9f)), length_ * left * (0.4f + 0.4f * Random(seed)), tone, seed, depth + 1);
		Look = vec2(-10.5f, light);
	}
	if (stem.size() > 2 && Rough < 2)
		Tube(stem, 3, vec3(0.13f, 0.095f, 0.06f), 0.0f);
}

// A liana: hangs from the rock in front of it
void NaturalPlants::Hang(const Ground& ground, Spot at, float length_, const vec3& tone, uint32_t& seed)
{
	const vec3 out = Unit(vec3(at.Normal.x, at.Normal.y, 0.001f)), side(-out.y, out.x, 0.0f), origin = at.Place;
	const float step = 9.0f * Larger[Rough], full = 0.35f + 0.65f * Random(seed), turn = Random(seed) * 6.28f;
	const vec3 here = ground.Terrain.Gather(at.Flat + at.Normal * 18.0f, &at.Normal);
	Look = vec2(-10.75f, here.x * 0.3f + here.y * 0.6f + here.z * 0.1f);
	std::vector<vec4> stem;
	const int every = Rough ? 3 : 4;
	float far = 2.0f, drift = 0.0f;
	vec3 walk = at.Flat;
	for (float down = 0.0f; down < length_; down += step)
	{
		const Spot s = ground.At(walk - Up * (down > 0.0f ? step : 0.0f), out);
		if (!s.Found || s.Floor > 0.4f || (down > 0.0f && walk.z - s.Flat.z < step * 0.3f))
			break;
		walk = s.Flat;
		const float wall = dot(s.Place - origin, out) + 3.0f;
		if (wall > far + 45.0f) // a ledge
			break;
		far = std::max(wall, far - 0.5f);
		drift += (Random(seed) - 0.5f) * 1.5f;
		const vec3 p = origin + out * far + side * drift - Up * down;
		if (ground.Terrain.Water.DepthOf(p) > 0.0f)
			break;
		const float t = down / length_;
		stem.push_back(vec4(p, 1.1f - 0.7f * t));
		if (stem.size() <= (size_t)every || (stem.size() - 1) % every || Random(seed) > full + 0.3f * t)
			continue;
		const vec3 from = stem[stem.size() - 1 - every].xyz();
		const float a = turn + down * 0.05f, wide = (11.0f + 5.0f * Random(seed)) * (1.0f - 0.35f * t) * (1.0f + 0.5f * Rough);
		const vec3 across = Unit(side * std::cos(a) + out * (0.8f * std::sin(a))) * wide, lift = out * 0.6f;
		Look.x = -10.6f - 0.4f * Random(seed);
		Sheet(Strand, { p - across + lift, p + across + lift, from - across + lift, from + across + lift }, 2, Unit(out + Up * 0.4f), tone * (0.85f + 0.4f * Random(seed))); // its leaves point down
	}
	if (stem.size() > 2 && Rough < 2)
		Tube(stem, 3, vec3(0.15f, 0.12f, 0.07f), 5.0f);
}

void NaturalPlants::Fern(const vec3& foot, const vec3& up, float size, uint32_t& seed)
{
	const float light = Look.y, turn = Random(seed) * 6.28f;
	const vec3 x = Unit(cross(up, vec3(0.31f, 0.95f, 0.02f))), y = cross(up, x);
	const vec3 green = vec3(0.16f, 0.27f, 0.07f) * (0.8f + 0.5f * Random(seed));
	const Style style{ 15, 0.021f, 0.35f, 0.55f, size * 0.011f, green, vec3(0.20f, 0.13f, 0.06f) };
	const int count = (Rough > 1 ? 6 : 8) + (int)(5 * Random(seed));
	for (int i = 0; i < count; i++)
	{
		const float a = turn + i * 2.4f + 0.4f * Random(seed), young = (float)i / count, reach = size * (0.75f + 0.45f * Random(seed)) * (1.05f - 0.35f * young);
		const vec3 out = x * std::cos(a) + y * std::sin(a);
		Look = vec2(-10.95f + 0.3f * young, light);
		Bend bend;
		bend.Base = foot + out * (size * 0.03f);
		bend.Mid = foot + out * (reach * (0.42f - 0.18f * young)) + up * (reach * (0.42f + 0.22f * young));
		bend.Tip = foot + out * (reach * (0.98f - 0.3f * young)) + up * (reach * (0.18f + 0.6f * young)) - Up * (reach * 0.08f);
		bend.Side = cross(up, out);
		bend.Half = reach * 0.2f;
		Frond(bend, style, seed);
	}
}

void NaturalPlants::Bush(const vec3& foot, const vec3& up, float size, uint32_t& seed)
{
	const float light = Look.y, turn = Random(seed) * 6.28f, kind = Random(seed);
	const vec3 x = Unit(cross(up, vec3(0.31f, 0.95f, 0.02f))), y = cross(up, x);
	const vec3 green = (kind < 0.4f ? vec3(0.13f, 0.225f, 0.072f) : kind < 0.75f ? vec3(0.20f, 0.265f, 0.08f) : vec3(0.18f, 0.215f, 0.09f)) * (0.85f + 0.4f * Random(seed));
	const bool blooms = Random(seed) < 0.3f;
	const vec3 petal = Random(seed) < 0.5f ? vec3(0.62f, 0.55f, 0.42f) : vec3(0.50f, 0.20f, 0.42f);
	const float wide = kind < 0.4f ? 0.42f : 0.62f, leaf = size * (0.13f + 0.05f * Random(seed));
	const int stems = (int)((11 + 7 * Random(seed)) / (Rough == 3 ? 2.2f : Rough == 2 ? 1.6f : 1.0f)), perStem = Rough == 3 ? 1 : Rough == 2 ? 2 : 3;
	for (int i = 0; i < stems; i++)
	{
		const float a = turn + i * 2.4f, lean = 0.15f + 0.85f * std::sqrt((i + 0.5f) / stems), tall = size * (0.75f + 0.45f * Random(seed));
		const vec3 out = x * std::cos(a) + y * std::sin(a);
		std::vector<vec4> stem;
		for (int k = 0; k <= 5; k++)
		{
			const float t = k / 5.0f;
			stem.push_back(vec4(foot + out * (tall * lean * t * (0.55f + 0.45f * t)) + up * (tall * t * (1.0f - 0.45f * lean * t)) + Scatter(seed) * (size * 0.04f * t), size * 0.013f * (1.1f - 0.8f * t)));
		}
		Look = vec2(-10.6f, light);
		if (Rough < 2)
			Tube({ stem[0], stem[2], stem[5] }, 3, vec3(0.14f, 0.10f, 0.06f), size * 0.02f);
		for (int k = 0; k < perStem; k++)
		{
			const float t = k ? 0.25f + 0.6f * (k - Random(seed)) / (perStem - 1) : 0.8f, at = t * 5.0f; // the first goes on beyond the stem
			const int j = std::min((int)at, 4);
			const vec3 p = mix(stem[j].xyz(), stem[j + 1].xyz(), at - j), along = Unit(stem[j + 1].xyz() - stem[j].xyz());
			const float b = k * 2.4f + a;
			const vec3 s = Unit(cross(along, vec3(0.2f, 0.3f, 0.93f))), away = s * std::cos(b) + cross(along, s) * std::sin(b);
			Look.x = -10.45f - 0.55f * Ramp(0.1f, 1.0f, t * (0.55f + 0.45f * lean));
			const float twig = leaf * (3.0f + 1.2f * Random(seed)) * (Rough > 1 ? 1.35f : 1.0f);
			Spray(Twig, p, k ? Unit(away * 0.7f + along * 0.8f + Up * 0.15f) : Unit(along + Scatter(seed) * 0.2f), Unit(away * (k ? 0.0f : 0.5f) + up + Scatter(seed) * 0.5f), twig, twig * (0.75f + 0.6f * wide), green * (0.8f + 0.45f * Random(seed)));
		}
		if (blooms && !Rough && Random(seed) < 0.6f)
		{
			const vec3 p = stem.back().xyz();
			for (int k = 0; k < 5; k++)
			{
				const float b = k * 1.2566f + a;
				const vec3 away = x * std::cos(b) + y * std::sin(b);
				Leaf(p, Unit(away + up * 0.45f), Unit(up - away * 0.4f), leaf * 0.55f, 0.75f, false, petal * (0.85f + 0.3f * Random(seed)), size * 0.03f, 1.0f);
			}
		}
	}
}

void NaturalPlants::Tree(const vec3& foot, const vec3& lean, float tall, const Skin& bark, uint32_t& seed)
{
	struct Limb { vec3 From, Way; float Length, Radius; int Depth; };
	const size_t start = Vertices.size();
	const float light = Look.y, thick = tall * (0.026f + 0.01f * Random(seed));
	const vec3 wood(0.17f, 0.125f, 0.08f), green = mix(vec3(0.13f, 0.225f, 0.066f), vec3(0.22f, 0.255f, 0.075f), Random(seed)) * (0.9f + 0.3f * Random(seed));
	const vec4 across(0.76f, 0.97f, 0.76f, 0.97f);

	// Trunk: sways as it goes up, never straight
	const float bole = tall * (0.36f + 0.14f * Random(seed));
	std::vector<vec4> trunk;
	vec3 p = foot - Up * (tall * 0.03f), way = Unit(Up + lean * 0.45f);
	for (int k = 0; k <= 6; k++)
	{
		trunk.push_back(vec4(p, thick * (1.0f - 0.42f * k / 6.0f)));
		p += way * (bole / 6.0f);
		way = Unit(way + Scatter(seed) * 0.32f + Up * 0.12f);
	}
	Trunk(trunk, bark, across, vec4(0.97f, 0.97f - bole / 420.0f, 0.0f, 0.0f), thick * 0.13f, Rough == 3 ? 6 : Rough == 2 ? 10 : 20, Rough == 3 ? 6 : Rough == 2 ? 18 : 48);

	const vec3 heart = foot + lean * (tall * 0.12f) + Up * (tall * 0.70f);
	std::vector<Limb> limbs;
	const float turn = Random(seed) * 6.28f;
	const int mains = 5 + (int)(3 * Random(seed));
	for (int i = 0; i < mains; i++)
	{
		const float a = turn + i * 2.4f, t = i == 0 ? 1.0f : 0.62f + 0.38f * Random(seed), rise = i == 0 ? 1.6f : 0.45f + 0.6f * Random(seed);
		const int k = std::min((int)(t * 6.0f), 5);
		limbs.push_back({ mix(trunk[k].xyz(), trunk[k + 1].xyz(), t * 6.0f - k), Unit(vec3(std::cos(a), std::sin(a), rise)), tall * (0.30f + 0.10f * Random(seed)), thick * 0.42f, Rough == 3 ? 1 : 2 });
	}
	for (int i = 0; i < 5 && Rough < 2; i++) // roots
	{
		const float a = turn + i * 1.2566f + 0.5f * Random(seed), reach = thick * (4.0f + 3.0f * Random(seed));
		const vec3 out(std::cos(a), std::sin(a), 0.0f);
		std::vector<vec4> root;
		for (int k = 0; k <= 5; k++)
		{
			const float t = k / 5.0f;
			root.push_back(vec4(foot + out * (thick * 0.6f + reach * t) + Up * (thick * (1.1f * (1.0f - t) * (1.0f - t) - 0.35f * t)) + Scatter(seed) * (thick * 0.3f * t), thick * (0.42f - 0.3f * t)));
		}
		Trunk(root, bark, across, vec4(0.6f, 0.3f, 0.0f, 0.0f), thick * 0.05f, 8, 12);
	}

	auto leaves = [&](const vec3& middle, float size)
	{
		const int count = Rough == 3 ? 2 : Rough == 2 ? 3 : 4 + (int)(2 * Random(seed));
		for (int i = 0; i < count; i++)
		{
			vec3 d = Scatter(seed) * 0.9f;
			if (dot(d, d) > 1.0f)
				d = Unit(d) * Random(seed);
			d.z *= 0.6f;
			const vec3 q = middle + d * size;
			vec3 from = (q - heart) * (1.0f / (tall * 0.42f));
			from.z *= 1.3f;
			const float open = clamp(0.3f + 0.55f * dot(from, from) + 0.22f * from.z + 0.2f * d.z, 0.2f, 1.0f);
			const vec3 out = Unit(d + Unit(from) * 0.4f + Scatter(seed) * 0.6f);
			const vec3 face = Unit(Up * 0.7f + out * 0.6f + Scatter(seed) * 0.6f), turned = Unit(cross(face, Scatter(seed) + vec3(0.01f, 0.0f, 0.0f)));
			const float wide = size * (1.15f + 0.45f * Random(seed));
			Look.x = -10.0f - open;
			Spray(Tuft, q - turned * (wide * 0.5f), turned, face, wide, wide, green * (0.78f + 0.5f * Random(seed)));
		}
	};
	const float tuft = (tall * 0.062f + 9.0f) * (Rough == 3 ? 1.7f : 1.0f);
	while (!limbs.empty())
	{
		const Limb limb = limbs.back();
		limbs.pop_back();
		std::vector<vec4> path;
		std::vector<vec3> joints;
		vec3 q = limb.From, to = limb.Way;
		for (int k = 0; k <= 5; k++)
		{
			if (limb.Depth > 1 || k % 5 == 0 || k == 3 || (limb.Depth && k == 1)) path.push_back(vec4(q, limb.Radius * (1.0f - 0.6f * k / 5.0f)));
			joints.push_back(q);
			q += to * (limb.Length / 5.0f);
			to = Unit(to + Scatter(seed) * 0.42f + Up * 0.07f);
		}
		Look = vec2(-10.7f, light);
		if (limb.Radius > 2.6f && Rough < 2)
			Trunk(path, bark, across, vec4(0.9f, 0.9f - limb.Length / 420.0f, 0.0f, 0.0f), limb.Radius * 0.1f, 10, 18);
		else if (Rough < 2 || (Rough == 2 && limb.Depth > 1))
			Tube(path, limb.Depth > 1 ? 4 : 3, wood, 1.0f);
		if (limb.Depth > 0)
		{
			const int kids = 3 + (int)(2 * Random(seed));
			for (int i = 0; i < kids; i++)
			{
				const float t = 0.38f + 0.62f * (i + 0.5f * Random(seed)) / kids + (i == kids - 1 ? 0.15f : 0.0f), at = std::min(t, 1.0f) * 5.0f;
				const int k = std::min((int)at, 4);
				const vec3 along = Unit(joints[k + 1] - joints[k]), side = Unit(cross(along, Up)) * (i % 2 ? 1.0f : -1.0f);
				limbs.push_back({ mix(joints[k], joints[k + 1], at - k), Unit(along + side * (0.75f + 0.3f * Random(seed)) + Scatter(seed) * 0.35f), limb.Length * (0.5f + 0.18f * Random(seed)), limb.Radius * 0.48f, limb.Depth - 1 });
			}
		}
		if (limb.Depth < 2)
			for (float t : { 0.55f, 1.0f })
				if (limb.Depth == 0 || t == 1.0f)
					leaves(joints[(int)(t * 5.0f)] + Scatter(seed) * (tuft * 0.3f), tuft * (0.85f + 0.4f * Random(seed)));
	}
	Look.y = light;
	for (size_t i = start; i < Vertices.size(); i++)
		if (Vertices[i].UV.x > -5.0f) // the bark: the skin of the map is that of a bleached one
			Vertices[i].Color = vec4(Vertices[i].Color.xyz() * vec3(0.58f, 0.60f, 0.64f), Vertices[i].Color.w);
}

void NaturalPlants::Reeds(const vec3& foot, float size, uint32_t& seed)
{
	const vec3 green = vec3(0.13f, 0.17f, 0.055f) * (0.85f + 0.3f * Random(seed));
	const float light = Look.y;
	const int count = (int)((20 + 16 * Random(seed)) / Larger[Rough]);
	for (int i = 0; i < count; i++)
	{
		const float a = i * 2.4f + Random(seed), far = size * 0.38f * std::sqrt((i + 0.5f) / count), tall = size * (0.6f + 0.6f * Random(seed)), b = Random(seed) * 6.28f, lean = tall * (0.08f + 0.35f * Random(seed));
		const vec3 root = foot + vec3(std::cos(a), std::sin(a), 0.0f) * far, over(std::cos(b), std::sin(b), 0.0f), side(-over.y, over.x, 0.0f);
		if (i % 7 == 0) // a cattail
		{
			Look = vec2(-10.9f, light);
			Tube({ vec4(root, 0.6f), vec4(root + over * (lean * 0.1f) + Up * (tall * 0.6f), 0.5f), vec4(root + over * (lean * 0.2f) + Up * tall, 0.4f) }, 4, green, 1.5f);
			const vec3 top = root + over * (lean * 0.2f) + Up * tall;
			Tube({ vec4(top, 0.5f), vec4(top + Up * 1.0f, 1.9f), vec4(top + Up * 11.0f, 2.0f), vec4(top + Up * 12.5f, 0.4f) }, 7, vec3(0.16f, 0.085f, 0.04f), 0.0f);
			continue;
		}
		const uint32_t first = (uint32_t)Vertices.size();
		const vec3 color = green * (0.75f + 0.5f * Random(seed));
		const int parts = 5;
		for (int k = 0; k <= parts; k++)
		{
			const float t = (float)k / parts, wide = size * 0.017f * Larger[Rough] * (1.0f - t * t * 0.95f);
			const vec3 p = root + over * (lean * t * t) + Up * (tall * (t - 0.18f * t * t * lean / tall)), n = Unit(Up * (0.3f + t) - over * (1.0f - t));
			for (float s : { -1.0f, 1.0f })
				Add(p + side * (wide * s), Unit(n + side * (s * 0.4f)), vec4(mix(color, vec3(0.20f, 0.17f, 0.07f), 0.5f * t * t), 4.0f * t * t), vec2(-10.35f - 0.65f * t, light));
		}
		for (uint32_t k = 0; k < (uint32_t)parts; k++)
		{
			const uint32_t c = first + k * 2;
			Indices.insert(Indices.end(), { c, c + 1, c + 2, c + 1, c + 3, c + 2 });
		}
		Simple.insert(Simple.end(), { first, first + 1, first + 6, first + 1, first + 7, first + 6, first + 6, first + 7, first + 11 });
	}
	Look.y = light;
}

void NaturalPlants::Lilies(const vec3& middle, float size, uint32_t& seed)
{
	const vec3 green(0.085f, 0.16f, 0.05f);
	const int count = 7 + (int)(8 * Random(seed));
	std::vector<vec3> pads;
	for (int i = 0; i < count; i++)
	{
		const float a = i * 2.4f + Random(seed), far = size * std::sqrt((i + 0.3f * Random(seed)) / count), r = 7.0f + 10.0f * Random(seed), notch = Random(seed) * 6.28f;
		const vec3 p = middle + vec3(std::cos(a), std::sin(a), 0.0f) * far;
		if (std::any_of(pads.begin(), pads.end(), [&](const vec3& q) { return length(vec3(q.x - p.x, q.y - p.y, 0.0f)) < q.z + r; }))
			continue;
		pads.push_back(vec3(p.x, p.y, r));
		const uint32_t first = (uint32_t)Vertices.size();
		const vec3 color = green * (0.75f + 0.6f * Random(seed));
		const vec2 uv(-11.0f, Look.y);
		Add(p, Up, vec4(color * 1.2f, 0.0f), uv);
		const int sides = 14;
		for (int k = 0; k <= sides; k++)
		{
			const float b = notch + 0.22f + (6.2831853f - 0.44f) * k / sides;
			const vec3 out(std::cos(b), std::sin(b), 0.0f);
			Add(p + out * r + Up * (0.5f + 0.5f * std::sin(b * 3.0f)), Unit(Up - out * 0.25f), vec4(k % 2 ? color : color * 0.86f, 0.0f), uv);
			if (k > 0)
			{
				Indices.insert(Indices.end(), { first, first + k, first + k + 1 });
				if (k % 2 == 0)
					Simple.insert(Simple.end(), { first, first + k - 1, first + k + 1 });
			}
		}
		if (Random(seed) < 0.22f) // in bloom
			for (int k = 0; k < 16; k++)
			{
				const float b = k * 2.4f, rise = k / 16.0f;
				const vec3 out(std::cos(b), std::sin(b), 0.0f);
				Leaf(p + Up * 1.5f, Unit(out * (1.0f - 0.7f * rise) + Up * (0.35f + rise)), Unit(Up - out * 0.5f), 6.5f - 1.5f * rise, 0.5f, false, mix(vec3(0.62f, 0.42f, 0.5f), vec3(0.7f, 0.66f, 0.5f), rise), 0.0f, 1.0f);
			}
	}
}

// Long ribbons that stand up in the water and give way to it
void NaturalPlants::Weed(const vec3& foot, const vec3& up, float size, uint32_t& seed)
{
	const float light = Look.y, kind = Random(seed);
	const vec3 green = (kind < 0.45f ? vec3(0.13f, 0.17f, 0.065f) : kind < 0.8f ? vec3(0.20f, 0.18f, 0.07f) : vec3(0.23f, 0.125f, 0.085f)) * (0.8f + 0.4f * Random(seed));
	const int count = (size < 40.0f ? 7 : 9) + (int)(7 * Random(seed)), parts = size < 40.0f ? 4 : 7;
	for (int i = 0; i < count; i++)
	{
		const float a = i * 2.4f + Random(seed), far = (4.0f + size * 0.16f) * std::sqrt((i + 0.5f) / count), tall = size * (0.25f + 0.95f * Random(seed)), wide = 0.8f + 0.012f * tall + 1.0f * Random(seed), b = Random(seed) * 6.28f, phase = Random(seed) * 6.28f;
		const vec3 x = Unit(cross(up, vec3(0.31f, 0.95f, 0.02f))), y = cross(up, x), root = foot + (x * std::cos(a) + y * std::sin(a)) * far - up * 2.0f, over = x * std::cos(b) + y * std::sin(b);
		const vec3 color = green * (0.7f + 0.6f * Random(seed));
		const uint32_t first = (uint32_t)Vertices.size();
		for (int k = 0; k <= parts; k++)
		{
			const float t = (float)k / parts, turn = b + 1.6f * t * std::sin(phase);
			const vec3 side = x * -std::sin(turn) + y * std::cos(turn), way = mix(up, Up, std::sqrt(t));
			const vec3 p = root + way * (tall * t) + over * (tall * (0.24f * t * t + 0.07f * std::sin(phase + 5.0f * t) * t));
			for (float s : { -1.0f, 1.0f })
				Add(p + side * (wide * s * (0.55f + 0.45f * std::sin(3.14159f * std::min(t * 1.1f + 0.1f, 1.0f))) * (t < 1.0f ? 1.0f : 0.25f)), Unit(cross(side, way) + side * (s * 0.35f)), vec4(mix(color * 0.55f, color * 1.25f, t), tall * 0.11f * t * t), vec2(-10.3f - 0.7f * t, light));
		}
		for (uint32_t k = 0; k < (uint32_t)parts; k++)
		{
			const uint32_t c = first + k * 2;
			Indices.insert(Indices.end(), { c, c + 1, c + 2, c + 1, c + 3, c + 2 });
		}
		const uint32_t half = first + (uint32_t)(parts / 2) * 2, top = first + (uint32_t)parts * 2;
		Simple.insert(Simple.end(), { first, first + 1, half, first + 1, half + 1, half, half, half + 1, top });
	}
}

// A school of small fish that goes round and round; the shader moves them: Position = the middle of its round, Normal = where on the body, UV = how wide the round is, and where on it
void NaturalPlants::Fish(const vec3& middle, float round, uint32_t& seed)
{
	const vec3 back = mix(vec3(0.05f, 0.09f, 0.08f), vec3(0.16f, 0.10f, 0.04f), Random(seed)), belly = mix(vec3(0.42f, 0.46f, 0.44f), vec3(0.5f, 0.36f, 0.16f), Random(seed));
	const int count = 14 + (int)(18 * Random(seed));
	const float start = Random(seed) * 6.28f, large = 0.6f + 0.6f * Random(seed);
	for (int i = 0; i < count; i++)
	{
		const vec3 off = Scatter(seed), center = middle + vec3(0.0f, 0.0f, off.z * 45.0f);
		const vec2 path(round * (1.0f + 0.28f * off.x), start + 0.55f * off.y);
		const float size = large * (0.75f + 0.5f * Random(seed));
		auto put = [&](float x, float y, float z) { return Add(center, vec3(x, y, z) * (size / 32.0f), vec4(mix(back, belly, clamp(0.5f - z * 0.28f, 0.0f, 1.0f)), size), path); };
		static const float body[5][3] = { { 9.0f, 0.25f, 0.3f }, { 5.5f, 1.3f, 2.3f }, { 1.0f, 1.6f, 3.0f }, { -4.5f, 0.8f, 1.6f }, { -8.0f, 0.2f, 0.6f } }; // along, half as wide, half as tall
		const uint32_t first = (uint32_t)Vertices.size();
		for (const float* ring : body)
		{
			put(ring[0], 0.0f, ring[2]);
			put(ring[0], ring[1], 0.0f);
			put(ring[0], 0.0f, -ring[2]);
			put(ring[0], -ring[1], 0.0f);
		}
		const uint32_t tail = put(-7.5f, 0.0f, 0.0f), fin = put(1.5f, 0.0f, 2.6f);
		put(-13.0f, 0.0f, 3.4f); put(-11.0f, 0.0f, 0.0f); put(-13.0f, 0.0f, -3.4f); put(-2.5f, 0.0f, 5.0f); put(-4.0f, 0.0f, 1.8f);
		for (std::vector<uint32_t>* to : { &Indices, &Simple })
		{
			for (uint32_t r = 0; r < 4; r++)
				for (uint32_t k = 0; k < 4; k++)
				{
					const uint32_t a = first + r * 4 + k, b = first + r * 4 + (k + 1) % 4;
					to->insert(to->end(), { a, b, a + 4, b, b + 4, a + 4 });
				}
			to->insert(to->end(), { tail, tail + 2, tail + 3, tail, tail + 3, tail + 4, fin, fin + 4, fin + 5 });
		}
	}
}

// A boulder or a pebble: rounded by water, with a few flat sides
void NaturalPlants::Stone(const vec3& middle, const vec3& size, uint32_t& seed)
{
	const float large = std::max(size.x, size.y), turn = Random(seed) * 6.28f, tone = 0.75f + 0.45f * Random(seed);
	const int rows = large < 7.0f ? 4 : large < 22.0f ? 8 : 14, sides = rows * 2;
	const vec3 from(Random(seed) * 90.0f, Random(seed) * 90.0f, Random(seed) * 90.0f), x(std::cos(turn), std::sin(turn), 0.0f), y(-x.y, x.x, 0.0f);
	std::vector<vec4> cuts;
	for (int i = 0; i < 9; i++)
		cuts.push_back(vec4(Unit(Scatter(seed)), 0.72f + 0.2f * Random(seed)));
	auto at = [&](float down, float a)
	{
		const vec3 d(std::sin(down) * std::cos(a), std::sin(down) * std::sin(a), std::cos(down));
		float r = 1.0f + 0.16f * NaturalRock::Noise(d * 1.4f + from) + 0.05f * NaturalRock::Noise(d * 4.5f + from);
		for (const vec4& cut : cuts)
			r = std::min(r, cut.w / std::max(dot(d, cut.xyz()), 0.05f) + 0.03f);
		return middle + x * (d.x * r * size.x) + y * (d.y * r * size.y) + Up * (d.z * r * size.z);
	};
	const vec2 uv(Random(seed), Random(seed));
	const float s = 1.0f / 110.0f;
	const uint32_t first = (uint32_t)Vertices.size();
	for (int i = 0; i <= rows; i++)
		for (int k = 0; k <= sides; k++)
		{
			const float down = 0.02f + 3.1f * i / rows, a = 6.2831853f * k / sides, there = 1.0f - std::abs(2.0f * k / sides - 1.0f);
			const vec3 p = at(down, a), n = Unit(cross(at(down + 0.08f, a) - at(down - 0.08f, a), at(down, a + 0.08f) - at(down, a - 0.08f)));
			Add(p, dot(n, p - middle) < 0.0f ? n * -1.0f : n, vec4(vec3(tone) * (0.7f + 0.3f * Ramp(2.4f, 1.2f, down)), 0.0f), uv + vec2(there * 3.14f * large * s, down * (size.z + large) * 0.5f * s));
		}
	Lattice(first, rows, sides, 2, 2);
}

// Another one of the plants of the map, turned and of another size
void NaturalPlants::Copy(const NaturalPlants& models, const Plant& model, const vec3& foot, float size, uint32_t& seed)
{
	vec3 lo(1e30f), hi(-1e30f);
	const auto begin = models.Vertices.begin() + model.FirstVertex, end = begin + model.VertexCount;
	for (auto v = begin; v != end; ++v)
		for (int k = 0; k < 3; k++) { lo[k] = std::min(lo[k], v->Position[k]); hi[k] = std::max(hi[k], v->Position[k]); }
	vec3 root(0.0f); // the middle of what touches the ground
	float count = 0.0f;
	for (auto v = begin; v != end; ++v)
		if (v->Position.z < lo.z + (hi.z - lo.z) * 0.06f) { root += v->Position; count += 1.0f; }
	root = root * (1.0f / count);
	root.z = lo.z + (hi.z - lo.z) * 0.03f;
	const float a = Random(seed) * 6.28f, c = std::cos(a), s = std::sin(a), tall = 0.9f + 0.2f * Random(seed);
	const uint32_t first = (uint32_t)Vertices.size();
	const vec3 tint = vec3(0.9f + 0.15f * Random(seed), 0.9f + 0.15f * Random(seed), 0.9f);
	for (auto v = begin; v != end; ++v)
	{
		const vec3 d = (v->Position - root) * size;
		Add(foot + vec3(d.x * c - d.y * s, d.x * s + d.y * c, d.z * tall), Unit(vec3(v->Normal.x * c - v->Normal.y * s, v->Normal.x * s + v->Normal.y * c, v->Normal.z)), vec4(v->Color.xyz() * tint, v->Color.w * size), v->UV);
		Vertices.back().Card = v->Card;
	}
	for (uint32_t i = 0; i < model.Count; i++)
		Indices.push_back(models.Indices[model.First + i] - model.FirstVertex + first);
	for (uint32_t i = 0; i < model.SimpleCount; i++)
		Simple.push_back(models.Simple[model.FirstSimple + i] - model.FirstVertex + first);
}

void NaturalPlants::Settle(const Seed& seed, const Ground& ground, const NaturalPlants& models)
{
	Rough = seed.Rough;
	uint32_t chance = seed.Chance;
	const Spot& at = seed.Where;
	const vec3 leaf = mix(vec3(0.14f, 0.25f, 0.072f), vec3(0.235f, 0.265f, 0.08f), Random(chance)) * (0.8f + 0.4f * Random(chance));
	const vec3 up = Unit(mix(at.Normal, Up, 0.6f));
	switch (seed.Kind)
	{
	case Seed::Creeper: return Creep(ground, at, Unit(Up - at.Normal * at.Normal.z + Scatter(chance) * 0.5f), seed.Size, leaf, chance, 0);
	case Seed::Vine: return Hang(ground, at, seed.Size, leaf, chance);
	case Seed::Fern: return Fern(at.Place, up, seed.Size, chance);
	case Seed::Bush: return Bush(at.Place - up * 2.0f, up, seed.Size, chance);
	case Seed::Tree: return Tree(at.Place, seed.Out, seed.Size, Skin(seed.Model->Texture), chance);
	case Seed::Reeds: return Reeds(at.Place - Up * 2.0f, seed.Size, chance);
	case Seed::Lilies: return Lilies(at.Place, seed.Size, chance);
	case Seed::Copy: return Copy(models, *seed.Model, at.Place, seed.Size, chance);
	case Seed::Weed: return Weed(at.Place, at.Normal, seed.Size, chance);
	case Seed::Fish: return Fish(at.Place, seed.Size, chance);
	case Seed::Stone: return Stone(at.Place + Up * (seed.Size * 0.12f), vec3(1.0f, 0.65f + 0.3f * Random(chance), 0.45f + 0.35f * Random(chance)) * seed.Size, chance);
	case Seed::Log:
	{
		const float turn = Random(chance) * 6.28f, thick = seed.Size * (0.045f + 0.02f * Random(chance));
		const vec3 way(std::cos(turn), std::sin(turn), 0.0f), side(-way.y, way.x, 0.0f);
		std::vector<vec4> path;
		for (int k = 0; k <= 5; k++) // follows the ground, half sunk in it
		{
			const float t = k / 5.0f;
			const Spot s = ground.At(at.Flat + way * (seed.Size * (t - 0.5f)), Up);
			const vec3 p = (s.Found ? s.Place : at.Place + way * (seed.Size * (t - 0.5f))) + side * (seed.Size * 0.07f * std::sin(t * 4.0f + turn));
			path.push_back(vec4(p + Up * (thick * (0.55f + 0.3f * std::sin(t * 7.0f))), thick * (1.0f - 0.45f * t)));
		}
		const size_t start = Vertices.size();
		Trunk(path, Skin(seed.Skin), vec4(0.76f, 0.97f, 0.76f, 0.97f), vec4(0.97f, 0.97f - seed.Size / 420.0f, 0.0f, 0.0f), thick * 0.14f, 14, 36);
		for (size_t i = start; i < Vertices.size(); i++) // soaked, and mossy on top
			Vertices[i].Color = vec4(mix(vec3(0.27f, 0.25f, 0.21f), vec3(0.24f, 0.33f, 0.15f), Ramp(0.1f, 0.8f, Vertices[i].Normal.z)), 0.0f);
		return;
	}
	case Seed::Made: return seed.Make(*this, chance);
	}
}

// The triangles of what people made, to find out what sticks through them
struct NaturalPlants::Solid
{
	static constexpr float Cell = 64.0f;
	std::unordered_map<uint64_t, std::vector<std::array<vec3, 3>>> Cells;

	void Add(const NaturalPlants& made)
	{
		for (size_t t = 0; t + 2 < made.Simple.size(); t += 3)
		{
			const vec3 a = made.Vertices[made.Simple[t]].Position, b = made.Vertices[made.Simple[t + 1]].Position, c = made.Vertices[made.Simple[t + 2]].Position, ab = b - a, ac = c - a;
			const int steps = (int)(std::max(std::max(length(ab), length(ac)), length(c - b)) / (Cell * 0.7f)) + 1;
			uint64_t last = ~0ull;
			for (int i = 0; i <= steps; i++)
				for (int k = 0; k <= steps - i; k++)
				{
					const uint64_t key = KeyOf(a + ab * ((float)i / steps) + ac * ((float)k / steps), Cell);
					if (key != last)
						Cells[key].push_back({ a, ab, ac });
					last = key;
				}
		}
	}
	bool Between(const vec3& p, const vec3& q) const // ponytail: looks only where the two ends are; leaves are shorter than a cell
	{
		const uint64_t keys[2] = { KeyOf(p, Cell), KeyOf(q, Cell) };
		for (int e = 0; e < (keys[0] == keys[1] ? 1 : 2); e++)
			if (auto it = Cells.find(keys[e]); it != Cells.end())
				for (const auto& [a, ab, ac] : it->second)
				{
					const vec3 way = q - p, h = cross(way, ac), s = p - a;
					const float d = dot(ab, h);
					if (std::abs(d) < 1e-6f) continue;
					const float u = dot(s, h) / d;
					if (u < 0.0f || u > 1.0f) continue;
					const vec3 g = cross(s, ab);
					const float v = dot(way, g) / d, t = dot(ac, g) / d;
					if (v >= 0.0f && u + v <= 1.0f && t > 0.0f && t < 1.0f) return true;
				}
		return false;
	}
};

// Whether a plant just made, from that index on, grows through a wall or a thing
bool NaturalPlants::Through(const TerrainRefine& terrain, const Solid& solid, const NaturalPlants& made, size_t from, size_t to)
{
	const size_t count = (to - from) / 3, step = std::max(count / 500, (size_t)1);
	int tried = 0, hits = 0;
	for (size_t t = 0; t < count; t += step)
	{
		const uint32_t* c = &made.Simple[from + t * 3];
		const vec3 p = made.Vertices[c[0]].Position, q = made.Vertices[c[1]].Position;
		const float far = length(q - p);
		if (far < 1.0f)
			continue;
		tried++;
		TerrainRefine::Hit hit;
		auto building = [&](const vec3& a, const vec3& b)
		{
			if (!terrain.Trace(a, (b - a) * (1.0f / far), far, hit))
				return false;
			auto material = terrain.SurfaceMaterial.find(hit.Node->Surf);
			return (material == terrain.SurfaceMaterial.end() || material->second < 0) && !terrain.Plants.Gone.count(hit.Node->Surf);
		};
		hits += solid.Between(p, q) || building(p, q) || building(q, p);
	}
	return hits > std::max(tried / 50, 1);
}

void NaturalPlants::Overgrow(const TerrainRefine& terrain)
{
	Ground ground(terrain);
	if (ground.Rock.empty())
		return;

	// Where the player can be, and the ways the creatures of the map take
	std::vector<vec3> eyes, stops;
	auto look = [&](const vec3& p) { if (std::none_of(eyes.begin(), eyes.end(), [&](const vec3& e) { return length(e - p) < 330.0f; })) eyes.push_back(p); };
	for (const auto& actor : Map.Actors)
	{
		if (actor->IsA("NavigationPoint"))
			stops.push_back(actor->Location);
		if (actor->IsA("NavigationPoint") || actor->IsA("Inventory") || actor->IsA("Decoration"))
			look(actor->Location + Up * 30.0f);
		if (actor->IsA("Mover"))
		{
			const BBox& box = actor->BrushBox;
			ground.Doors.push_back(vec4(box.center(), length(box.extents()) + 40.0f));
		}
	}
	for (size_t i = 0; i < stops.size(); i++)
	{
		ground.Ways.push_back({ stops[i], stops[i] });
		for (size_t j = 0; j < i; j++)
			if (length(stops[i] - stops[j]) < 700.0f && std::abs(stops[i].z - stops[j].z) < 200.0f && terrain.Sees(stops[i], stops[j]))
				ground.Ways.push_back({ stops[j], stops[i] });
	}
	Eyes = eyes;
	std::vector<Seed> seeds;
	NaturalPlants models[4]; // of the plants of the map, as rough as the rest
	const Plant *palm[4] = {}, *bark = nullptr, *weed = nullptr, *rocky = nullptr;
	Plant boulder; // only its texture counts
	for (const TerrainRefine::Material& material : terrain.MaterialList)
		if (!rocky || material.Texture->Name == "Wrcka1x")
		{
			boulder.Texture = material.Texture;
			rocky = &boulder;
		}
	std::vector<const Plant*> undergrowth[4];
	{
		std::map<std::string, std::pair<uint32_t, UActor*>> kinds; // the first of each
		for (const auto& it : Plants)
			if (!kinds.count(it.second.Name) || kinds[it.second.Name].first > it.second.First)
				kinds[it.second.Name] = { it.second.First, const_cast<UActor*>(it.first) };
		for (int rough = 0; rough < 4; rough++)
			for (const auto& kind : kinds)
			{
				NaturalPlants& to = models[rough];
				to.Rough = rough;
				Plant plant = Plants.at(kind.second.second);
				plant.First = (uint32_t)to.Indices.size();
				plant.FirstSimple = (uint32_t)to.Simple.size();
				plant.FirstVertex = (uint32_t)to.Vertices.size();
				to.Grow(kind.second.second, plant.Texture);
				plant.Count = (uint32_t)to.Indices.size() - plant.First;
				plant.SimpleCount = (uint32_t)to.Simple.size() - plant.FirstSimple;
				plant.VertexCount = (uint32_t)to.Vertices.size() - plant.FirstVertex;
				const Plant* made = &(to.Plants[kind.second.second] = plant);
				if (kind.first == "Tree5M") palm[rough] = made;
				else if (kind.first == "Tree7M") bark = made;
				else if (kind.first == "SeaWeedM") weed = rough == 1 ? made : weed;
				else undergrowth[rough].push_back(made);
			}
	}
	for (const std::vector<vec3>& lake : terrain.Water.GetLakes())
	{
		vec3 lo(1e30f), hi(-1e30f);
		for (const vec3& p : lake)
			for (int k = 0; k < 3; k++) { lo[k] = std::min(lo[k], p[k]); hi[k] = std::max(hi[k], p[k]); }
		for (float x = std::ceil(lo.x / 150.0f) * 150.0f; x < hi.x; x += 150.0f)
			for (float y = std::ceil(lo.y / 150.0f) * 150.0f; y < hi.y; y += 150.0f)
			{
				const vec3 p(x, y, lo.z + 2.6f);
				if (terrain.Water.DepthOf(p - Up * 4.0f) <= 0.0f)
					continue;
				look(p + Up * 40.0f);
				for (float down : { 130.0f, 380.0f }) // one can swim, too
					if (terrain.Sees(p - Up * 10.0f, p - Up * (down + 40.0f)))
						look(p - Up * down);
				uint32_t chance = (uint32_t)((int)x * 73856093 ^ (int)y * 19349663) | 1u;
				vec3 out;
				bool building;
				if (Random(chance) > 0.55f || Ground::Lush(p) < 0.35f || ground.Beside(p, out, building) > 230.0f || !ground.Clear(p, 60.0f)
					|| std::any_of(terrain.Water.Feet.begin(), terrain.Water.Feet.end(), [&](const NaturalWater::Foot& foot) { return length(foot.Place - p) < foot.Width + 700.0f; }))
					continue;
				Spot spot;
				spot.Flat = spot.Place = p;
				spot.Normal = Up;
				seeds.push_back({ Seed::Lilies, spot, out, 45.0f + 45.0f * Random(chance), chance, 0 });
			}
		for (float x = std::ceil(lo.x / 700.0f) * 700.0f; x < hi.x; x += 700.0f)
			for (float y = std::ceil(lo.y / 700.0f) * 700.0f; y < hi.y; y += 700.0f)
			{
				uint32_t chance = (uint32_t)((int)x * 83492791 ^ (int)y * 73856093) | 1u;
				Spot spot;
				spot.Flat = spot.Place = vec3(x, y, lo.z - 90.0f - 230.0f * Random(chance));
				spot.Normal = Up;
				const float round = 110.0f + 130.0f * Random(chance);
				bool open = terrain.Water.DepthOf(spot.Flat) > 0.0f && Random(chance) < 0.6f;
				for (int k = 0; k < 8 && open; k++)
					open = terrain.Sees(spot.Flat, spot.Flat + vec3(std::cos(k * 0.785f), std::sin(k * 0.785f), 0.0f) * (round * 1.45f + 25.0f));
				if (open)
					seeds.push_back({ Seed::Fish, spot, vec3(0.0f), round, chance, 0 });
			}
	}

	// Only what can be seen is worth growing
	struct Region { std::vector<Ground::Face> Faces; float Near = 1e30f; }; // how near one can get to it, and see it
	std::unordered_map<uint64_t, Region> byPlace;
	auto middleOf = [&](const Ground::Face& face) { const auto& s = ground.Rock[face.Source]; const uint32_t* c = &s.Indices[face.First]; return (s.Flat[c[0]] + s.Flat[c[1]] + s.Flat[c[2]]) * (1.0f / 3.0f); };
	for (uint32_t s = 0; s < ground.Rock.size(); s++)
		for (uint32_t t = 0; t + 2 < ground.Rock[s].Indices.size(); t += 3)
			byPlace[KeyOf(middleOf({ s, t }), SeenCell)].Faces.push_back({ s, t });
	std::vector<std::pair<uint64_t, Region*>> regions;
	for (auto& it : byPlace)
		regions.push_back({ it.first, &it.second });
	std::sort(regions.begin(), regions.end());
	ParallelFor((int)regions.size(), [&](int i)
	{
		Region& region = *regions[i].second;
		std::vector<vec3> places;
		for (size_t k = 0; k < 5; k++)
		{
			const Ground::Face& face = region.Faces[k * (region.Faces.size() - 1) / 4];
			const vec3 n = ground.Rock[face.Source].Normal[ground.Rock[face.Source].Indices[face.First]];
			places.push_back(middleOf(face) + n * 25.0f + Up * (n.z > 0.7f ? 180.0f : 0.0f));
		}
		std::vector<std::pair<float, const vec3*>> order;
		for (const vec3& eye : eyes)
			order.push_back({ length(eye - places[2]), &eye });
		std::sort(order.begin(), order.end());
		for (const auto& eye : order)
			if (std::any_of(places.begin(), places.end(), [&](const vec3& p) { return terrain.Sees(*eye.second, p); }))
			{
				region.Near = std::max(eye.first - 350.0f, 0.0f); // one can stand between those places too
				break;
			}
	});
	size_t seen = 0;
	for (auto& it : regions)
		if (it.second->Near < 1e30f)
		{
			seen++;
			for (const Ground::Face& face : it.second->Faces)
				ground.Cells[KeyOf(middleOf(face), FaceCell)].push_back(face);
		}

	Settle(terrain, ground, seeds); // first: nothing else grows where people live
	Wreck(terrain, ground, seeds);
	Works(terrain, ground, seeds);

	std::vector<std::vector<Seed>> found(regions.size());
	ParallelFor((int)regions.size(), [&](int r)
	{
		const float near = regions[r].second->Near;
		if (near == 1e30f)
			return;
		const int rough = near < RoughFrom[0] ? 0 : near < RoughFrom[1] ? 1 : near < RoughFrom[2] ? 2 : 3;
		for (const Ground::Face& face : regions[r].second->Faces)
		{
			const auto& s = ground.Rock[face.Source];
			const uint32_t* c = &s.Indices[face.First];
			const vec3 middle = middleOf(face);
			const float area = length(cross(s.Flat[c[1]] - s.Flat[c[0]], s.Flat[c[2]] - s.Flat[c[0]])) * 0.5f;
			uint32_t chance = ((uint32_t)(int)(middle.x * 4.0f) * 73856093u ^ (uint32_t)(int)(middle.y * 4.0f) * 19349663u ^ (uint32_t)(int)(middle.z * 4.0f) * 83492791u) | 1u;
			for (int k = 0; k < 3; k++) Random(chance);
			const float lush = Ground::Lush(middle);
			auto comes = [&](float room) { return Random(chance) < area / (room * room); }; // one for so much ground
			auto spot = [&]
			{
				float a = Random(chance), b = Random(chance);
				if (a + b > 1.0f) { a = 1.0f - a; b = 1.0f - b; }
				const float w[3] = { 1.0f - a - b, a, b };
				return Ground::Of(s, c, w);
			};
			auto add = [&](auto kind, const Spot& at, const vec3& out, float size, const Plant* model = nullptr) { found[r].push_back({ kind, at, out, size, chance ^ 0x5bd1e995u, rough, model, {}, model ? model->Texture : nullptr }); };
			const float up = s.Normal[c[0]].z;
			const float depth = terrain.Water.DepthOf(middle);
			if (depth > 25.0f) // the bed of the lakes and their banks
			{
				const float thick = std::max(Ramp(0.0f, 0.5f, NaturalRock::Noise(middle * (1.0f / 380.0f) + vec3(4.0f, 9.0f, 2.0f)) + 0.4f * NaturalRock::Noise(middle * (1.0f / 120.0f))), 0.2f);
				if (up > 0.6f)
				{
					const float stony = std::max(Ramp(-0.1f, 0.5f, NaturalRock::Noise(middle * (1.0f / 460.0f) + vec3(14.0f, 1.0f, 6.0f))), 0.2f);
					if (comes(50.0f / thick)) add(Seed::Weed, spot(), Up, 34.0f + 150.0f * Random(chance) * (0.3f + 0.7f * thick));
					if (weed && comes(330.0f))
					{
						add(Seed::Copy, spot(), Up, 0.5f + 0.7f * Random(chance), weed);
						found[r].back().Rough = 1; // the models its own is one of
					}
					if (comes(85.0f / stony)) add(Seed::Stone, spot(), Up, 5.0f + 50.0f * std::pow(Random(chance), 3.5f), rocky);
					if (bark && comes(1100.0f)) add(Seed::Log, spot(), Up, 190.0f + 240.0f * Random(chance), bark);
				}
				else if (up > -0.3f && comes(75.0f / thick))
					add(Seed::Weed, spot(), Up, 13.0f + 34.0f * Random(chance));
				continue;
			}

			if (up < 0.6f && up > -0.35f) // a wall
			{
				if (lush > 0.02f && comes((rough == 3 ? 240.0f : 125.0f) / lush))
				{
					const Spot at = spot();
					if (ground.Clear(at.Flat, 0.0f))
						add(Seed::Creeper, at, at.Normal, (220.0f + 460.0f * Random(chance)) * (0.5f + 0.5f * lush));
				}
				const float strands = Ramp(0.1f, 0.45f, NaturalRock::Noise(middle * (1.0f / 420.0f) + vec3(19.0f, 2.0f, 6.0f)));
				if (strands > 0.0f && rough < 3 && comes((rough == 2 ? 230.0f : 150.0f) / strands))
				{
					const Spot at = spot();
					if (at.High > 0.5f && ground.Clear(at.Flat - Up * 150.0f, 60.0f))
						for (int k = 0; k < 4; k++) // a curtain of them
						{
							const float along = (Random(chance) - 0.5f) * 130.0f;
							const Spot beside = k ? ground.At(at.Flat + Unit(cross(at.Normal, Up)) * along, at.Normal) : at;
							if (beside.Found && beside.High > 0.5f)
								add(Seed::Vine, beside, beside.Normal, 110.0f + 800.0f * Random(chance) * Random(chance));
						}
				}
				if (up > 0.2f && lush > 0.55f && comes(rough == 3 ? 380.0f : 170.0f)) // a sloping place on the cliff
				{
					const Spot at = spot();
					if (Random(chance) < 0.6f && rough < 3) add(Seed::Fern, at, at.Normal, 26.0f + 24.0f * Random(chance));
					else add(Seed::Bush, at, at.Normal, 24.0f + 26.0f * Random(chance));
				}
				if (bark && up > -0.1f && comes((rough == 3 ? 700.0f : 420.0f) / std::max(lush, 0.05f))) // a small tree that found a crack
				{
					const Spot at = spot();
					if (at.High > 0.8f && ground.Clear(at.Flat, 150.0f))
						add(Seed::Tree, at, Unit(vec3(at.Normal.x, at.Normal.y, 0.2f)) * 1.5f, 120.0f + 130.0f * Random(chance), bark);
				}
				continue;
			}
			if (up <= 0.6f)
				continue;

			// The ground: beside walls first, a few in the open, reeds where it meets the water
			if (comes(46.0f) )
			{
				const Spot at = spot();
				const float under = terrain.Water.DepthOf(at.Place - Up * 14.0f);
				if (under > 0.0f && under < 32.0f)
				{
					if (Random(chance) < 0.75f && ground.Clear(at.Flat, 60.0f))
						add(Seed::Reeds, at, vec3(0.0f), 48.0f + 40.0f * Random(chance));
					continue;
				}
			}
			const float sparse = rough == 3 ? 2.2f : rough == 2 ? 1.25f : 1.0f;
			const bool ferny = rough < 3 && comes(72.0f * sparse), bushy = comes(115.0f * sparse), leafy = !undergrowth[rough].empty() && comes(250.0f * sparse), tall = bark && comes(340.0f * sparse), palmy = palm[rough] && comes(480.0f * sparse);
			if (!ferny && !bushy && !leafy && !tall && !palmy)
				continue;
			const Spot at = spot();
			if (terrain.Water.DepthOf(at.Place - Up * 6.0f) > 0.0f)
				continue;
			vec3 out;
			bool building;
			const float wall = ground.Beside(at.Flat, out, building), patch = Ramp(0.32f, 0.6f, NaturalRock::Noise(at.Flat * (1.0f / 290.0f) + vec3(11.0f, 5.0f, 2.0f)) + 0.35f * NaturalRock::Noise(at.Flat * (1.0f / 95.0f)));
			if ((building && wall < 60.0f) || ground.Indoors(at.Flat))
				continue;
			const float beside = 1.0f - Ramp(35.0f, 150.0f, wall), thick = std::max(beside * beside * (0.12f + 0.6f * lush), 0.6f * patch);
			if ((tall || palmy) && ground.Clear(at.Flat, 150.0f) && wall > 45.0f && (rough > 1 || wall < 235.0f)) // where one walks they keep to the walls, out of the view
			{
				int level = 0; // not on top of a boulder
				for (int k = 0; k < 4; k++)
				{
					TerrainRefine::Hit hit;
					level += terrain.Trace(at.Flat + vec3(k < 2 ? 80.0f : 0.0f, k < 2 ? 0.0f : 80.0f, 0.0f) * (k % 2 ? 1.0f : -1.0f) + Up * 90.0f, Up * -1.0f, 150.0f, hit);
				}
				if (level >= (rough > 1 ? 2 : 3) && Random(chance) < (rough > 1 ? 0.15f + 0.85f * thick : 0.55f))
				{
					if (tall) add(Seed::Tree, at, out * 0.5f, 330.0f + 330.0f * Random(chance), bark);
					else add(Seed::Copy, at, out, 0.7f + 0.6f * Random(chance), palm[rough]);
					continue;
				}
			}
			if (!ground.Clear(at.Flat, 48.0f) || Random(chance) > thick)
				continue;
			if (ferny) add(Seed::Fern, at, out, 30.0f + 34.0f * Random(chance));
			else if (bushy) add(Seed::Bush, at, out, 30.0f + 42.0f * Random(chance));
			else if (leafy) add(Seed::Copy, at, out, 0.7f + 0.6f * Random(chance), undergrowth[rough][(chance >> 9) % undergrowth[rough].size()]);
		}
	});
	for (auto& list : found)
		seeds.insert(seeds.end(), list.begin(), list.end());

	for (const Seed& seed : seeds)
		if (seed.Kind == Seed::Stone && seed.Size > 20.0f)
			Boles.push_back({ seed.Where.Place - Up * 10.0f, seed.Size * 0.72f, seed.Size * 0.6f + 10.0f, -1, true });

	// Trees keep some distance from each other
	std::vector<vec4> trees;
	std::vector<Seed> kept;
	for (const Seed& seed : seeds)
	{
		const bool isPalm = seed.Kind == Seed::Copy && seed.Model == palm[seed.Rough];
		if (seed.Kind == Seed::Tree || isPalm)
		{
			const float room = isPalm ? 150.0f : seed.Size * 0.42f;
			if (std::any_of(trees.begin(), trees.end(), [&](const vec4& t) { return length(t.xyz() - seed.Where.Flat) < t.w + room; }))
				continue;
			trees.push_back(vec4(seed.Where.Flat, room));
			if (seed.Where.Normal.z > 0.6f && seed.Rough < 2)
			{
				Boles.push_back({ seed.Where.Place, isPalm ? 11.0f * seed.Size : seed.Size * 0.034f, isPalm ? 200.0f : seed.Size * 0.4f, -1, true });
				Crowns.push_back(seed.Where.Place + Up * (isPalm ? 155.0f * seed.Size : seed.Size * 0.8f));
			}
		}
		kept.push_back(seed);
	}

	// Neighbours are drawn together
	struct Group { uint64_t Place; const UTexture* Skin; Clump::Way Moves; bool Indoors, Casts; int Thing; bool Near, Coarse; auto operator<=>(const Group&) const = default; };
	std::map<Group, std::vector<const Seed*>> groups;
	size_t kinds[4][13] = {};
	for (const Seed& seed : kept)
	{
		kinds[seed.Rough][seed.Kind]++;
		const Clump::Way moves = seed.Kind == Seed::Fish ? Clump::School : seed.Kind != Seed::Lilies && terrain.Water.DepthOf(seed.Where.Flat) > 25.0f ? Clump::InWater : Clump::InWind;
		const bool coarse = seed.Rough > 1;
		groups[{ seed.Thing < 0 ? KeyOf(seed.Where.Flat, coarse ? ClumpCell * 3.0f : seed.Kind == Seed::Made ? ClumpCell : ClumpCell * 1.4f) : 0, seed.Skin, moves, seed.Indoors, seed.Casts, seed.Thing, seed.Near, coarse }].push_back(&seed);
	}
	struct Work { const std::vector<const Seed*>* Seeds; UTexture* Texture; NaturalPlants Made; Clump Result; std::vector<Part> Parts; };
	std::vector<Work> works;
	for (const auto& it : groups)
	{
		works.push_back({ &it.second, const_cast<UTexture*>(it.first.Skin), {}, {} });
		works.back().Result.Moves = it.first.Moves;
		works.back().Result.Thing = it.first.Thing;
		works.back().Result.Near = it.first.Near;
		works.back().Result.Made = std::any_of(it.second.begin(), it.second.end(), [](const Seed* seed) { return seed->Kind == Seed::Made; });
		if (!it.first.Near && it.first.Thing < 0) works.back().Result.Place = it.first.Place | 1;
		works.back().Result.Coarse = it.first.Coarse;
	}
	std::atomic<int> dropped{ 0 };
	Solid solid; // of what people made, for the plants to keep out of
	auto fill = [&](int i)
	{
		Work& work = works[i];
		vec3 light(0.0f);
		for (const Seed* seed : *work.Seeds)
		{
			const Spot& at = seed->Where;
			const bool large = seed->Kind == Seed::Tree || seed->Kind == Seed::Copy || seed->Kind == Seed::Made;
			const vec3 from = at.Flat + at.Normal * (large ? 60.0f : 25.0f), here = terrain.Gather(from, large ? nullptr : &at.Normal);
			light += here * (1.0f / work.Seeds->size());
			work.Made.Look = vec2(-10.8f, here.x * 0.3f + here.y * 0.6f + here.z * 0.1f);
			if (work.Result.Anchors.size() < 14 && (work.Seeds->size() < 14 || (seed->Chance >> 7) % work.Seeds->size() < 14))
				work.Result.Anchors.push_back(from);
			if (large && seed->Size > 100.0f)
				work.Result.Anchors.push_back(at.Flat + Up * (seed->Size * 0.75f));
			const size_t vertices = work.Made.Vertices.size(), whole = work.Made.Indices.size(), simple = work.Made.Simple.size(), loose = work.Made.Loose.size();
			work.Made.Settle(*seed, ground, models[seed->Rough]);
			if ((seed->Kind == Seed::Fern || seed->Kind == Seed::Bush || seed->Kind == Seed::Tree || seed->Kind == Seed::Copy) && Through(terrain, solid, work.Made, simple, work.Made.Simple.size()))
			{
				work.Made.Vertices.resize(vertices);
				work.Made.Indices.resize(whole);
				work.Made.Simple.resize(simple);
				work.Made.Loose.resize(loose);
				dropped++;
			}
			work.Result.Shades |= seed->Casts && seed->Kind != Seed::Creeper && seed->Kind != Seed::Vine && seed->Kind != Seed::Lilies && seed->Kind != Seed::Weed && seed->Kind != Seed::Fish;
		}
		if (work.Result.Anchors.empty())
			work.Result.Anchors.push_back(work.Seeds->front()->Where.Flat + work.Seeds->front()->Where.Normal * 25.0f);
		work.Result.Ambient = light;
		const float mean = std::max(light.x * 0.3f + light.y * 0.6f + light.z * 0.1f, 0.0001f);
		work.Result.Box = BBox(vec3(1e30f), vec3(-1e30f));
		for (Vertex& v : work.Made.Vertices)
		{
			work.Result.Metal |= v.Color.w < 0.0f;
			if (v.Color.w < -2.5f) // the hull of the ship
				v.Color.y /= mean;
			else if (v.UV.x < -9.5f)
				v.UV.y /= mean;
			const float reach = work.Result.Moves == Clump::School ? v.UV.x * 1.2f + 20.0f : work.Result.Moves == Clump::InWater ? 6.0f + v.Color.w : 6.0f;
			for (int k = 0; k < 3; k++)
			{
				work.Result.Box.min[k] = std::min(work.Result.Box.min[k], v.Position[k] - reach);
				work.Result.Box.max[k] = std::max(work.Result.Box.max[k], v.Position[k] + reach);
			}
		}

		work.Result.Room = work.Result.Box;
		if (work.Result.Thing >= 0)
		{
			const Thing& thing = Things[work.Result.Thing];
			work.Parts = work.Made.Shatter(thing.Of, ground, *work.Seeds->front());
			for (Part& part : work.Parts)
				if (thing.Hole >= 0) part.Rooted = !Holes[thing.Hole].Holds(part.Middle, 1.0f) || std::max(part.Half.x, std::max(part.Half.y, part.Half.z)) > 30.0f;
			if (thing.Hole >= 0) work.Result.Shades = false; // until then there is only the wall
			work.Result.Room = BBox(work.Result.Box.min - vec3(260.0f), work.Result.Box.max + vec3(260.0f));
		}

		// The leaves go last and in no order, so that any part of them is as good as another
		std::vector<uint32_t> &simple = work.Made.Simple, &loose = work.Made.Loose, sorted;
		size_t next = 0;
		for (uint32_t i : loose)
		{
			sorted.insert(sorted.end(), simple.begin() + next, simple.begin() + i);
			next = i + 6;
		}
		sorted.insert(sorted.end(), simple.begin() + next, simple.end());
		work.Result.Solid = (uint32_t)sorted.size();
		uint32_t chance = 77;
		for (size_t i = loose.size(); i > 1; i--)
			std::swap(loose[i - 1], loose[std::min((size_t)(Random(chance) * i), i - 1)]);
		for (uint32_t i : loose)
			sorted.insert(sorted.end(), simple.begin() + i, simple.begin() + i + 6);
		simple.swap(sorted);
	};
	std::vector<int> made, grown;
	for (size_t i = 0; i < works.size(); i++)
		(std::any_of(works[i].Seeds->begin(), works[i].Seeds->end(), [](const Seed* seed) { return seed->Kind == Seed::Made; }) ? made : grown).push_back((int)i);
	ParallelFor((int)made.size(), [&](int i) { fill(made[i]); });
	for (int i : made)
		solid.Add(works[i].Made);
	ParallelFor((int)grown.size(), [&](int i) { fill(grown[i]); });
	for (Work& work : works)
	{
		if (work.Made.Indices.empty())
			continue;
		const uint32_t first = (uint32_t)Vertices.size();
		work.Result.Texture = work.Texture;
		int k = 0;
		for (auto lists : { std::make_pair(&work.Made.Indices, &Indices), std::make_pair(&work.Made.Simple, &Simple) })
		{
			work.Result.First[k] = (uint32_t)lists.second->size();
			work.Result.Count[k++] = work.Result.Thing >= 0 && Things[work.Result.Thing].Hole >= 0 ? 0 : (uint32_t)lists.first->size();
			for (uint32_t i : *lists.first)
				lists.second->push_back(first + i);
		}
		Vertices.insert(Vertices.end(), work.Made.Vertices.begin(), work.Made.Vertices.end());

		if (work.Result.Thing >= 0)
		{
			Thing& thing = Things[work.Result.Thing];
			if (thing.Hole >= 0) work.Result.Solid = 0; // nothing to see of it yet
			const BBox& box = work.Result.Box;
			for (int k = 0; k < 3; k++)
			{
				thing.Box.min[k] = thing.Clumps.empty() ? box.min[k] : std::min(thing.Box.min[k], box.min[k]);
				thing.Box.max[k] = thing.Clumps.empty() ? box.max[k] : std::max(thing.Box.max[k], box.max[k]);
			}
			thing.Clumps.push_back((int)Clumps.size());
			work.Result.FirstBroken = (uint32_t)Indices.size();
			for (Part& part : work.Parts)
			{
				part.First = (uint32_t)Vertices.size();
				for (Vertex v : part.Corners)
				{
					v.Position = part.Middle + part.Axis[0] * v.Position.x + part.Axis[1] * v.Position.y + part.Axis[2] * v.Position.z;
					v.Normal = part.Axis[0] * v.Normal.x + part.Axis[1] * v.Normal.y + part.Axis[2] * v.Normal.z;
					Vertices.push_back(v);
				}
				for (uint32_t i : part.Triangles)
					Indices.push_back(part.First + i);
				thing.Parts.push_back(std::move(part));
			}
			work.Result.BrokenCount = (uint32_t)Indices.size() - work.Result.FirstBroken;
		}

		Clumps.push_back(std::move(work.Result));
		work.Made = {};
	}
	const size_t shut = std::count_if(ground.Ways.begin(), ground.Ways.end(), [&](const auto& way) // should be none: a check on what is placed by hand
	{
		return std::any_of(Boles.begin(), Boles.end(), [&](const Bole& bole)
		{
			const vec2 along = (way.second - way.first).xy(), to = (bole.Foot - way.first).xy();
			const float t = clamp(dot(to, along) / std::max(dot(along, along), 0.01f), 0.0f, 1.0f), z = mix(way.first.z, way.second.z, t);
			return length(to - along * t) < bole.Radius + 17.0f && bole.Foot.z < z + 39.0f && bole.Foot.z + bole.Tall > z - 14.0f;
		}) || std::any_of(Blocks.begin(), Blocks.end(), [&](const Block& block)
		{
			const vec3 x(std::cos(block.Turn), std::sin(block.Turn), 0.0f), y(-x.y, x.x, 0.0f);
			for (float t = 0.0f; t <= 1.0f; t += 0.02f)
			{
				const vec3 d = mix(way.first, way.second, t) - block.Middle;
				if (std::abs(dot(d, x)) < block.Half.x + 17.0f && std::abs(dot(d, y)) < block.Half.y + 17.0f && d.z > -block.Half.z - 39.0f && d.z < block.Half.z + 14.0f) return true;
			}
			return false;
		});
	});
	fprintf(stderr, "Level: %zu eyes, %zu of %zu regions seen; %zu things one cannot walk through, in %zu of %zu ways; %d plants left out that grew through something\n", eyes.size(), seen, regions.size(), Boles.size(), shut, ground.Ways.size(), dropped.load());
	for (int rough = 0; rough < 4; rough++)
		fprintf(stderr, "Level: detail %d: %zu creepers, %zu vines, %zu ferns, %zu bushes, %zu trees, %zu reeds, %zu lilies, %zu copies, %zu weeds, %zu schools, %zu stones, %zu logs, %zu made\n", rough, kinds[rough][0], kinds[rough][1], kinds[rough][2], kinds[rough][3], kinds[rough][4], kinds[rough][5], kinds[rough][6], kinds[rough][7], kinds[rough][8], kinds[rough][9], kinds[rough][10], kinds[rough][11], kinds[rough][12]);
}
