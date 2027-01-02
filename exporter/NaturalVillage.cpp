#include "NaturalCraft.h"

// The two houses of the map become two homesteads, each with its own trade: below, those who till the ground (tiles, garden, well, granary);
// above, those who live off the wood (thatch, log shed, hides, and a hut that burnt when the others came). All of it is made here, out of the
// textures of the map or plain colours. Where: by hand, away from the ways that creatures walk.

struct LanternPost { float X, Y, Z, Turn; };
static const LanternPost Lanterns[] = { { 2210.0f, -12545.0f, -5758.0f, 0.6f }, { 1395.0f, -12240.0f, -5758.0f, 2.4f }, { 1720.0f, -13035.0f, -5758.0f, 3.6f }, { 2010.0f, -11860.0f, -5758.0f, 2.2f }, { 6395.0f, -7985.0f, -1246.0f, 0.4f }, { 5690.0f, -8612.0f, -1246.0f, 1.2f } };

// In the huts: hung from the roof, and before the fire of the kiln
static const vec3 HutLamps[] = { vec3(1560.0f, -13120.0f, -5661.0f), vec3(1548.0f, -13129.0f, -5738.0f), vec3(2030.0f, -13250.0f, -5661.0f), vec3(5560.0f, -8560.0f, -1149.0f), vec3(2230.0f, -11680.0f, -5590.0f), vec3(5900.0f, -8870.0f, -1079.0f) };

std::vector<vec4> NaturalPlants::LanternLights()
{
	std::vector<vec4> places;
	for (const LanternPost& post : Lanterns)
		places.push_back(vec4(post.X + 22.0f * std::cos(post.Turn), post.Y + 22.0f * std::sin(post.Turn), post.Z + 87.0f, 560.0f));
	for (const vec3& candle : Candles)
		places.push_back(vec4(candle, 210.0f));
	for (const vec3& lamp : HutLamps)
		places.push_back(vec4(lamp, 230.0f));
	return places;
}

void NaturalPlants::Chest(Site& site, const vec3& foot, const vec3& x, float w, float d, float h, const vec3& tint, UTexture* wood)
{
	const vec3 y = cross(Up, x), lock = foot + y * (d + 1.2f) + Up * (h - 3.0f);
	const int before = site.Thing, body = site.Thing = Breaks(Thing::Wood, 45.0f);
	for (float e : { -0.5f, 0.5f }) Boles.push_back({ foot + x * (e * w) - Up * 10.0f, d + 1.0f, h + 15.0f, body });
	site.Make(foot + Up * (h * 0.5f), wood, Up, true, [=](Craft& c)
	{
		for (int i = 0; i < 3; i++)
			for (float e : { -1.0f, 1.0f })
			{
				c.Beam(foot - x * w + y * (d * e) + Up * (h * (i + 0.5f) / 3.0f), foot + x * w + y * (d * e) + Up * (h * (i + 0.5f) / 3.0f), y * e, h / 3.0f - 0.2f, 1.8f, tint * c.R(0.85f, 1.1f));
				c.Beam(foot + x * (e * w) - y * d + Up * (h * (i + 0.5f) / 3.0f), foot + x * (e * w) + y * d + Up * (h * (i + 0.5f) / 3.0f), x * e, h / 3.0f - 0.2f, 1.8f, tint * c.R(0.85f, 1.1f));
			}
		c.Beam(foot - x * w + Up * 1.5f, foot + x * w + Up * 1.5f, Up, d * 2.0f, 1.0f, tint * 0.6f);
		for (float b : { -0.62f, 0.62f }) c.Beam(foot + x * (b * w) + y * (d + 1.2f) + Up * 0.5f, foot + x * (b * w) + y * (d + 1.2f) + Up * (h - 0.2f), y, 3.6f, 0.5f, vec3(0.16f));
		c.Frame(lock, x * -1.0f, Up, 2.6f, 3.0f, 0.9f, { vec2(0.0f, -0.4f), vec2(0.0f, 0.6f), vec2(-0.5f, 0.9f), vec2(-2.5f, 0.9f) }, vec3(0.20f, 0.14f, 0.06f), 0.0f, 2);
		c.Fold(6, 10, [=](float s, float t) { return foot + x * ((2.0f * t - 1.0f) * (w - 1.0f)) + y * ((1.0f - 2.0f * s) * (d - 1.0f)) + Up * (h * 0.32f + 1.2f * NaturalRock::Noise(vec3(s * 3.0f, t * 6.0f, w))); }, [&](float, float) { return c.Bare(0.35f); }, [](float, float t) { return t < 0.4f ? vec3(0.34f, 0.10f, 0.07f) : vec3(0.36f, 0.30f, 0.20f); }); // cloth, folded in it
	});
	site.Thing = Breaks(Thing::Wood, 45.0f);
	Hinges.push_back({ site.Thing, body, foot - y * (d + 1.2f) + Up * (h + 0.3f), x, 1.85f });
	site.Make(foot + Up * (h + 3.0f), wood, Up, true, [=](Craft& c)
	{
		const float rise = d * 0.5f;
		for (float q : { 0.0f, 0.4f }) // the lid; then its bands
			for (float band : { -0.62f, 0.62f })
			{
				if (q == 0.0f && band > 0.0f) continue;
				const float from = q == 0.0f ? -w - 1.2f : band * w - 1.8f, to = q == 0.0f ? w + 1.2f : band * w + 1.8f;
				c.Fold(10, 1, [=](float s, float t) { const float a = 3.14159f * s; return foot + x * mix(to, from, t) + y * (-(d + 1.6f + q) * std::cos(a)) + Up * (h + 0.3f + (rise + q) * std::sin(a)); }, [&](float s, float t) { return q > 0.0f ? c.Bare(0.8f) : vec2(0.27f + 0.21f * s, t * 0.55f); }, [=](float, float) { return q > 0.0f ? Iron * 1.6f : tint * 1.05f; }, 1);
			}
		for (float e : { -1.0f, 1.0f }) // its ends
		{
			const uint32_t first = c.To.Add(foot + x * (e * (w + 1.1f)) + Up * (h + 0.3f), x * e, vec4(tint * 0.8f, 0.0f), vec2(0.35f, 0.1f));
			for (int i = 0; i <= 10; i++) { const float a = 0.314159f * i; c.To.Add(foot + x * (e * (w + 1.1f)) - y * ((d + 1.6f) * std::cos(a)) + Up * (h + 0.3f + rise * std::sin(a)), x * e, vec4(tint * 0.8f, 0.0f), vec2(0.27f + 0.016f * i, 0.1f + 0.05f * std::sin(a))); if (i) c.Both({ first, first + (uint32_t)i, first + (uint32_t)i + 1 }); }
		}
	});
	site.Thing = before;
}
// As steep as a ladder, but with treads: the engine lets one walk up those. low = where it stands, high = the edge one steps onto
void NaturalPlants::Stairs(Site& site, const vec3& low, const vec3& high, float half, const vec3& tint, UTexture* wood, bool indoors)
{
	const vec3 way = high - low, ahead = Unit(vec3(way.x, way.y, 0.0f)), side(-ahead.y, ahead.x, 0.0f);
	const int steps = (int)std::ceil(way.z / 19.0f);
	for (int i = 1; i < steps; i++)
		Blocks.push_back({ mix(low, high, (float)i / steps) - Up * 1.0f, vec3(5.5f, half, 1.0f), std::atan2(ahead.y, ahead.x), site.Thing });
	site.Make(mix(low, high, 0.5f), wood, Up, indoors, [=](Craft& c)
	{
		for (int i = 1; i < steps; i++)
		{
			const vec3 p = mix(low, high, (float)i / steps) - Up * 1.0f;
			c.Beam(p - side * half, p + side * half, Up, 10.5f, 2.0f, tint * c.R(0.9f, 1.2f));
		}
		for (float s : { -1.0f, 1.0f })
			c.Beam(low + side * (s * (half + 1.0f)) - Up * 5.0f, high + side * (s * (half + 1.0f)) - Up * 1.0f, side * s, 8.5f, 2.2f, tint * 0.85f);
	});
}
void NaturalPlants::Rail(Site& site, const vec3& a, const vec3& b, const vec3& tint, UTexture* wood, bool indoors)
{
	const vec3 along = b - a;
	Blocks.push_back({ mix(a, b, 0.5f) + Up * 17.0f, vec3(length(along) * 0.5f, 1.5f, 17.0f), std::atan2(along.y, along.x), site.Thing });
	site.Make(mix(a, b, 0.5f) + Up * 17.0f, wood, Up, indoors, [=](Craft& c)
	{
		const int posts = std::max((int)std::round(length(along) / 46.0f), 1);
		for (int i = 0; i <= posts; i++) c.Pole(mix(a, b, (float)i / posts) - Up * 4.0f, mix(a, b, (float)i / posts) + Up * 37.0f, 2.0f, 1.7f, tint);
		for (float h : { 17.0f, 34.0f }) c.Pole(a + Up * h, b + Up * (h + c.R(-1.0f, 1.0f)), 1.5f, 1.3f, tint, 0.01f);
	});
}

void NaturalPlants::Settle(const TerrainRefine& terrain, Ground& ground, std::vector<Seed>& seeds)
{
	std::unordered_map<std::string, UTexture*> skins;
	const UModel* model = terrain.Model;
	for (const BspSurface& surface : model->Surfaces)
		if (surface.Material)
			skins[surface.Material->Name] = surface.Material;
	UTexture *wood = skins["Rotwood2"], *stones = skins["MBRKWL1A"], *mud = skins["Dirt2"], *tiles = skins["Rustroof"], *cloth = skins["Gclth2d"], *rock = skins["Wrcka1x"];
	if (!wood || !stones || !mud || !tiles || !cloth || !rock)
		return; // another map by that name

	Site site = { seeds, 90210 };
	Weaken(terrain, site);
	uint32_t& chance = site.Chance;
	auto make = [&](const vec3& at, UTexture* skin, const vec3& n, bool indoors, std::function<void(Craft&)> how) { site.Make(at, skin, n, indoors, std::move(how)); };
	auto floor = [&](float x, float y, float z) { const Spot s = ground.At(vec3(x, y, z), Up); return s.Found ? s.Place : vec3(x, y, z); };
	auto keep = [&](const vec3& at, float room, float solid = 0.0f, float tall = 0.0f) // nothing grows there; solid = and one cannot walk through it
	{
		ground.Doors.push_back(vec4(at, room));
		if (solid > 0.0f)
			Boles.push_back({ at - Up * 20.0f, solid, tall + 20.0f, site.Thing });
	};

	// ---- things that stand by themselves
	auto ring = [&](const vec3& foot, float r, float tall, float door) // posts so close that nobody gets between them, but for the doorway
	{
		const float room = (Craft::DoorHalf + 8.0f) / r;
		const int count = (int)std::ceil((6.2831853f - 2.0f * room) * r / 17.0f);
		for (int i = 0; i <= count; i++)
		{
			const float a = door + mix(room, 6.2831853f - room, (float)i / count);
			Boles.push_back({ foot + vec3(std::cos(a), std::sin(a), 0.0f) * r - Up * 10.0f, 8.0f, tall + 10.0f, -1 });
		}
	};
	auto leaf = [&](const vec3& foot, const vec3& out, float tall, const vec3& tint) // of a door: opens outwards, and shut it is in the way
	{
		const vec3 side(-out.y, out.x, 0.0f);
		site.Thing = Breaks(Thing::Wood, 60.0f);
		Hinges.push_back({ site.Thing, -1, foot + side * Craft::DoorHalf + out * 1.2f, Up, 1.9f });
		for (float d : { -16.0f, 0.0f, 16.0f }) Boles.push_back({ foot + side * d, 9.0f, tall, site.Thing });
		make(foot + out * 8.0f + Up * 40.0f, wood, Up, false, [=](Craft& c) { c.DoorLeaf(foot, out, tall, tint); });
		seeds.back().Casts = false; // it will not stay where it is
		site.Thing = -1;
	};
	auto lantern = [&](const vec3& light, float top) // one of HutLamps
	{
		site.Make(light, nullptr, Up, true, [=](Craft& c) { const vec3 at = light + Up * 18.5f; c.Lantern(at); c.Turn({ vec4(at, 0.4f), vec4(vec3(at.x, at.y, top), 0.4f) }, 4, Plain, Hemp); });
		seeds.back().Casts = false; // the light is inside it
	};
	auto hut = [&](float x, float y, float z, float r, int kind, float door, int trade) // 0 = stone, 1 = mud between timbers, 2 = burnt down
	{
		const vec3 foot = floor(x, y, z), out(std::cos(door), std::sin(door), 0.0f);
		const float tall = 128.0f, eaves = tall - 24.0f, tip = tall + r * 1.12f, in = r - 13.0f, high = 92.0f, under = tip - (tip - eaves) * in / (r + 34.0f);
		const Craft::Shell shell = { door, (Craft::DoorHalf + 2.0f) / r, high + 4.0f, vec2(1.0f / 128.0f), 1.0f }, plaster = { shell.Door, shell.Gap, shell.Lintel, vec2(1.0f / 190.0f), 1.0f };
		auto P = [=](float a, float q, float h) { return foot + vec3(std::cos(door + a), std::sin(door + a), 0.0f) * q + Up * h; }; // from the doorway around
		keep(foot, r + 45.0f);
		Rooms.push_back(vec4(foot, r + 4.0f));
		ring(foot, r - 5.0f, kind == 2 ? 60.0f : tip, door);
		const bool burnt = kind == 2;
		fprintf(stderr, "Level: hut at %.0f %.0f stands at %.1f\n", x, y, foot.z);

		// Its floor: earth, trodden hard
		auto heights = std::make_shared<std::vector<vec3>>();
		for (int i = 0; i <= 8; i++)
			for (int k = 0; k <= 32; k++) { const float q = (in + 8.0f) * i / 8.0f, a = k * 0.1963495f; const vec3 p = foot + vec3(std::cos(a) * q, std::sin(a) * q, 0.0f); heights->push_back(floor(p.x, p.y, p.z)); }
		site.Near = !burnt;
		site.Make(foot + Up * 10.0f, mud, Up, true, [=](Craft& c)
		{
			const uint32_t first = (uint32_t)c.To.Vertices.size();
			for (const vec3& p : *heights) c.To.Add(p + Up * (1.3f + 0.5f * NaturalRock::Noise(p * 0.05f)), Up, vec4((burnt ? vec3(0.45f, 0.42f, 0.4f) : vec3(0.85f, 0.82f, 0.76f)) * (0.9f + 0.2f * NaturalRock::Noise(p * 0.03f)), 0.0f), vec2(p.x, p.y) * (1.0f / 150.0f));
			c.To.Lattice(first, 8, 32, 2, 2);
		});
		site.Near = false;
		auto at = [=](const vec3& p) { return floor(p.x, p.y, p.z) + Up * 1.5f; };

		if (burnt)
		{
			const std::function<float(float)> broken = [=](float a) { const float n = 0.5f + 0.5f * NaturalRock::Noise(vec3(std::cos(a) * 1.9f, std::sin(a) * 1.9f, 4.0f)) + 0.12f * NaturalRock::Noise(vec3(a * 9.0f, 1.0f, 2.0f)); return 22.0f + 92.0f * n * Ramp(0.10f, 0.55f, std::abs(std::remainder(a - door, 6.2831853f))); };
			make(foot, stones, Up, false, [=](Craft& c) { c.HutShell(foot, r, broken, in, 0.0f, shell, vec3(1.5f, 1.42f, 1.3f), vec3(1.2f, 1.14f, 1.04f), true); });
			make(foot, wood, Up, false, [=](Craft& c)
			{
				for (int i = 0; i < 11; i++) // what is left of the roof leans on what is left of the walls: one can get in
				{
					const float a = 0.5f + i * 0.53f, up = broken(door + a) - 5.0f, b = a + c.R(-0.5f, 0.5f);
					c.Pole(P(a, in + 3.0f, up), P(b, c.R(in * 0.45f, in * 0.75f), c.R(3.0f, 7.0f)), 4.0f, 2.4f, Charred, 0.04f);
				}
				c.Pole(P(2.2f, in, broken(door + 2.2f)), P(-1.4f, in, broken(door - 1.4f) + 3.0f), 4.6f, 3.6f, Charred, 0.03f); // one is still up
				for (int i = 0; i < 16; i++) { const float a = c.R(0.7f, 5.6f), b = c.R(0.0f, 6.28f); const vec3 p = P(a, c.R(20.0f, in - 10.0f), 2.6f), w = vec3(std::cos(b), std::sin(b), 0.0f) * c.R(6.0f, 20.0f); c.Beam(p - w, p + w + Up * c.R(0.0f, 2.0f), Up, c.R(4.0f, 8.0f), 1.8f, Charred * c.R(0.8f, 1.6f)); }
				const vec3 bed = P(-1.9f, in - 34.0f, 1.0f), u(-std::sin(door - 1.9f), std::cos(door - 1.9f), 0.0f), v(u.y, -u.x, 0.0f); // the frame of a bed
				for (float e : { -1.0f, 1.0f }) { c.Beam(bed + v * (e * 19.0f) - u * 42.0f + Up * 9.0f, bed + v * (e * 19.0f) + u * (e > 0.0f ? 42.0f : 12.0f) + Up * (e > 0.0f ? 9.0f : 3.0f), Up, 4.0f, 3.0f, Charred * 1.3f); c.Pole(bed + v * (e * 19.0f) - u * 42.0f, bed + v * (e * 19.0f) - u * 42.0f + Up * (18.0f + 6.0f * e), 2.2f, 1.6f, Charred); }
				for (int i = 0; i < 5; i++) c.Beam(bed - v * 19.0f + u * (16.0f * i - 38.0f) + Up * 8.0f, bed + v * 19.0f + u * (16.0f * i - 38.0f) + Up * 8.0f, Up, 3.0f, 1.2f, Charred);
				for (float a : { 2.2f, 3.4f, 4.6f }) c.Heap(P(a, in * 0.72f, 0.0f), c.R(16.0f, 26.0f), c.R(5.0f, 9.0f), vec3(0.05f, 0.046f, 0.042f));
			});
			make(P(1.5f, in - 20.0f, 4.0f), mud, Up, false, [=](Craft& c) { c.Pot(P(1.5f, in - 16.0f, 0.5f), 17.0f, Clay * 0.35f, 0); c.Pot(P(1.25f, in - 15.0f, 0.5f), 11.0f, Clay * 0.3f, 1); });
			make(foot + out * (r + 10.0f), rock, Up, false, [=](Craft& c)
			{
				for (int i = 0; i < 26; i++)
				{
					const float a = c.R(0.35f, 5.93f), far = r + c.R(-34.0f, 60.0f) * c.R(), size = c.R(4.0f, 11.0f);
					c.To.Stone(P(a, far, size * 0.25f), vec3(size, size * 0.75f, size * 0.6f), c.Chance);
				}
			});
			Chest(site, at(P(3.05f, in - 18.0f, 0.0f)), vec3(-std::sin(door + 3.05f), std::cos(door + 3.05f), 0.0f) * -1.0f, 17.0f, 9.0f, 15.0f, Charred * 2.4f, wood);
			return;
		}
		const std::function<float(float)> even = [=](float) { return tall; };
		if (kind == 0)
			make(foot, stones, Up, false, [=](Craft& c) { c.HutShell(foot, r, even, in, under, shell, vec3(1.75f, 1.62f, 1.42f), vec3(1.35f, 0.98f, 0.92f), false); });
		else
		{
			make(foot, mud, Up, false, [=](Craft& c) { c.HutShell(foot, r, even, in, under, plaster, vec3(2.15f, 2.45f, 2.6f), vec3(1.7f, 1.75f, 1.65f), false); });
			make(foot, stones, Up, false, [=](Craft& c) { c.HutShell(foot, r + 5.0f, [=](float) { return 24.0f; }, r - 2.0f, 24.0f, shell, vec3(1.7f, 1.6f, 1.45f), vec3(0.0f), false); });
		}
		const vec3 tint = kind ? OldOak : Oak * 0.8f, hang = foot + out * (r - 1.0f) + Up * 1.0f;
		const float a = door + 1.15f;
		const vec3 o(std::cos(a), std::sin(a), 0.0f);
		make(foot, wood, Up, false, [=](Craft& c)
		{
			c.DoorFrame(hang, out, high, tint);
			c.Window(foot + o * (r * 1.02f + 1.0f) + Up * 66.0f, o, Up, tint, true);
			for (int i = 0; i < 16; i++) // rafters
			{
				const float b = i * 0.392699f;
				const vec3 w(std::cos(b), std::sin(b), 0.0f);
				c.Pole(foot + w * (r - 8.0f) + Up * (tall - 6.0f), foot + w * (r + 27.0f) + Up * (eaves - 6.0f), 2.8f, 2.4f, OldOak * 0.8f);
				if (kind && std::abs(std::remainder(b - door, 6.2831853f)) > 0.35f && std::abs(std::remainder(b - a, 6.2831853f)) > 0.25f)
					c.Pole(foot + w * (r * 1.045f + 1.0f) + Up * 18.0f, foot + w * (r * 0.995f + 1.5f) + Up * (tall - 6.0f), 4.4f, 3.8f, OldOak, 0.012f);
			}
		});
		leaf(hang, out, high, tint);
		const vec3 step[2] = { floor(x + out.x * (r + 20.0f), y + out.y * (r + 20.0f), z), floor(x + out.x * (r + 52.0f) - out.y * 6.0f, y + out.y * (r + 52.0f) + out.x * 6.0f, z) };
		make(step[0], rock, Up, false, [=](Craft& c) { for (const vec3& p : step) c.To.Stone(p - Up * 0.6f, vec3(17.0f, 13.0f, 3.0f), c.Chance); });
		const vec3 tone = kind ? OldHay : Hay;
		make(foot + Up * 10.0f, nullptr, Up, false, [=](Craft& c) { c.Cone(foot, r + 34.0f, eaves, tip, tone); });

		// ---- what is in it
		site.Near = true;
		auto within = [&](const vec3& p, UTexture* skin, std::function<void(Craft&)> how) { site.Make(p, skin, Up, true, std::move(how)); };
		auto solid = [&](const vec3& p, float q, float h) { Boles.push_back({ vec3(p.x, p.y, foot.z - 10.0f), q, h + 10.0f, site.Thing }); };
		auto along = [=](float w) { return vec3(-std::sin(door + w), std::cos(door + w), 0.0f); }; // the wall there, to the left of who stands in the middle
		auto inward = [=](float w) { return vec3(-std::cos(door + w), -std::sin(door + w), 0.0f); };
		auto shelf = [&](float w, float half, float h, int things) // a board against the wall, with pots
		{
			const vec3 m = P(w, in - 9.0f, h), u = along(w);
			within(m, wood, [=](Craft& c)
			{
				c.Beam(m - u * half, m + u * half, Up, 11.0f, 1.8f, tint * 1.1f);
				for (float e : { -0.75f, 0.75f }) c.Pole(m + u * (half * e) - inward(w) * 5.0f - Up * 9.0f, m + u * (half * e) + inward(w) * 4.0f - Up * 1.0f, 1.2f, 1.0f, tint);
			});
			Blocks.push_back({ m, vec3(half, 5.5f, 0.9f), door + w + 1.5707963f, -1 });
			for (int i = 0; i < things; i++)
				site.Apart(Breaks(Thing::Clay, 5.0f, true), [&] { const vec3 o = m + u * (half * (1.8f * (i + 0.5f) / things - 0.9f)) + Up * 0.9f; within(o + Up * 4.0f, mud, [=](Craft& c) { c.Pot(o + u * c.R(-1.0f, 1.0f), c.R(6.0f, 11.0f), mix(Clay, vec3(0.28f, 0.26f, 0.2f), c.R()), (int)c.R(0.0f, 3.0f)); }); });
			site.Skip();
		};
		auto sleeper = [&](float w, float q, const vec3& dye) // a bed on the floor, along the wall
		{
			const vec3 m = at(P(w, q, 0.0f)), u = along(w), v = inward(w);
			within(m + Up * 6.0f, cloth, [=](Craft& c)
			{
				c.Cushion(m, u, v, 44.0f, 19.0f, 7.0f, vec3(0.75f, 0.66f, 0.5f));
				c.Cushion(m - u * 33.0f + Up * 5.5f, u, v, 8.0f, 14.0f, 5.0f, vec3(1.1f, 1.0f, 0.85f));
				c.Blanket(m + u * 9.0f + Up * 5.5f, u, v, 32.0f, 18.5f, 5.0f, [=](float, float t) { const float band = t * 7.0f - std::floor(t * 7.0f); return band < 0.3f ? dye : band < 0.42f ? dye * 0.45f : vec3(0.95f, 0.80f, 0.58f); });
			});
		};
		auto seat = [&](const vec3& p) { const vec3 m = at(p); site.Thing = Breaks(Thing::Wood, 45.0f, true); within(m + Up * 8.0f, wood, [=](Craft& c) { c.Log(m - Up * 0.2f, m + Up * 17.0f, 8.0f, tint); }); solid(m, 7.5f, 17.0f); site.Thing = -1; };
		within(foot + Up * (tall + 10.0f), nullptr, [=](Craft& c) { c.HutRoof(foot, r + 34.0f, in, eaves, tip, tone); });
		within(foot + o * in + Up * 66.0f, wood, [=](Craft& c) { c.Window(foot + o * (in - 2.0f) + Up * 66.0f, o * -1.0f, Up, tint, false); for (size_t v = c.To.Vertices.size() - 4; v < c.To.Vertices.size(); v++) c.To.Vertices[v].Color = vec4(0.20f, 0.25f, 0.33f, -2.0f); });
		if (trade == 0) // the potter
		{
			lantern(HutLamps[0], tip - 20.0f);
			const float back = 3.0f;
			const vec3 k = at(P(back, in - 42.0f, 0.0f)), v = inward(back), u = along(back);
			solid(k, 37.0f, 70.0f);
			Fires.push_back(vec4(k + Up * 192.0f, 0.0f));
			Fires.push_back(vec4(k + v * 42.5f + Up * 4.0f, 1.0f));
			within(k + v * 20.0f + Up * 20.0f, mud, [=](Craft& c) // the kiln, and a pipe for its smoke
			{
				c.Turn({ vec4(k - Up * 3.0f, 38.0f), vec4(k + Up * 12.0f, 38.0f), vec4(k + Up * 30.0f, 33.5f), vec4(k + Up * 45.0f, 24.0f), vec4(k + Up * 54.0f, 12.0f), vec4(k + Up * 57.0f, 8.0f), vec4(k + Up * 190.0f, 7.0f) }, 30, vec4(0.0f, 2.0f, 0.0f, 1.0f / 190.0f), vec3(2.3f, 1.75f, 1.3f), 1.6f);
			});
			within(k + v * 42.0f + Up * 18.0f, rock, [=](Craft& c)
			{
				for (int i = 0; i < 9; i++) { const float q = 3.14159f * i / 8.0f, size = c.R(4.0f, 5.2f); c.To.Stone(k + v * 38.5f + u * (13.5f * std::cos(q)) + Up * (7.0f + 14.5f * std::sin(q)), vec3(size, size * 0.9f, size * 0.85f), c.Chance); }
				const vec3 mouth = k + v * 41.0f + Up * 7.0f;
				const uint32_t first = c.To.Add(mouth - Up * 7.0f, v, vec4(0.02f, 0.012f, 0.01f, 0.0f), c.Bare(1.0f));
				for (int i = 0; i <= 12; i++) { const float q = 3.14159f * i / 12.0f; c.To.Add(mouth + u * (12.0f * std::cos(q)) + Up * (13.0f * std::sin(q) - (i == 0 || i == 12 ? 7.0f : 0.0f)), v, vec4(0.03f, 0.014f, 0.01f, 0.0f), c.Bare(1.0f)); if (i) c.Both({ first, first + (uint32_t)i, first + (uint32_t)i + 1 }); }
				c.Metal = 2.0f;
				for (int i = 0; i < 26; i++) c.Ball(k + v * c.R(41.3f, 43.5f) + u * c.R(-10.0f, 10.0f) + Up * (0.8f + c.R() * c.R() * 6.0f), c.R(0.8f, 1.9f), vec3(2.2f, 0.45f, 0.06f) * c.R(0.3f, 1.0f));
				c.Metal = 0.0f;
			});
			const vec3 w = at(P(-1.75f, in - 46.0f, 0.0f)), n = inward(-1.75f);
			solid(w, 13.0f, 32.0f);
			within(w + Up * 16.0f, stones, [=](Craft& c) { c.Turn({ vec4(w + Up * 2.5f, 0.1f), vec4(w + Up * 2.5f, 15.0f), vec4(w + Up * 6.5f, 15.0f), vec4(w + Up * 6.5f, 0.1f) }, 24, vec4(0.0f, 1.0f, 0.0f, 1.0f / 128.0f), vec3(1.5f), 0.2f); });
			within(w + Up * 20.0f, wood, [=](Craft& c) // the wheel, kicked with the foot
			{
				c.Turn({ vec4(w, 1.5f), vec4(w + Up * 29.0f, 1.5f) }, 8, Craft::Plank(0.4f), OldOak);
				c.Turn({ vec4(w + Up * 29.0f, 0.1f), vec4(w + Up * 29.0f, 8.5f), vec4(w + Up * 31.0f, 8.5f), vec4(w + Up * 31.0f, 0.1f) }, 20, vec4(0.0f, 0.24f, 0.0f, 1.0f / 105.0f), OldOak);
				for (float e : { -1.0f, 1.0f }) { const vec3 s = vec3(-n.y, n.x, 0.0f) * (e * 18.0f); c.Pole(w + s - Up * 1.0f, w + s + Up * 27.0f, 1.8f, 1.6f, tint); c.Pole(w + s - n * 26.0f - Up * 1.0f, w + s * 0.8f - n * 26.0f + Up * 22.0f, 1.8f, 1.6f, tint); c.Pole(w + s + Up * 22.0f, w + s * 0.85f - n * 29.0f + Up * 21.0f, 1.5f, 1.4f, tint); }
				c.Beam(w - n * 26.0f - vec3(-n.y, n.x, 0.0f) * 19.0f + Up * 23.0f, w - n * 26.0f + vec3(-n.y, n.x, 0.0f) * 19.0f + Up * 23.0f, Up, 10.0f, 2.2f, tint);
			});
			within(w + Up * 33.0f, nullptr, [=](Craft& c) { const vec3 b = w + Up * 31.0f; c.Turn({ vec4(b, 3.4f), vec4(b + Up * 2.0f, 4.4f), vec4(b + Up * 5.0f, 5.0f), vec4(b + Up * 8.0f, 4.0f), vec4(b + Up * 9.5f, 4.3f), vec4(b + Up * 9.2f, 3.7f), vec4(b + Up * 5.0f, 4.2f), vec4(b + Up * 2.0f, 0.1f) }, 20, Plain, vec3(0.17f, 0.12f, 0.09f), 0.1f); }); // still wet
			shelf(1.95f, 25.0f, 44.0f, 5); shelf(1.95f, 25.0f, 68.0f, 6); shelf(-2.45f, 22.0f, 56.0f, 5);
			const vec3 heap = at(P(-0.95f, in - 20.0f, 0.0f));
			within(heap + Up * 6.0f, mud, [=](Craft& c) { c.Turn({ vec4(heap - Up * 2.0f, 19.0f), vec4(heap + Up * 5.0f, 16.0f), vec4(heap + Up * 11.0f, 9.0f), vec4(heap + Up * 14.0f, 0.5f) }, 20, vec4(0.0f, 1.0f, 0.0f, 1.0f / 150.0f), vec3(1.5f, 1.05f, 0.75f), 4.0f); });
			const vec3 jars = at(P(2.55f, in - 15.0f, 0.0f)), other = jars + along(2.55f) * -16.0f;
			site.Apart(Breaks(Thing::Clay, 8.0f, true), [&] { solid(jars, 9.0f, 24.0f); within(jars + Up * 8.0f, mud, [=](Craft& c) { c.Pot(jars, 24.0f, Clay, 0); }); });
			site.Apart(Breaks(Thing::Clay, 8.0f, true), [&] { within(other + Up * 8.0f, mud, [=](Craft& c) { c.Pot(other, 17.0f, Clay * 0.8f, 2); }); });
			site.Skip();
			const vec3 rows = at(P(0.9f, in - 32.0f, 0.0f)), ru = along(0.9f), rv = inward(0.9f);
			for (int i = 0; i < 8; i++) site.Apart(Breaks(Thing::Clay, 5.0f, true), [&] { const vec3 b = rows + ru * (8.5f * (i % 4) - 13.0f) + rv * (8.5f * (i / 4)) + Up * 0.4f; within(b + Up * 2.0f, nullptr, [=](Craft& c) { c.Turn({ vec4(b, 1.6f), vec4(b + Up * 1.2f, 2.8f), vec4(b + Up * 2.8f, 3.4f), vec4(b + Up * 2.6f, 3.0f), vec4(b + Up * 0.8f, 0.1f) }, 14, Plain, mix(Clay, vec3(0.20f, 0.14f, 0.10f), c.R()), 0.08f); }); }); // bowls that dry
			site.Skip();
		}
		else if (trade == 1) // the healer
		{
			lantern(HutLamps[2], tip - 20.0f);
			const float back = 3.14159f;
			const vec3 k = at(P(back, in - 20.0f, 0.0f)), v = inward(back), u = along(back);
			for (float e : { -14.0f, 14.0f }) solid(k + u * e, 11.0f, 30.0f);
			within(k + Up * 15.0f, stones, [=](Craft& c)
			{
				c.Grain = 1.0f / 128.0f;
				for (float e : { -1.0f, 1.0f }) c.Beam(k + u * (e * 17.0f) - Up * 3.0f, k + u * (e * 17.0f) + Up * 26.0f, v, 9.0f, 16.0f, vec3(1.6f, 1.5f, 1.3f));
				c.Beam(k - u * 29.0f + Up * 28.0f, k + u * 29.0f + Up * 28.0f, Up, 23.0f, 5.0f, vec3(1.8f, 1.7f, 1.5f));
			});
			site.Thing = Breaks(Thing::Clay, 8.0f);
			within(k + v * 8.0f + Up * 44.0f, nullptr, [=](Craft& c) // the sun of the Nali, and what is brought to it
			{
				const vec3 sun = k - v * 7.0f + Up * 50.0f, gold(0.60f, 0.40f, 0.11f);
				c.Turn({ vec4(sun - v * 0.8f, 0.1f), vec4(sun - v * 0.8f, 9.0f), vec4(sun, 9.4f), vec4(sun + v * 1.0f, 8.4f), vec4(sun + v * 2.2f, 4.0f), vec4(sun + v * 2.6f, 0.1f) }, 24, Plain, gold);
				for (int i = 0; i < 12; i++) { const float q = i * 0.5235988f; const vec3 ray = u * std::cos(q) + Up * std::sin(q); c.Turn({ vec4(sun + ray * 10.0f, 1.5f), vec4(sun + ray * (i % 2 ? 15.0f : 18.5f), 0.15f) }, 6, Plain, gold * 0.9f); }
				c.Turn({ vec4(k - v * 7.0f + Up * 30.5f, 4.0f), vec4(k - v * 7.0f + Up * 32.0f, 3.6f), vec4(k - v * 7.0f + Up * 40.5f, 0.8f) }, 10, Plain, gold * 0.6f);
			});
			site.Thing = -1;
			Blocks.push_back({ k + Up * 28.0f, vec3(29.0f, 11.5f, 2.5f), door + back + 1.5707963f, -1 });
			for (float e : { -21.0f, -14.0f, 17.0f, 23.0f }) site.Apart(Breaks(Thing::Clay, 5.0f, true), [&] { const vec3 o = k + u * e + v * 2.0f + Up * 30.5f; within(o + Up * 3.0f, nullptr, [=](Craft& c) { c.Candle(o, c.R(3.5f, 7.0f), true); }); });
			const vec3 b = k + v * 5.0f + Up * 30.5f;
			site.Apart(Breaks(Thing::Clay, 5.0f, true), [&] { within(b + Up * 3.0f, nullptr, [=](Craft& c)
			{
				c.Turn({ vec4(b, 2.5f), vec4(b + Up * 1.4f, 4.6f), vec4(b + Up * 3.0f, 5.6f), vec4(b + Up * 2.8f, 5.1f), vec4(b + Up * 1.2f, 0.1f) }, 18, Plain, Clay);
				for (int i = 0; i < 7; i++) c.Ball(b + u * (2.8f * std::cos(i * 1.05f)) * (i ? 1.0f : 0.0f) + v * (2.8f * std::sin(i * 1.05f)) * (i ? 1.0f : 0.0f) + Up * (i ? 3.2f : 4.8f), 1.55f, mix(vec3(0.42f, 0.07f, 0.03f), vec3(0.36f, 0.30f, 0.05f), c.R()));
			}); });
			within(foot + Up * 3.0f, nullptr, [=](Craft& c) { c.Mat(at(P(back, 8.0f, 0.0f)), v, u, 24.0f, 30.0f); });
			within(foot + Up * 110.0f, nullptr, [=](Craft& c) { for (int i = 0; i < 11; i++) { const float q = 0.9f + i * 0.45f; c.Herbs(P(q, in * 0.82f, under - 2.0f), i); } });
			sleeper(-1.65f, in - 24.0f, vec3(0.25f, 0.34f, 0.20f));
			shelf(2.1f, 18.0f, 48.0f, 6); shelf(2.1f, 18.0f, 68.0f, 5);
			const vec3 m = at(P(1.15f, in - 24.0f, 0.0f));
			seat(m);
			site.Thing = Breaks(Thing::Clay, 20.0f, true);
			within(m + Up * 22.0f, nullptr, [=](Craft& c) { const vec3 b = m + Up * 17.0f; c.Turn({ vec4(b, 2.6f), vec4(b + Up * 1.0f, 2.2f), vec4(b + Up * 4.5f, 3.7f), vec4(b + Up * 4.5f, 3.0f), vec4(b + Up * 1.8f, 0.1f) }, 14, Plain, vec3(0.20f, 0.19f, 0.17f)); c.Turn({ vec4(b + Up * 2.4f, 1.0f), vec4(b + Up * 9.0f + along(1.15f) * 3.6f, 0.7f) }, 8, Plain, vec3(0.16f, 0.15f, 0.14f)); }); // herbs are ground in it
			site.Thing = -1;
			Chest(site, at(P(-2.55f, in - 15.0f, 0.0f)), along(-2.55f) * -1.0f, 15.0f, 8.5f, 14.0f, Oak * 0.6f, wood);
		}
		else // the carpenter
		{
			lantern(HutLamps[3], tip - 20.0f);
			const float back = 2.7f;
			const vec3 k = at(P(back, in - 22.0f, 0.0f)), v = inward(back), u = along(back);
			for (float e : { -30.0f, -10.0f, 10.0f, 30.0f }) solid(k + u * e, 11.0f, 36.0f);
			within(k + v * 6.0f + Up * 30.0f, wood, [=](Craft& c)
			{
				for (float e : { -1.0f, 0.0f, 1.0f }) c.Beam(k - u * 44.0f + v * (e * 8.3f) + Up * 34.0f, k + u * 44.0f + v * (e * 8.3f) + Up * 34.0f, Up, 8.0f, 3.2f, Oak * c.R(0.75f, 0.95f));
				for (float e : { -1.0f, 1.0f }) for (float f : { -1.0f, 1.0f }) c.Beam(k + u * (e * 36.0f) + v * (f * 9.5f) - Up * 2.0f, k + u * (e * 36.0f) + v * (f * 8.0f) + Up * 32.5f, v, 5.0f, 5.0f, Oak * 0.7f);
				c.Beam(k - u * 36.0f + Up * 9.0f, k + u * 36.0f + Up * 9.0f, v, 5.0f, 3.0f, Oak * 0.65f);
				c.Beam(k - u * 20.0f + v * 2.0f + Up * 37.0f, k + u * 24.0f + v * 5.0f + Up * 37.0f, Up, 8.5f, 2.4f, Oak * 1.5f); // what he was planing
				const vec3 m = k - u * 33.0f + v * 1.0f + Up * 36.0f; // his mallet
				c.Pole(m, m + u * 9.0f + v * 4.0f + Up * 0.3f, 0.75f, 0.7f, Oak); c.Turn({ vec4(m - u * 2.0f + v * 3.2f + Up * 1.9f, 2.1f), vec4(m + u * 1.8f - v * 4.0f + Up * 1.9f, 2.1f) }, 10, Craft::Plank(0.7f), Oak * 0.8f);
				for (int i = 0; i < 6; i++) { const float q = 1.55f + 0.13f * i; c.Beam(at(P(q, in - 20.0f - c.R(0.0f, 5.0f), 0.0f)), P(q + c.R(-0.03f, 0.03f), in - 3.0f, c.R(88.0f, 104.0f)), inward(q), c.R(7.0f, 11.0f), 1.9f, Oak * c.R(0.8f, 1.3f)); } // boards
			});
			within(k + v * 20.0f + Up * 4.0f, nullptr, [=](Craft& c) // shavings
			{
				for (int i = 0; i < 130; i++) { const float q = c.R(0.0f, 6.28f), far = 40.0f * std::sqrt(c.R()); const vec3 n = Unit(Scatter(c.Chance) * 0.6f + Up); c.Straw(at(k + u * (std::cos(q) * far) + v * (14.0f + std::sin(q) * far * 0.6f)) + Up * 0.4f, Unit(cross(n, Scatter(c.Chance))), n, c.R(2.0f, 5.0f), c.R(1.0f, 2.0f), vec3(0.50f, 0.37f, 0.20f) * c.R(0.7f, 1.1f), 2.0f); }
			});
			within(k + Up * 42.0f, nullptr, [=](Craft& c) // saw and chisels
			{
				const vec3 b = k + u * 32.0f - v * 2.0f + Up * 36.2f, steel(0.20f, 0.21f, 0.23f);
				c.Beam(b - u * 9.0f, b + u * 9.0f, Up, 4.2f, 0.25f, steel); c.Turn({ vec4(b + u * 9.0f, 0.9f), vec4(b + u * 13.0f, 1.1f) }, 6, Plain, vec3(0.16f, 0.09f, 0.05f));
				for (int i = 0; i < 4; i++) { const vec3 q = k + u * (-6.0f + 3.2f * i) - v * 9.0f + Up * 36.4f; c.Turn({ vec4(q, 0.65f), vec4(q - v * 1.0f + u * c.R(-0.4f, 0.4f) + Up * 0.0f, 0.7f), vec4(q - v * 3.4f, 0.6f) }, 6, Plain, vec3(0.20f, 0.11f, 0.05f)); c.Turn({ vec4(q, 0.35f), vec4(q + v * 4.5f, 0.35f) }, 4, Plain, steel); }
			});
			const vec3 g = at(P(-2.62f, in - 24.0f, 0.0f)); // a Nali that still stands half in its log
			solid(g, 11.0f, 70.0f);
			within(g + Up * 34.0f, wood, [=](Craft& c)
			{
				c.Turn({ vec4(g - Up * 2.0f, 12.0f), vec4(g + Up * 20.0f, 11.6f), vec4(g + Up * 26.0f, 11.2f), vec4(g + Up * 27.0f, 7.4f), vec4(g + Up * 38.0f, 6.0f), vec4(g + Up * 48.0f, 7.4f), vec4(g + Up * 53.0f, 6.6f), vec4(g + Up * 55.0f, 2.6f), vec4(g + Up * 60.0f, 2.2f), vec4(g + Up * 62.5f, 3.6f), vec4(g + Up * 68.0f, 4.0f), vec4(g + Up * 74.0f, 2.6f), vec4(g + Up * 76.0f, 0.2f) }, 18, vec4(0.0f, 1.0f, 0.0f, 1.0f / 105.0f), Oak * 1.05f, 0.9f);
				const vec3 n = inward(-2.62f), m(-n.y, n.x, 0.0f);
				for (float e : { -1.0f, 1.0f }) { c.Pole(g + m * (e * 7.0f) + Up * 50.0f, g + m * (e * 9.0f) + n * 2.0f + Up * 36.0f, 2.0f, 1.6f, Oak * 1.1f); c.Pole(g + m * (e * 9.0f) + n * 2.0f + Up * 36.0f, g + m * (e * 2.0f) + n * 8.0f + Up * 44.0f, 1.7f, 1.3f, Oak * 1.1f); } // its hands together
			});
			const vec3 h1 = P(-2.15f, in - 2.0f, 84.0f), h2 = P(-0.75f, in - 2.0f, 84.0f), hu = Unit(h2 - h1), hv(-hu.y, hu.x, 0.0f); // he sleeps in the air
			const float l = length(h2 - h1);
			within(mix(h1, h2, 0.5f) - Up * 40.0f, cloth, [=](Craft& c)
			{
				c.Fold(26, 12, [=](float s, float t) { const float q = 2.0f * s - 1.0f, e = 2.0f * t - 1.0f, wide = 17.0f * (1.0f - 0.85f * std::pow(std::abs(q), 4.0f)); return mix(h1 + hu * 16.0f, h2 - hu * 16.0f, s) + hv * (e * wide) - Up * (44.0f * (1.0f - q * q) + 8.0f - 9.0f * e * e * (1.0f - q * q)); }, [](float s, float t) { return vec2(t * 0.8f, s * 2.4f); }, [](float s, float) { return std::fmod(s * 14.0f, 2.0f) < 1.0f ? vec3(0.85f, 0.74f, 0.55f) : vec3(0.28f, 0.36f, 0.42f); });
			});
			within(mix(h1, h2, 0.5f) - Up * 20.0f, nullptr, [=](Craft& c) { for (float e : { 0.0f, 1.0f }) { const vec3 from = e > 0.0f ? h2 : h1, to = e > 0.0f ? h2 - hu * 16.0f - Up * 8.0f : h1 + hu * 16.0f - Up * 8.0f; c.Turn({ vec4(from, 0.7f), vec4(to, 0.7f) }, 5, Plain, Hemp); } });
			seat(P(3.6f, in - 40.0f, 0.0f));
			shelf(1.15f - 0.55f, 15.0f, 62.0f, 3);
			(void)l;
		}
		site.Near = false;
	};
	auto granary = [&](float x, float y, float z, float r, float door)
	{
		const vec3 foot = floor(x, y, z), o(std::cos(door), std::sin(door), 0.0f), s(-o.y, o.x, 0.0f), deck = foot + Up * 66.0f;
		const float tall = 98.0f, eaves = 158.0f, tip = 164.0f + r * 1.1f, in = r - 4.0f;
		keep(foot, r + 30.0f, r + 5.0f, 66.0f);
		ring(deck, r - 2.0f, tip - 66.0f, door);
		Blocks.push_back({ deck + o * (r + 14.0f) - Up * 3.0f, vec3(18.0f, 30.0f, 3.0f), door });
		keep(foot + o * (r + 60.0f), 50.0f);
		const vec3 low = floor(x + o.x * (r + 84.0f), y + o.y * (r + 84.0f), z);
		Stairs(site, low, deck + o * (r + 32.0f), 17.0f, OldOak, wood, false);
		make(foot, wood, Up, false, [=](Craft& c)
		{
			for (int i = 0; i < 6; i++)
			{
				const vec3 p(std::cos(door + i * 1.0472f + 0.52f), std::sin(door + i * 1.0472f + 0.52f), 0.0f);
				c.Pole(foot + p * (r * 0.84f) - Up * 10.0f, foot + p * (r * 0.76f) + Up * 58.0f, 5.2f, 4.4f, OldOak, 0.01f);
			}
			c.Turn({ vec4(foot + Up * 60.0f, 1.0f), vec4(foot + Up * 60.0f, r + 7.0f), vec4(foot + Up * 66.0f, r + 7.0f), vec4(foot + Up * 66.5f, 0.1f) }, 26, vec4(0.0f, 4.0f, 0.0f, 0.01f), OldOak);
			for (int i = 0; i < 4; i++) c.Beam(deck + o * (r - 2.0f + 9.0f * (i + 0.5f)) - s * 30.0f - Up * 1.4f, deck + o * (r - 2.0f + 9.0f * (i + 0.5f)) + s * 30.0f - Up * 1.4f, Up, 8.6f, 2.8f, OldOak * 1.1f);
			for (float e : { -1.0f, 1.0f }) { c.Pole(foot + o * (r + 28.0f) + s * (e * 26.0f) - Up * 10.0f, deck + o * (r + 28.0f) + s * (e * 26.0f) - Up * 2.0f, 3.4f, 3.0f, OldOak); c.Beam(deck + o * (r - 6.0f) + s * (e * 26.0f) - Up * 5.5f, deck + o * (r + 33.0f) + s * (e * 26.0f) - Up * 5.5f, s, 5.0f, 4.0f, OldOak * 0.9f); }
			c.HutShell(deck, r, [=](float) { return tall; }, in, tall + 16.0f, { door, (Craft::DoorHalf + 2.0f) / r, 92.0f, vec2(1.0f / 52.0f, 0.0095f), 0.12f }, OldOak * 1.15f, OldOak * 0.9f, false);
			for (float h : { 14.0f, 60.0f })
				for (int k = 0; k < 24; k++)
				{
					const float a = door + 0.55f + k * 0.2158f, b = a + 0.2158f;
					c.Beam(deck + vec3(std::cos(a), std::sin(a), 0.0f) * (r * 1.045f) + Up * h, deck + vec3(std::cos(b), std::sin(b), 0.0f) * (r * 1.045f) + Up * h, vec3(std::cos(a + 0.1f), std::sin(a + 0.1f), 0.0f), 4.5f, 2.2f, OldOak * 0.7f);
				}
			c.DoorFrame(deck + o * (r - 1.0f) + Up * 1.0f, o, 88.0f, OldOak);
		});
		leaf(deck + o * (r - 1.0f) + Up * 1.0f, o, 88.0f, OldOak);
		make(foot, rock, Up, false, [=](Craft& c)
		{
			for (int i = 0; i < 6; i++) // flat stones that keep the mice out
				c.To.Stone(foot + vec3(std::cos(door + i * 1.0472f + 0.52f), std::sin(door + i * 1.0472f + 0.52f), 0.0f) * (r * 0.77f) + Up * 55.0f, vec3(12.0f, 11.0f, 3.6f), c.Chance);
		});
		make(foot + Up * 10.0f, nullptr, Up, false, [=](Craft& c) { c.Cone(foot, r + 24.0f, eaves, tip, Hay); });
		site.Near = true;
		site.Make(deck + Up * 90.0f, nullptr, Up, true, [=](Craft& c) { c.HutRoof(foot, r + 24.0f, in, eaves, tip, Hay); });
		lantern(HutLamps[o.y < 0.0f ? 4 : 5], tip - 20.0f);
		const vec3 m = deck - o * (r * 0.42f) + s * (r * 0.30f);
		site.Make(deck + Up * 11.0f, mud, Up, true, [=](Craft& c) { c.Turn({ vec4(m + Up * 0.5f, r * 0.44f), vec4(m + Up * 4.0f, r * 0.38f), vec4(m + Up * 9.0f, r * 0.24f), vec4(m + Up * 13.0f, r * 0.08f), vec4(m + Up * 13.8f, 0.1f) }, 24, vec4(0.0f, 3.0f, 0.0f, 1.0f / 50.0f), vec3(2.0f, 1.55f, 0.8f), 1.6f); }); // grain
		site.Make(deck + Up * 12.0f, nullptr, Up, true, [=](Craft& c)
		{
			for (int i = 0; i < 420; i++) { const float a = c.R(0.0f, 6.28f), q = std::sqrt(c.R()); const vec3 n = Unit(vec3(std::cos(a), std::sin(a), 1.2f)); c.Straw(m + vec3(std::cos(a), std::sin(a), 0.0f) * (r * 0.46f * q) + Up * (14.3f * (1.0f - q) + 0.9f), Unit(cross(n, Scatter(c.Chance))), n, c.R(0.9f, 1.8f), c.R(0.5f, 0.8f), vec3(0.50f, 0.36f, 0.14f) * c.R(0.4f, 1.2f), 0.2f); }
		});
		site.Make(deck + Up * 12.0f, cloth, Up, true, [=](Craft& c)
		{
			for (int i = 0; i < 3; i++)
			{
				const vec3 p = deck + vec3(std::cos(door + 3.6f + i * 0.47f), std::sin(door + 3.6f + i * 0.47f), 0.0f) * (r - 19.0f);
				const float q = 9.5f - i;
				c.Turn({ vec4(p, q * 0.7f), vec4(p + Up * (q * 0.15f), q), vec4(p + Up * (q * 0.9f), q * 1.06f), vec4(p + Up * (q * 1.6f), q * 0.8f), vec4(p + Up * (q * 2.0f), q * 0.32f), vec4(p + Up * (q * 2.12f), q * 0.28f), vec4(p + Up * (q * 2.5f), q * 0.52f), vec4(p + Up * (q * 2.45f), q * 0.1f) }, 16, vec4(0.0f, 1.0f, 0.0f, 0.012f), vec3(1.0f, 0.85f, 0.62f), 1.2f);
			}
		});
		site.Near = false;
	};
	auto lookout = [&](float x, float y, float z, float turn) // a platform on four legs, from where one sees who comes
	{
		const vec3 foot = floor(x, y, z), o(std::cos(turn), std::sin(turn), 0.0f), s(-o.y, o.x, 0.0f);
		const float high = 172.0f, half = 52.0f;
		const vec3 deck = foot + Up * high;
		keep(foot, 90.0f);
		Blocks.push_back({ deck - Up * 3.0f, vec3(half, half, 3.0f), turn });
		const vec3 low = floor(x + o.x * (half + 104.0f), y + o.y * (half + 104.0f), z);
		keep(low, 40.0f);
		Stairs(site, low, deck + o * half, 18.0f, OldOak, wood, false);
		for (float e : { -1.0f, 1.0f })
		{
			Rail(site, deck + s * (e * (half - 3.0f)) - o * (half - 3.0f), deck + s * (e * (half - 3.0f)) + o * (half - 3.0f), OldOak, wood, false);
			Rail(site, deck + o * (half - 3.0f) + s * (e * 28.0f), deck + o * (half - 3.0f) + s * (e * (half - 3.0f)), OldOak, wood, false);
			for (float f : { -1.0f, 1.0f }) { const vec3 leg = foot + s * (e * (half + 8.0f)) + o * (f * (half + 8.0f)); Boles.push_back({ leg - Up * 10.0f, 5.0f, high, -1 }); }
		}
		Rail(site, deck - o * (half - 3.0f) - s * (half - 3.0f), deck - o * (half - 3.0f) + s * (half - 3.0f), OldOak, wood, false);
		make(foot + Up * 90.0f, wood, Up, false, [=](Craft& c)
		{
			auto leg = [=](float e, float f, float h) { const float out = half + mix(8.0f, -5.0f, h / high); return foot + s * (e * out) + o * (f * out) + Up * h; };
			for (float e : { -1.0f, 1.0f })
				for (float f : { -1.0f, 1.0f })
				{
					c.Pole(leg(e, f, -12.0f), leg(e, f, high + 92.0f), 5.0f, 3.6f, OldOak, 0.006f);
					const vec3 a0 = leg(e, f, 24.0f), b0 = e * f > 0.0f ? leg(-e, f, 128.0f) : leg(e, -f, 128.0f); // braces
					c.Pole(a0, b0, 2.6f, 2.3f, OldOak * 0.9f, 0.01f);
				}
			for (int i = 0; i < 12; i++) c.Beam(deck - s * half + o * (half * (2.0f * (i + 0.5f) / 12.0f - 1.0f)) - Up * 1.4f, deck + s * half + o * (half * (2.0f * (i + 0.5f) / 12.0f - 1.0f)) - Up * 1.4f, Up, half / 6.0f - 0.3f, 2.8f, OldOak * c.R(0.95f, 1.2f));
			for (float e : { -0.86f, 0.0f, 0.86f }) c.Pole(deck + s * (e * half) - o * (half + 6.0f) - Up * 6.0f, deck + s * (e * half) + o * (half + 6.0f) - Up * 6.0f, 3.2f, 3.0f, OldOak * 0.9f);
			for (float e : { -1.0f, 1.0f }) { c.Pole(deck + s * (e * (half - 9.0f)) - o * (half + 10.0f) + Up * 88.0f, deck + s * (e * (half - 9.0f)) + o * (half + 10.0f) + Up * 88.0f, 2.8f, 2.6f, OldOak); c.Pole(deck + o * (e * (half - 9.0f)) - s * (half + 10.0f) + Up * 91.0f, deck + o * (e * (half - 9.0f)) + s * (half + 10.0f) + Up * 91.0f, 2.8f, 2.6f, OldOak); }
			for (int k = 0; k < 4; k++) { const vec3 q = k == 0 ? o : k == 1 ? s : k == 2 ? o * -1.0f : s * -1.0f, w(-q.y, q.x, 0.0f); c.Pole(deck + (q + w) * (half + 12.0f) + Up * 84.0f, deck + Up * 136.0f, 2.4f, 1.8f, OldOak); }
			const vec3 seat = deck - o * 22.0f - s * 20.0f;
			c.Log(seat - Up * 1.0f, seat + Up * 17.0f, 8.0f, OldOak);
		});
		make(deck + Up * 110.0f, nullptr, Up, false, [=](Craft& c)
		{
			for (int k = 0; k < 4; k++)
			{
				const vec3 q = k == 0 ? o : k == 1 ? s : k == 2 ? o * -1.0f : s * -1.0f, w(-q.y, q.x, 0.0f), a = deck + (q - w) * (half + 20.0f) + Up * 80.0f, b = deck + (q + w) * (half + 20.0f) + Up * 80.0f, t = deck + Up * 140.0f;
				const vec3 n = Unit(cross(b - a, t - a));
				c.Thatch({ a, b, t + w * 2.0f, t - w * 2.0f }, n, OldHay); // one sees it from below too
				const uint32_t first = c.To.Add(a - Up * 2.0f, n * -1.0f, vec4(OldHay * 0.35f, 0.0f), c.Bare(0.6f));
				c.To.Add(b - Up * 2.0f, n * -1.0f, vec4(OldHay * 0.35f, 0.0f), c.Bare(0.6f));
				c.To.Add(t - Up * 2.0f, n * -1.0f, vec4(OldHay * 0.2f, 0.0f), c.Bare(0.6f));
				c.Both({ first, first + 1, first + 2 });
			}
			std::vector<vec4> horn; // to call the others
			const vec3 at = deck - o * (half - 9.0f) + s * 18.0f + Up * 62.0f;
			for (int i = 0; i <= 12; i++) { const float q = i * 0.17f; horn.push_back(vec4(at + s * (16.0f * std::sin(q)) - Up * (16.0f * (1.0f - std::cos(q))), 0.6f + 0.27f * i)); }
			horn.push_back(vec4(horn.back().xyz(), 2.9f)); horn.push_back(vec4(horn[9].xyz(), 0.5f));
			c.Turn(horn, 12, Plain, vec3(0.42f, 0.35f, 0.24f));
			c.Turn({ vec4(at, 0.3f), vec4(at - o * 4.0f + s * 6.0f + Up * 26.0f, 0.3f), vec4(horn[10].xyz(), 0.3f) }, 4, Plain, Hemp);
		});
	};
	auto line = [&](const std::vector<vec3>& corners, float step) // posts along it, on the ground
	{
		std::vector<vec3> posts;
		for (size_t i = 0; i + 1 < corners.size(); i++)
		{
			const float l = length(corners[i + 1] - corners[i]);
			for (float d = 0.0f; d < l - step * 0.5f; d += step)
			{
				const vec3 p = mix(corners[i], corners[i + 1], d / l);
				posts.push_back(floor(p.x, p.y, p.z));
			}
		}
		posts.push_back(floor(corners.back().x, corners.back().y, corners.back().z));
		return posts;
	};
	auto fence = [&](const std::vector<vec3>& posts, size_t each, bool woven) // in stretches that break by themselves
	{
		for (size_t i = 0; i + 1 < posts.size(); i += each)
		{
			const std::vector<vec3> part(posts.begin() + i, posts.begin() + std::min(i + each + 1, posts.size()));
			site.Thing = Breaks(Thing::Wood, 26.0f);
			for (size_t k = 0; k < part.size(); k++) // cylinders close enough to stop one who walks
			{
				Boles.push_back({ part[k] - Up * 20.0f, 6.0f, 62.0f, site.Thing });
				if (k + 1 < part.size()) Boles.push_back({ mix(part[k], part[k + 1], 0.5f) - Up * 20.0f, 6.0f, 60.0f, site.Thing });
			}
			make(part[part.size() / 2], wood, Up, false, [=](Craft& c) { if (woven) c.Wattle(part, 32.0f); else c.Rails(part); });
			site.Thing = -1;
		}
	};
	auto garden = [&](float x, float y, float z, float w, float h, bool tended)
	{
		const vec3 middle = floor(x, y, z);
		for (float s : { -0.33f, 0.0f, 0.33f }) keep(middle + vec3(s * w, 0.0f, 0.0f), h * 0.62f);
		const float a = w * 0.5f, b = h * 0.5f;
		const std::vector<vec3> posts = line({ middle + vec3(-a + 60.0f, b, 0.0f), middle + vec3(-a, b, 0.0f), middle + vec3(-a, -b, 0.0f), middle + vec3(a, -b, 0.0f), middle + vec3(a, b, 0.0f), middle + vec3(-a + 118.0f, b, 0.0f) }, tended ? 24.0f : 44.0f);
		fence(posts, tended ? 4 : 2, tended);
		std::vector<std::vector<vec3>> rows;
		for (float r = -b + 30.0f; r < b - 22.0f; r += 46.0f)
		{
			rows.push_back({});
			for (float s = -a + 28.0f; s <= a - 26.0f; s += 20.0f)
				rows.back().push_back(floor(x + s, y + r, z));
		}
		make(middle, mud, Up, false, [=](Craft& c)
		{
			for (const auto& row : rows)
			{
				std::vector<vec4> path;
				for (size_t i = 0; i < row.size(); i++)
					path.push_back(vec4(row[i] - Up * 9.0f, (i == 0 || i + 1 == row.size() ? 9.0f : 15.0f) + c.R(-1.2f, 1.2f)));
				c.Turn(path, 14, vec4(0.0f, 1.0f, 0.0f, 1.0f / 150.0f), vec3(0.75f, 0.7f, 0.62f), 1.6f);
			}
		});
		for (size_t r = 0; r < rows.size(); r++)
			for (size_t part = 0; part < rows[r].size(); part += 6)
			{
				const std::vector<vec3> row(rows[r].begin() + part, rows[r].begin() + std::min(part + 6, rows[r].size()));
				const int crop = tended ? (int)(r % 5) : 1;
				make(row[row.size() / 2], crop == 2 ? wood : nullptr, Up, false, [=](Craft& c)
				{
					auto look = [&](float open) { c.To.Look = vec2(-10.0f - open, c.Light); };
					for (size_t i = 0; i < row.size(); i++)
					{
						const vec3 p = row[i] + Up * 4.0f + vec3(c.R(-3.0f, 3.0f), c.R(-3.0f, 3.0f), 0.0f);
						if (!tended && c.R() < 0.3f) continue;
						if (crop == 0) // cabbages
						{
							const vec3 green = vec3(0.16f, 0.26f, 0.13f) * c.R(0.8f, 1.25f);
							for (int k = 0; k < 17; k++)
							{
								const float t = k / 16.0f, q = k * 2.4f;
								const vec3 out(std::cos(q), std::sin(q), 0.0f);
								look(0.5f + 0.5f * t);
								c.To.Leaf(p + out * (3.4f * t), Unit(out * (0.25f + t) + Up * (1.1f - 0.75f * t)), Unit(Up * (0.2f + t) - out * (1.0f - t)), 6.5f + 5.5f * t, 0.95f, true, mix(green * 1.55f, green, t), 0.2f, 0.4f + 0.6f * t);
							}
						}
						else if (crop == 1 && i % 2 == 0) // pumpkins
						{
							const float size = c.R(4.0f, 7.5f);
							const vec3 orange = mix(vec3(0.50f, 0.21f, 0.035f), vec3(0.30f, 0.27f, 0.06f), c.R() * 0.7f), at = p + vec3(c.R(-6.0f, 6.0f), c.R(-6.0f, 6.0f), size * 0.55f);
							const uint32_t first = (uint32_t)c.To.Vertices.size();
							for (int u = 0; u <= 8; u++)
								for (int k = 0; k <= 24; k++)
								{
									const float down = 0.06f + 3.0f * u / 8.0f, q = 6.2831853f * k / 24.0f, rib = 1.0f - 0.12f * std::abs(std::cos(q * 4.5f));
									const vec3 n(std::sin(down) * std::cos(q), std::sin(down) * std::sin(q), std::cos(down));
									c.To.Add(at + vec3(n.x * rib, n.y * rib, n.z * 0.72f - (u == 0 ? 0.12f : 0.0f)) * size, n, vec4(orange * (0.55f + 0.45f * rib * rib), 0.0f), c.Bare(0.55f + 0.45f * std::max(n.z, 0.0f)));
								}
							c.To.Lattice(first, 8, 24, 2, 2);
							c.Turn({ vec4(at + Up * (size * 0.58f), 1.2f), vec4(at + Up * (size * 0.95f) + vec3(1.0f, 0.5f, 0.0f), 0.8f) }, 5, Plain, vec3(0.18f, 0.2f, 0.07f));
							for (int k = 0; k < 9; k++)
							{
								const float q = c.R(0.0f, 6.28f), far = c.R(8.0f, 20.0f);
								const vec3 out(std::cos(q), std::sin(q), 0.0f);
								look(0.9f);
								c.To.Leaf(p + out * far + Up * c.R(1.0f, 8.0f), Unit(out + Up * 0.1f), Unit(Up + out * 0.4f), c.R(9.0f, 14.0f), 1.1f, true, vec3(0.13f, 0.21f, 0.06f) * c.R(0.7f, 1.3f), 0.4f, 0.9f);
							}
						}
						else if (crop == 2 && i % 2 == 0) // beans on tripods
						{
							const vec3 top = p + Up * c.R(64.0f, 78.0f);
							for (int k = 0; k < 3; k++)
							{
								const vec3 at = p + vec3(std::cos(k * 2.094f), std::sin(k * 2.094f), 0.0f) * 12.0f;
								c.Pole(at - Up * 6.0f, top + (top - at) * 0.08f, 1.1f, 0.9f);
								std::vector<vec3> along;
								for (float t = 0.05f; t < 0.95f; t += 0.06f) along.push_back(mix(at, top, t));
								c.Leaves(along, 7.5f, vec3(0.14f, 0.25f, 0.075f), 4);
							}
						}
						else if (crop == 3) // tall grain
							for (int k = 0; k < 3; k++)
							{
								const vec3 at = p + vec3(c.R(-6.0f, 6.0f), c.R(-6.0f, 6.0f), -4.0f), top = at + Up * c.R(58.0f, 84.0f) + vec3(c.R(-5.0f, 5.0f), c.R(-5.0f, 5.0f), 0.0f);
								look(0.7f);
								c.To.Tube({ vec4(at, 1.1f), vec4(mix(at, top, 0.5f), 1.0f), vec4(top, 0.5f) }, 5, vec3(0.20f, 0.23f, 0.08f), 3.0f);
								for (int l = 0; l < 8; l++)
								{
									const float t = 0.12f + 0.1f * l, q = l * 2.7f + k;
									const vec3 out(std::cos(q), std::sin(q), 0.0f);
									c.To.Leaf(mix(at, top, t), Unit(out + Up * (0.9f - 0.5f * t)), Unit(Up - out * 0.5f), c.R(26.0f, 36.0f), 0.13f, false, vec3(0.19f, 0.25f, 0.075f) * c.R(0.8f, 1.2f), 3.0f * t, 0.6f + 0.4f * t);
								}
								for (int l = 0; l < 7; l++)
									c.Straw(top - Up * 3.0f, Unit(Scatter(c.Chance) * 0.5f + Up), vec3(1.0f, 0.0f, 0.0f), c.R(9.0f, 15.0f), 1.6f, vec3(0.40f, 0.30f, 0.12f), 2.0f);
							}
						else if (crop == 4) // herbs
						{
							look(0.9f);
							c.To.Bush(p, Up, c.R(13.0f, 19.0f), c.Chance);
						}
						c.To.Look = vec2(-10.8f, c.Light);
					}
				});
			}
	};
	auto lamp = [&](float x, float y, float z, float turn)
	{
		const vec3 foot = floor(x, y, z), o(std::cos(turn), std::sin(turn), 0.0f);
		site.Thing = Breaks(Thing::Wood, 40.0f);
		keep(foot, 25.0f, 5.0f, 110.0f);
		make(foot, wood, Up, false, [=](Craft& c)
		{
			c.Pole(foot - Up * 10.0f, foot + Up * 116.0f, 4.2f, 3.2f, OldOak, 0.01f);
			c.Pole(foot + Up * 104.0f - o * 5.0f, foot + Up * 108.0f + o * 25.0f, 2.4f, 1.9f);
			c.Pole(foot + Up * 84.0f, foot + Up * 105.0f + o * 14.0f, 1.8f, 1.6f);
		});
		make(foot + o * 22.0f, nullptr, Up, false, [=](Craft& c) { c.Lantern(foot + Up * 105.5f + o * 22.0f); });
		seeds.back().Casts = false; // the light is inside it
		site.Thing = -1;
	};
	auto clutter = [&](float x, float y, float z, int kind, float size) // 0..2 = pots, 3 = barrel, 4 = basket, 5 = sack
	{
		const vec3 foot = floor(x, y, z);
		site.Thing = Breaks(kind == 3 ? Thing::Staves : kind >= 4 ? Thing::Wood : Thing::Clay, kind == 3 ? 35.0f : kind == 5 ? 1e5f : 8.0f, true); // nothing flies out of a sack
		keep(foot, size + 6.0f, kind == 3 ? size * 0.38f : 0.0f, size);
		make(foot, kind == 3 ? wood : kind == 5 ? cloth : kind == 4 ? nullptr : mud, Up, false, [=](Craft& c)
		{
			if (kind == 3) c.Barrel(foot - Up, size);
			else if (kind == 4)
			{
				c.Turn({ vec4(foot, size * 0.3f), vec4(foot + Up * (size * 0.3f), size * 0.42f), vec4(foot + Up * (size * 0.62f), size * 0.46f), vec4(foot + Up * (size * 0.66f), size * 0.5f), vec4(foot + Up * (size * 0.66f), size * 0.42f), vec4(foot + Up * (size * 0.45f), 0.1f) }, 20, Plain, Hay * 0.8f, 0.5f);
				for (int i = 0; i < 24; i++) // apples, or what they have for them
				{
					const vec3 p = foot + Up * (size * 0.62f - 0.1f * i) + vec3(std::cos(i * 2.4f), std::sin(i * 2.4f), 0.0f) * (size * 0.078f * std::sqrt((float)i));
					c.Turn({ vec4(p - Up * 1.6f, 0.2f), vec4(p - Up * 1.1f, 1.25f), vec4(p, 1.7f), vec4(p + Up * 1.1f, 1.25f), vec4(p + Up * 1.5f, 0.2f) }, 8, Plain, mix(vec3(0.45f, 0.08f, 0.04f), vec3(0.42f, 0.36f, 0.08f), c.R()));
				}
			}
			else if (kind == 5)
				c.Turn({ vec4(foot - Up * 2.0f, size * 0.4f), vec4(foot + Up * (size * 0.15f), size * 0.5f), vec4(foot + Up * (size * 0.55f), size * 0.44f), vec4(foot + Up * (size * 0.8f), size * 0.16f), vec4(foot + Up * (size * 0.86f), size * 0.12f), vec4(foot + Up * (size * 1.02f), size * 0.24f) }, 16, vec4(0.0f, 1.0f, 0.0f, 0.011f), vec3(0.8f, 0.78f, 0.75f), 2.4f);
			else c.Pot(foot - Up * 0.5f, size, Clay, kind);
		});
		site.Thing = -1;
	};
	auto path = [&](std::vector<vec3> way) // flat stones to step on
	{
		for (size_t i = 0; i + 1 < way.size(); i++)
		{
			const float l = length(way[i + 1] - way[i]);
			const vec3 side = Unit(cross(way[i + 1] - way[i], Up));
			for (float d = 0.0f; d < l; d += 240.0f)
			{
				std::vector<vec3> places;
				for (float e = d; e < std::min(d + 240.0f, l); e += 27.0f)
				{
					const vec3 p = mix(way[i], way[i + 1], e / l) + side * (Random(chance) - 0.5f) * 26.0f;
					places.push_back(floor(p.x, p.y, p.z));
				}
				make(places[places.size() / 2], rock, Up, false, [=](Craft& c) { for (const vec3& p : places) c.To.Stone(p + Up * 0.2f, vec3(c.R(9.0f, 14.0f), c.R(7.5f, 11.0f), 3.0f), c.Chance); });
			}
		}
	};

	// ---- the houses of the map: their roofs, windows and what climbs on them
	auto house = [&](const vec3& middle, float ground0, bool thatched, const vec3& front)
	{
		struct Slope { std::vector<vec3> Edge; vec3 N; };
		std::vector<Slope> roof;
		keep(middle, 330.0f);
		for (const BspNode& node : model->Nodes)
		{
			if (node.NumVertices < 3 || node.Surf < 0) continue;
			UTexture* skin = model->Surfaces[node.Surf].Material;
			std::vector<vec3> edge;
			vec3 center(0.0f);
			for (int i = 0; i < node.NumVertices; i++)
				edge.push_back(model->Points[model->Vertices[node.VertPool + i]]);
			for (const vec3& p : edge) center += p * (1.0f / edge.size());
			if (length((center - middle).xy()) > 560.0f || std::abs(center.z - middle.z) > 600.0f) continue;
			const vec3 n(node.PlaneX, node.PlaneY, node.PlaneZ);
			TerrainRefine::Hit hit;
			if (skin == tiles && n.z > 0.2f && center.z > ground0 + 170.0f && !terrain.Trace(center + n * 6.0f, Up, 160.0f, hit))
				roof.push_back({ edge, n });
			if (skin == skins["wrcs"] && std::abs(n.z) < 0.6f) // ivy can hold on to it
			{
				auto patch = terrain.Patches.find(&node);
				if (patch == terrain.Patches.end()) continue;
				NaturalTerrain::Source wall;
				wall.Flat = patch->second->Flat;
				wall.Smooth = patch->second->Curved;
				for (const vec4& v : patch->second->Normals) wall.Normal.push_back(v.xyz());
				const size_t count = wall.Flat.size();
				wall.Way.assign(count, vec3(0.0f));
				for (std::vector<float>* list : { &wall.Floor, &wall.Vast, &wall.Deep }) list->assign(count, 0.0f);
				wall.High.assign(count, 1.0f);
				wall.Weights.assign(count, vec3(0.0f));
				wall.Indices = patch->second->Cut.empty() ? patch->second->Indices : patch->second->Cut;
				ground.AddWall(std::move(wall));
			}
		}
		for (size_t i = 0; i < roof.size(); i++)
		{
			const Slope s = roof[i];
			vec3 center(0.0f);
			for (const vec3& p : s.Edge) center += p * (1.0f / s.Edge.size());
			make(center + s.N * 4.0f, thatched ? nullptr : tiles, s.N, false, [=](Craft& c) { if (thatched) c.Thatch(s.Edge, s.N, OldHay * 1.1f); else c.Tiles(s.Edge, s.N); });
			for (size_t e = 0; e < s.Edge.size(); e++)
				for (size_t k = i + 1; k < roof.size(); k++) // where two slopes meet, a ridge
				{
					const vec3 a = s.Edge[e], b = s.Edge[(e + 1) % s.Edge.size()], half = mix(a, b, 0.5f);
					const Slope& o = roof[k];
					if (dot(o.N, s.N) > 0.97f || length(b - a) < 8.0f || std::abs(dot(a - o.Edge[0], o.N)) > 1.5f || std::abs(dot(b - o.Edge[0], o.N)) > 1.5f || !Craft::Inside(o.Edge, o.N, half) || dot(center - o.Edge[0], o.N) > 0.0f)
						continue;
					make(half + Up * 6.0f, thatched ? wood : tiles, Up, false, [=](Craft& c) { c.Ridge(a, b, thatched, OldHay * 1.15f); });
				}
		}
		const vec3 side(-front.y, front.x, 0.0f);
		struct Look { vec3 From, Way; };
		for (const Look& l : { Look{ middle + front * 420.0f + side * 235.0f, front * -1.0f }, Look{ middle + front * 420.0f - side * 235.0f, front * -1.0f }, Look{ middle + side * 640.0f, side * -1.0f } })
		{
			vec3 from = l.From;
			from.z = ground0 + 92.0f;
			TerrainRefine::Hit hit;
			if (!terrain.Trace(from, l.Way, 640.0f, hit)) continue;
			const vec3 at = from + l.Way * hit.Distance, n(hit.Node->PlaneX, hit.Node->PlaneY, hit.Node->PlaneZ), out = dot(n, l.Way) > 0.0f ? n * -1.0f : n;
			if (length((at - middle).xy()) > 520.0f) continue;
			make(at + out * 6.0f, wood, out, false, [=](Craft& c) { c.Window(at + out * 1.0f, out, Unit(Up - out * out.z), OldOak * 1.1f, !thatched); });
		}
		for (int i = 0; i < 7; i++) // ivy, on the sides that nobody looks after
		{
			const float a = i < 4 ? (i - 1.5f) * 0.32f + 3.14159f : (i - 5.0f) * 0.5f + (thatched ? 1.5708f : -1.5708f);
			const vec3 way = front * std::cos(a) + side * std::sin(a);
			vec3 from = middle + way * 560.0f;
			from.z = ground0 + 12.0f;
			TerrainRefine::Hit hit;
			if (!terrain.Trace(from, way * -1.0f, 560.0f, hit)) continue;
			const Spot at = ground.At(from - way * hit.Distance, way);
			if (at.Found && at.Normal.z < 0.6f && length((at.Flat - middle).xy()) < 520.0f)
				seeds.push_back({ Seed::Creeper, at, at.Normal, 190.0f + 160.0f * Random(chance), chance | 1u, 0 });
		}
	};

	for (const LanternPost& post : Lanterns)
		lamp(post.X, post.Y, post.Z, post.Turn);

	// ---- below: those who till the ground
	{
		const float z = -5758.0f;
		house(vec3(2576.0f, -12428.0f, -5600.0f), z, false, vec3(-1.0f, 0.0f, 0.0f));
		hut(1560.0f, -13120.0f, z, 122.0f, 0, 0.75f, 0);
		hut(2030.0f, -13250.0f, z, 98.0f, 1, 1.35f, 1);
		granary(2230.0f, -11690.0f, z, 64.0f, -1.5708f);
		garden(1690.0f, -11690.0f, z, 360.0f, 262.0f, true);
		path({ vec3(2262.0f, -12436.0f, z), vec3(1960.0f, -12372.0f, z), vec3(1700.0f, -12280.0f, z), vec3(1330.0f, -12100.0f, z) });
		path({ vec3(1960.0f, -12420.0f, z), vec3(1760.0f, -12900.0f, z), vec3(1665.0f, -13030.0f, z) });

		const vec3 well = floor(1905.0f, -12060.0f, z);
		keep(well, 80.0f, 44.0f, 46.0f);
		make(well, stones, Up, false, [=](Craft& c) { c.Turn({ vec4(well - Up * 10.0f, 43.0f), vec4(well + Up * 20.0f, 41.5f), vec4(well + Up * 43.0f, 41.0f), vec4(well + Up * 47.0f, 39.0f), vec4(well + Up * 47.0f, 31.0f), vec4(well + Up * 44.0f, 29.0f), vec4(well + Up * 4.0f, 29.0f) }, 36, vec4(0.0f, 2.0f, 0.0f, 1.0f / 128.0f), vec3(1.7f, 1.6f, 1.4f), 2.0f); c.Disc(well + Up * 12.0f, Up, 30.0f, vec3(0.012f, 0.02f, 0.022f), vec3(0.006f), 20); });
		make(well, wood, Up, false, [=](Craft& c)
		{
			const vec3 x(0.8f, 0.6f, 0.0f), y(-0.6f, 0.8f, 0.0f);
			for (float s : { -1.0f, 1.0f })
			{
				c.Beam(well + x * (s * 45.0f) - Up * 8.0f, well + x * (s * 45.0f) + Up * 128.0f, y, 8.0f, 8.0f, OldOak);
				c.Beam(well + x * (s * 45.0f) + Up * 124.0f - y * 30.0f, well + x * (s * 45.0f) + Up * 126.0f + y * 30.0f, Up, 6.0f, 6.0f, OldOak);
				const vec3 a = well + y * (s * 44.0f) + Up * 116.0f, b = well + Up * 154.0f, w = x * 62.0f;
				c.Thatch({ a - w, a + w, b + w, b - w }, Unit(cross(w, b - a) * (cross(w, b - a).z > 0.0f ? 1.0f : -1.0f)), Hay);
			}
			c.Ridge(well + Up * 154.0f - x * 60.0f, well + Up * 154.0f + x * 60.0f, true, Hay);
			c.Pole(well + Up * 92.0f - x * 58.0f, well + Up * 92.0f + x * 50.0f, 4.6f, 4.6f, OldOak);
			c.Turn({ vec4(well + Up * 92.0f - x * 12.0f, 6.3f), vec4(well + Up * 92.0f + x * 8.0f, 6.6f) }, 10, Plain, Hemp, 0.6f);
			c.Turn({ vec4(well + Up * 88.0f + y * 6.0f, 0.8f), vec4(well + Up * 66.0f + y * 6.0f, 0.8f) }, 5, Plain, Hemp);
			c.Turn({ vec4(well + Up * 46.0f + y * 6.0f, 6.2f), vec4(well + Up * 60.0f + y * 6.0f, 7.8f), vec4(well + Up * 60.0f + y * 6.0f, 6.8f), vec4(well + Up * 50.0f + y * 6.0f, 0.5f) }, 14, vec4(0.0f, 1.0f, 0.0f, 0.012f), OldOak);
			c.Turn({ vec4(well + Up * 60.0f + y * -1.6f, 0.5f), vec4(well + Up * 66.0f + y * 6.0f, 0.5f), vec4(well + Up * 60.0f + y * 13.6f, 0.5f) }, 4, Plain, Iron);
		});

		const vec3 pile = floor(2732.0f, -11972.0f, z); // beside the wall that breaks, not before it
		keep(pile, 60.0f, 34.0f, 46.0f);
		for (float s : { -58.0f, 58.0f }) keep(pile + vec3(s, 0.0f, 0.0f), 40.0f, 30.0f, 46.0f);
		make(pile, wood, Up, false, [=](Craft& c) { c.LogPile(pile, vec3(1.0f, 0.0f, 0.0f), 168.0f, 5, 44.0f, OldOak * 1.1f); });

		const vec3 cart = floor(1830.0f, -12720.0f, z);
		site.Thing = Breaks(Thing::Wood, 70.0f);
		keep(cart, 100.0f, 38.0f, 40.0f);
		make(cart, wood, Up, false, [=](Craft& c)
		{
			const vec3 x(0.93f, -0.36f, 0.0f), y(0.36f, 0.93f, 0.0f), tilt = Unit(x * 1.0f - Up * 0.26f), top = Unit(cross(y * -1.0f, tilt)), bed = cart + Up * 40.0f;
			for (float s : { -1.0f, 1.0f })
			{
				c.Wheel(cart + y * (s * 40.0f) + Up * 31.0f, y * s, 31.0f);
				c.Beam(bed + y * (s * 24.0f) - tilt * 50.0f, bed + y * (s * 20.0f) + tilt * 128.0f, top, 5.0f, 5.0f, OldOak);
				for (float h : { 9.0f, 19.0f })
					c.Beam(bed + y * (s * 30.0f) - tilt * 52.0f + top * h, bed + y * (s * 30.0f) + tilt * 52.0f + top * h, y, 8.5f, 2.4f, OldOak);
				for (float d : { -48.0f, 0.0f, 48.0f })
					c.Beam(bed + y * (s * 27.6f) + tilt * d, bed + y * (s * 28.5f) + tilt * d + top * 26.0f, y, 5.0f, 3.0f, OldOak * 0.8f);
			}
			c.Pole(cart + Up * 31.0f - y * 44.0f, cart + Up * 31.0f + y * 44.0f, 3.0f, 3.0f);
			for (int i = 0; i < 7; i++)
				c.Beam(bed + y * (i * 8.6f - 25.8f) - tilt * 54.0f + top * 3.0f, bed + y * (i * 8.6f - 25.8f) + tilt * 54.0f + top * 3.0f, top, 8.2f, 2.6f, OldOak);
			c.Heap(bed - tilt * 6.0f + top * 5.0f, 24.0f, 26.0f, Hay);
		});
		site.Thing = -1;

		const vec3 pole = floor(1980.0f, -12950.0f, z), hutTop = floor(1560.0f, -13120.0f, z) + Up * 262.0f;
		keep(pole, 30.0f, 6.0f, 200.0f);
		make(pole, wood, Up, false, [=](Craft& c) { c.Pole(pole - Up * 12.0f, pole + Up * 226.0f, 5.0f, 2.8f, OldOak, 0.008f); c.Turn({ vec4(pole + Up * 222.0f, 1.0f), vec4(pole + Up * 228.0f, 5.0f), vec4(pole + Up * 234.0f, 1.0f) }, 8, Plain, vec3(0.42f, 0.30f, 0.10f)); });
		make(mix(pole, hutTop, 0.5f), nullptr, Up, false, [=](Craft& c) { c.Flags(hutTop, pole + Up * 216.0f, 34.0f); });
		make(mix(pole, vec3(2350.0f, -12790.0f, z + 260.0f), 0.5f), nullptr, Up, false, [=](Craft& c) { c.Flags(pole + Up * 214.0f, vec3(2352.0f, -12790.0f, z + 262.0f), 30.0f); });

		const vec3 rack = floor(1330.0f, -12690.0f, z);
		site.Thing = Breaks(Thing::Wood, 30.0f);
		keep(rack, 85.0f);
		for (float s : { -52.0f, 52.0f }) keep(rack + vec3(0.0f, s, 0.0f), 20.0f, 12.0f, 90.0f);
		make(rack, wood, Up, false, [=](Craft& c)
		{
			const vec3 y(0.0f, 1.0f, 0.0f), x(1.0f, 0.0f, 0.0f);
			for (float s : { -1.0f, 1.0f })
				for (float t : { -1.0f, 1.0f })
					c.Pole(rack + y * (s * 55.0f) + x * (t * 26.0f) - Up * 5.0f, rack + y * (s * 52.0f) - x * (t * 7.0f) + Up * 100.0f, 2.8f, 2.2f);
			for (int i = 0; i < 3; i++)
			{
				const vec3 at = rack + (i == 0 ? Up * 86.0f : x * (i == 1 ? 15.0f : -15.0f) + Up * 52.0f);
				c.Pole(at - y * 66.0f, at + y * 66.0f, 2.0f, 1.8f, OldOak, 0.01f);
				for (float d = -46.0f; d <= 46.0f; d += 8.4f)
				{
					const vec3 top = at + y * (d + c.R(-1.5f, 1.5f)) - Up * 2.0f;
					if (i) // fish that dry
					{
						const float size = c.R(7.0f, 10.0f);
						c.Turn({ vec4(top, 0.4f), vec4(top - Up * 3.0f, 0.5f), vec4(top - Up * 4.5f, 2.6f), vec4(top - Up * 7.0f, 0.7f), vec4(top - Up * (size * 1.1f), 2.4f), vec4(top - Up * (size * 1.6f), 2.0f), vec4(top - Up * (size * 2.0f), 0.3f) }, 6, Plain, mix(vec3(0.30f, 0.27f, 0.21f), vec3(0.26f, 0.15f, 0.07f), c.R()));
					}
					else // and herbs
						for (int k = 0; k < 8; k++)
						{
							c.To.Look = c.Bare(0.9f);
							c.To.Leaf(top - Up * 3.0f, Unit(Scatter(c.Chance) * 0.4f - Up), Unit(Scatter(c.Chance) + x), c.R(11.0f, 19.0f), 0.24f, false, mix(vec3(0.17f, 0.20f, 0.08f), vec3(0.25f, 0.18f, 0.09f), c.R()), 0.5f, 0.8f);
						}
				}
			}
		});
		site.Thing = -1;
		const float hay[3][4] = { { 1190.0f, -13290.0f, 52.0f, 88.0f }, { 1300.0f, -13405.0f, 40.0f, 62.0f }, { 2360.0f, -11560.0f, 34.0f, 40.0f } };
		for (const auto& h : hay)
		{
			const vec3 foot = floor(h[0], h[1], z);
			const float r = h[2], tall = h[3];
			keep(foot, r + 20.0f, r * 0.85f, tall * 0.8f);
			make(foot, nullptr, Up, false, [=](Craft& c) { c.Heap(foot, r, tall, Hay); });
		}
		clutter(2278.0f, -12600.0f, z, 0, 27.0f); clutter(2262.0f, -12632.0f, z, 1, 18.0f); clutter(2284.0f, -12648.0f, z, 2, 20.0f);
		clutter(2282.0f, -12310.0f, z, 3, 44.0f); clutter(2262.0f, -12272.0f, z, 4, 20.0f); clutter(1725.0f, -13190.0f, z, 3, 40.0f); clutter(1735.0f, -13225.0f, z, 0, 24.0f);
		clutter(1600.0f, -12965.0f, z, 4, 22.0f); clutter(2140.0f, -13165.0f, z, 5, 26.0f); clutter(2152.0f, -13196.0f, z, 5, 23.0f); clutter(2170.0f, -11600.0f, z, 5, 26.0f); clutter(2300.0f, -11600.0f, z, 4, 20.0f); clutter(1838.0f, -12030.0f, z, 1, 22.0f);

		// Inside, between hearth, table and bed
		const float f = -5742.0f;
		make(vec3(2520.0f, -12690.0f, f), wood, Up, true, [=](Craft& c)
		{
			for (float h : { 64.0f, 90.0f })
			{
				c.Beam(vec3(2430.0f, -12741.0f, f + h), vec3(2590.0f, -12741.0f, f + h), Up, 13.0f, 1.8f, OldOak);
				for (float x : { 2450.0f, 2570.0f })
					c.Beam(vec3(x, -12745.0f, f + h - 11.0f), vec3(x, -12736.0f, f + h - 1.0f), vec3(1.0f, 0.0f, 0.0f), 3.0f, 3.0f, OldOak * 0.8f);
			}
			c.LogPile(vec3(2744.0f, -12672.0f, f), vec3(0.0f, 1.0f, 0.0f), 66.0f, 3, 40.0f, OldOak);
			for (int i = 0; i < 9; i++) // bundles that hang from the ceiling
			{
				const vec3 top(2432.0f + 26.0f * (i % 3), -12600.0f + 175.0f * (i / 3) + 9.0f * (i % 3), -5552.0f), end = top - Up * c.R(14.0f, 24.0f);
				c.Turn({ vec4(top, 0.4f), vec4(end, 0.5f) }, 4, Plain, Hemp);
				for (int k = 0; k < 16; k++)
				{
					c.To.Look = c.Bare(0.9f);
					c.To.Leaf(end, Unit(Scatter(c.Chance) * 0.45f - Up), Unit(Scatter(c.Chance) + Up * 0.2f), c.R(14.0f, 24.0f), 0.2f, false, mix(vec3(0.18f, 0.21f, 0.09f), vec3(0.32f, 0.16f, 0.12f), i % 2 ? c.R() : 0.2f * c.R()), 0.3f, 0.8f);
				}
			}
		});
		make(vec3(2520.0f, -12690.0f, f), mud, Up, true, [=](Craft& c)
		{
			for (float h : { 64.0f, 90.0f })
				for (float x = 2440.0f; x < 2585.0f; x += c.R(12.0f, 22.0f))
					c.Pot(vec3(x, -12741.0f + c.R(-1.5f, 1.5f), f + h + 0.9f), c.R(7.0f, 13.0f), mix(Clay, vec3(0.28f, 0.26f, 0.2f), c.R()), (int)c.R(0.0f, 3.0f));
		});
		make(vec3(2520.0f, -12440.0f, f), cloth, Up, true, [=](Craft& c) // a rug
		{
			const uint32_t first = (uint32_t)c.To.Vertices.size();
			for (int i = 0; i <= 16; i++)
				for (int k = 0; k <= 24; k++)
				{
					const float s = i / 16.0f, t = k / 24.0f, border = std::min(std::min(s, 1.0f - s) * 84.0f, std::min(t, 1.0f - t) * 130.0f);
					const vec3 p(2478.0f + 84.0f * s, -12505.0f + 130.0f * t, f);
					c.To.Add(p + Up * (1.0f + 0.7f * NaturalRock::Noise(p * 0.07f) + (border < 1.0f ? -0.8f : 0.0f)), Up, vec4(border < 6.0f ? vec3(0.8f, 0.7f, 0.6f) : border < 13.0f ? vec3(0.25f, 0.2f, 0.35f) : (int)(t * 6.0f) % 2 ? vec3(0.95f, 0.30f, 0.22f) : vec3(0.75f, 0.36f, 0.24f), 0.0f), vec2(s, t * 1.5f));
				}
			c.To.Lattice(first, 16, 24, 1, 1);
		});
	}

	Furnish(site, vec3(2576.0f, -12428.0f, -5742.0f), vec3(-1.0f, 0.0f, 0.0f), true, wood, cloth, rock);
	Furnish(site, vec3(6536.8f, -8372.7f, -1230.0f), vec3(0.469f, 0.883f, 0.0f), false, wood, cloth, rock);

	// ---- above: those who live off the wood
	{
		const float z = -1246.0f;
		const vec3 front(0.469f, 0.883f, 0.0f), middle(6522.0f, -8375.0f, -1100.0f), side(-front.y, front.x, 0.0f);
		house(middle, z, true, front);
		hut(5560.0f, -8560.0f, z, 116.0f, 1, 0.35f, 2);
		hut(5430.0f, -7900.0f, z, 108.0f, 2, -0.3f, 3);
		granary(5900.0f, -8860.0f, z, 62.0f, 1.5708f);
		lookout(5560.0f, -7640.0f, z, -0.9f);
		garden(5215.0f, -8720.0f, z, 270.0f, 216.0f, false);

		const vec3 shed = floor(5930.0f, -7600.0f, z);
		keep(shed, 130.0f, 30.0f, 50.0f);
		for (float s : { -52.0f, 52.0f }) keep(shed + vec3(s, 0.0f, 0.0f), 60.0f, 28.0f, 50.0f);
		for (float s : { -84.0f, 84.0f }) for (float t : { -48.0f, 48.0f }) keep(shed + vec3(s, t, 0.0f), 20.0f, 5.0f, 110.0f);
		make(shed, wood, Up, false, [=](Craft& c)
		{
			for (float s : { -84.0f, 84.0f })
			{
				c.Pole(shed + vec3(s, -48.0f, -10.0f), shed + vec3(s, -48.0f, 88.0f), 4.6f, 3.8f, OldOak, 0.01f);
				c.Pole(shed + vec3(s, 48.0f, -10.0f), shed + vec3(s, 48.0f, 128.0f), 4.6f, 3.8f, OldOak, 0.01f);
				c.Pole(shed + vec3(s, -74.0f, 78.0f), shed + vec3(s, 72.0f, 138.0f), 3.4f, 3.0f);
			}
			for (float t : { -48.0f, 0.0f, 48.0f })
				c.Pole(shed + vec3(-104.0f, t, 91.0f + (t + 48.0f) * 0.41f), shed + vec3(104.0f, t, 91.0f + (t + 48.0f) * 0.41f), 3.2f, 3.0f);
			c.LogPile(shed + vec3(0.0f, -6.0f, 0.0f), vec3(1.0f, 0.0f, 0.0f), 148.0f, 6, 58.0f, OldOak * 1.15f);
			const vec3 a(-112.0f, -80.0f, 80.0f), b(112.0f, -80.0f, 80.0f), d(112.0f, 78.0f, 145.0f), e(-112.0f, 78.0f, 145.0f);
			for (float s : { 1.0f, -1.0f }) // one sees it from below too
				c.Thatch({ shed + a, shed + b, shed + d, shed + e }, Unit(vec3(0.0f, -65.0f, 158.0f)) * s, OldHay * (s > 0.0f ? 1.0f : 0.5f));
		});
		const vec3 block = floor(5985.0f, -7770.0f, z);
		keep(block, 60.0f, 15.0f, 24.0f);
		make(block, wood, Up, false, [=](Craft& c)
		{
			c.Log(block - Up * 6.0f, block + Up * 24.0f, 15.0f, OldOak);
			const vec3 head = block + Up * 27.0f + vec3(3.0f, 1.0f, 0.0f), end = head + vec3(-26.0f, 13.0f, 27.0f); // the axe is still in it
			c.Pole(head, end, 0.75f, 0.9f, Oak);
			c.Beam(head + vec3(-1.0f, 3.0f, 3.0f), head + vec3(4.0f, -2.0f, -6.0f), vec3(0.6f, 0.8f, 0.0f), 6.5f, 1.3f, vec3(0.45f, 0.47f, 0.5f));
			for (int i = 0; i < 12; i++) // split wood around it
			{
				const float a = c.R(0.0f, 6.28f), far = c.R(24.0f, 58.0f), b = c.R(0.0f, 6.28f);
				const vec3 p = block + vec3(std::cos(a) * far, std::sin(a) * far, 3.0f), w(std::cos(b) * 13.0f, std::sin(b) * 13.0f, c.R(-0.5f, 2.0f));
				c.Beam(p - w, p + w, Up, c.R(5.0f, 8.0f), c.R(4.0f, 6.0f), Oak * 1.35f);
			}
			for (int i = 0; i < 70; i++)
			{
				const float a = c.R(0.0f, 6.28f), far = 17.0f + 50.0f * c.R() * c.R();
				const vec3 out = Unit(Scatter(c.Chance) * 0.4f + Up);
				c.Straw(block + vec3(std::cos(a) * far, std::sin(a) * far, 1.2f), Unit(cross(out, Scatter(c.Chance))), out, c.R(2.0f, 5.0f), c.R(1.5f, 3.0f), vec3(0.46f, 0.33f, 0.18f) * c.R(0.7f, 1.1f), 0.6f);
			}
		});

		const vec3 fire = floor(5900.0f, -8220.0f, z);
		keep(fire, 110.0f, 26.0f, 14.0f);
		Fires.push_back(vec4(fire + Up * 6.0f, 3.0f));
		make(fire, rock, Up, false, [=](Craft& c)
		{
			for (int i = 0; i < 11; i++)
			{
				const float a = i * 0.5712f, size = c.R(6.0f, 9.0f);
				c.To.Stone(fire + vec3(std::cos(a) * 27.0f, std::sin(a) * 27.0f, 2.0f), vec3(size, size * 0.8f, size * 0.7f), c.Chance);
			}
			c.Disc(fire + Up * 1.6f, Up, 25.0f, vec3(0.16f, 0.155f, 0.15f), vec3(0.035f), 20);
		});
		make(fire, wood, Up, false, [=](Craft& c)
		{
			for (int i = 0; i < 6; i++)
			{
				const float a = i * 1.0472f + 0.3f;
				const vec3 o(std::cos(a), std::sin(a), 0.0f);
				c.Pole(fire + o * 19.0f + Up * 2.0f, fire - o * 2.0f + Up * 9.0f, 2.6f, 2.0f, Charred);
			}
			const vec3 top = fire + Up * 92.0f;
			for (int k = 0; k < 3; k++)
			{
				const vec3 foot = fire + vec3(std::cos(k * 2.094f + 0.5f), std::sin(k * 2.094f + 0.5f), 0.0f) * 42.0f - Up * 3.0f;
				c.Pole(foot, top + (top - foot) * 0.1f, 2.2f, 1.7f);
			}
			c.Turn({ vec4(top, 0.5f), vec4(fire + Up * 45.0f, 0.5f) }, 4, Plain, Iron);
			c.Turn({ vec4(fire + Up * 19.0f, 3.0f), vec4(fire + Up * 21.0f, 9.0f), vec4(fire + Up * 28.0f, 13.0f), vec4(fire + Up * 36.0f, 12.0f), vec4(fire + Up * 39.0f, 10.5f), vec4(fire + Up * 41.0f, 12.0f), vec4(fire + Up * 40.0f, 9.8f), vec4(fire + Up * 33.0f, 9.5f), vec4(fire + Up * 33.0f, 0.2f) }, 20, Plain, Iron);
			c.Turn({ vec4(fire + Up * 40.0f + vec3(11.0f, 0.0f, 0.0f), 0.5f), vec4(fire + Up * 48.0f, 0.5f), vec4(fire + Up * 40.0f - vec3(11.0f, 0.0f, 0.0f), 0.5f) }, 4, Plain, Iron);
			for (int k = 0; k < 3; k++) // to sit on
			{
				const float a = k * 2.0f + 1.6f;
				const vec3 o(std::cos(a), std::sin(a), 0.0f), s(-o.y, o.x, 0.0f);
				c.Log(fire + o * 82.0f - s * 34.0f + Up * 7.0f, fire + o * 78.0f + s * 36.0f + Up * 7.0f, 10.5f, OldOak);
			}
		});
		for (int k = 0; k < 3; k++)
		{
			const float a = k * 2.0f + 1.6f;
			const vec3 o(std::cos(a), std::sin(a), 0.0f), s(-o.y, o.x, 0.0f);
			for (float d : { -24.0f, 0.0f, 24.0f }) keep(fire + o * 80.0f + s * d, 14.0f, 11.0f, 17.0f);
		}
		for (int k = 0; k < 2; k++) // hides that dry on their frames
		{
			const vec3 foot = floor(5290.0f + 60.0f * k, -8330.0f + 135.0f * k, z), x = Unit(vec3(0.35f + 0.3f * k, 0.9f, 0.0f)), out(x.y, -x.x, 0.0f), up = Unit(Up - out * 0.25f);
			site.Thing = Breaks(Thing::Wood, 30.0f);
			keep(foot, 60.0f);
			for (float s : { -44.0f, 44.0f }) keep(foot + x * s, 14.0f, 7.0f, 96.0f);
			make(foot, wood, Up, false, [=](Craft& c)
			{
				for (float s : { -1.0f, 1.0f })
				{
					c.Pole(foot + x * (s * 46.0f) - up * 5.0f, foot + x * (s * 43.0f) + up * 108.0f, 2.8f, 2.3f);
					c.Pole(foot + x * (s * 38.0f) - out * 44.0f - Up * 2.0f, foot + x * (s * 42.0f) + up * 88.0f, 2.2f, 1.8f);
				}
				for (float h : { 14.0f, 100.0f })
					c.Pole(foot - x * 56.0f + up * h, foot + x * 56.0f + up * (h + 1.5f), 2.4f, 2.1f);
				const vec3 heart = foot + up * 57.0f, tint = k ? vec3(0.30f, 0.20f, 0.115f) : vec3(0.36f, 0.28f, 0.19f);
				const uint32_t first = (uint32_t)c.To.Vertices.size();
				std::vector<vec3> rim;
				for (int i = 0; i <= 5; i++)
					for (int j = 0; j <= 40; j++)
					{
						const float a = 6.2831853f * j / 40.0f, legs = 1.0f + 0.20f * std::pow(std::abs(std::sin(2.0f * a)), 3.0f) - 0.10f * std::pow(std::abs(std::cos(2.0f * a)), 4.0f), r = i / 5.0f * legs;
						const vec3 p = heart + x * (std::cos(a) * r * 34.0f) + up * (std::sin(a) * r * 36.0f) + out * (2.0f * r * std::sin(a * 5.0f) * r);
						c.To.Add(p, out, vec4(tint * (0.8f + 0.25f * NaturalRock::Noise(p * 0.08f) + (i == 5 ? -0.25f : 0.0f)), 0.0f), c.Bare(0.95f));
						if (i == 5 && j % 4 == 0 && j < 40) rim.push_back(p);
					}
				c.To.Lattice(first, 5, 40, 5, 2);
				for (const vec3& p : rim) // laced to the frame
				{
					const vec3 d = p - heart;
					const float reach = std::min(44.0f / std::max(std::abs(dot(d, x)), 0.1f), 43.0f / std::max(std::abs(dot(d, up)), 0.1f));
					c.Turn({ vec4(p, 0.45f), vec4(heart + d * reach, 0.45f) }, 4, Plain, Hemp);
				}
			});
			site.Thing = -1;
		}
		const vec3 pole = floor(6060.0f, -8080.0f, z), hutTop = floor(5560.0f, -8560.0f, z) + Up * 252.0f;
		keep(pole, 30.0f, 6.0f, 190.0f);
		make(pole, wood, Up, false, [=](Craft& c) { c.Pole(pole - Up * 12.0f, pole + Up * 206.0f, 5.0f, 2.8f, OldOak, 0.012f); });
		make(mix(pole, hutTop, 0.5f), nullptr, Up, false, [=](Craft& c) { c.Flags(hutTop, pole + Up * 198.0f, 44.0f); });

		fence(line({ vec3(5120.0f, -8130.0f, z), vec3(5150.0f, -7700.0f, z), vec3(5330.0f, -7480.0f, z), vec3(5700.0f, -7430.0f, z) }, 50.0f), 2, false);
		const vec3 door = middle + front * 250.0f;
		path({ door + front * 40.0f, vec3(6330.0f, -8030.0f, z), vec3(6130.0f, -8140.0f, z), vec3(5990.0f, -8190.0f, z) });
		path({ vec3(5830.0f, -8290.0f, z), vec3(5690.0f, -8500.0f, z) });
		const vec3 wheel = floor(middle.x + side.x * 445.0f + front.x * 60.0f, middle.y + side.y * 445.0f + front.y * 60.0f, z);
		site.Thing = Breaks(Thing::Wood, 20.0f);
		keep(wheel, 50.0f, 16.0f, 50.0f);
		make(wheel, wood, Up, false, [=](Craft& c) { c.Wheel(wheel + Up * 31.0f, Unit(side + Up * 0.38f), 31.0f); });
		site.Thing = -1;
		clutter(5700.0f, -8430.0f, z, 3, 44.0f); clutter(5735.0f, -8455.0f, z, 0, 26.0f); clutter(5720.0f, -8640.0f, z, 4, 22.0f); clutter(5835.0f, -8790.0f, z, 5, 26.0f); clutter(5850.0f, -8765.0f, z, 5, 22.0f);
		clutter(5590.0f, -7830.0f, z, 1, 22.0f); clutter(5575.0f, -7960.0f, z, 0, 25.0f); clutter(6065.0f, -7560.0f, z, 3, 42.0f); clutter(6085.0f, -7600.0f, z, 3, 40.0f);
	}
}
