#include "NaturalCraft.h"

// The insides of the two houses. It is the same room twice: one is lived in, the other was sacked, and then some of the crew hid there.
// A person of the game is 78 units tall: a metre is 43 of them. Around what the map has in it: f = towards the door from the middle of the room, s = to the left of who looks that way, h = above the floor.

void NaturalPlants::Furnish(Site& site, const vec3& middle, const vec3& front, bool lived, UTexture* wood, UTexture* cloth, UTexture* rock)
{
	const vec3 F = front, S(-front.y, front.x, 0.0f);
	auto at = [=](float f, float s, float h) { return middle + F * f + S * s + Up * h; };
	const vec3 timber = lived ? OldOak : OldOak * vec3(0.75f, 0.78f, 0.82f);
	auto make = [&](float f, float s, float h, UTexture* skin, std::function<void(Craft&)> how) { site.Make(at(f, s, h), skin, Up, true, std::move(how)); };
	auto solid = [&](float f, float s, float r, float tall) { Boles.push_back({ at(f, s, -20.0f), r, tall + 20.0f, site.Thing }); };

	auto trunk = [=](Craft& c, const vec3& a, const vec3& b, float r) // to sit on: with its bark, and its years on top
	{
		const vec3 way = Unit(b - a);
		c.Turn({ vec4(a, r * 1.06f), vec4(mix(a, b, 0.3f), r), vec4(mix(a, b, 0.6f), r * 0.98f), vec4(mix(a, b, 0.93f), r), vec4(mix(a, b, 0.985f), r * 0.98f), vec4(b, r * 0.93f) }, 28, vec4(0.0f, 2.0f, c.R(), 1.0f / 105.0f), timber * 0.8f, 1.1f);
		for (int i = 0; i < 22; i++) // a dark line after each pale year, some of them wide and some narrow
			for (float end : { 0.0f, 1.0f })
				c.Disc(mix(a, b, end) + way * ((end * 2.0f - 1.0f) * 0.05f * i), way * (end * 2.0f - 1.0f), r * (0.93f - 0.042f * (i - i % 2 * c.R(0.2f, 0.6f))), (i % 2 ? vec3(0.37f, 0.26f, 0.145f) : vec3(0.31f, 0.21f, 0.115f)) * (c.R(0.92f, 1.06f) * (lived ? 1.0f : 0.6f)), (i % 2 ? vec3(0.35f, 0.24f, 0.135f) : vec3(0.28f, 0.19f, 0.10f)) * (lived ? 1.0f : 0.6f), 28);
	};
	// ---- the room itself
	make(0.0f, 0.0f, 180.0f, wood, [=](Craft& c)
	{
		for (float s = -290.0f; s <= 290.0f; s += 58.0f) // rough poles carry the ceiling
			c.Pole(at(-199.0f, s + c.R(-4.0f, 4.0f), 187.0f), at(183.0f, s + c.R(-4.0f, 4.0f), 187.0f), 6.6f, 5.2f, timber, 0.006f);
		for (float b : { -1.0f, 1.0f })
		{
			c.Pole(at(28.0f, b * 318.0f, 122.0f), at(28.0f, b * 258.0f, 178.0f), 5.2f, 4.6f, timber);
			for (float f : { -184.0f, 168.0f }) // braces of the corner posts
				c.Pole(at(f, b * 304.0f, 128.0f), at(f + (f < 0.0f ? 50.0f : -50.0f), b * 304.0f, 184.0f), 4.6f, 4.2f, timber);
		}
	});
	for (int quarter = 0; quarter < 4; quarter++) // stones that came out of the foot of the walls
	{
		const float a = quarter & 1 ? 1.0f : -1.0f, b = quarter & 2 ? 1.0f : -1.0f;
		make(a * 100.0f, b * 200.0f, 10.0f, rock, [=](Craft& c)
		{
			auto stone = [&](float f, float s) { const float size = c.R(5.0f, 12.0f); c.To.Stone(at(f, s, size * 0.12f), vec3(size, size * 0.8f, size * 0.62f), c.Chance); };
			for (float f = 8.0f; f < 190.0f; f += c.R(11.0f, 24.0f)) stone(a > 0.0f ? std::min(f, 178.0f) : -std::min(f, 194.0f), b * c.R(312.0f, 319.0f));
			for (float s = 100.0f; s < 312.0f; s += c.R(11.0f, 24.0f))
				if (a > 0.0f || s > (b > 0.0f ? 160.0f : 112.0f)) stone(a > 0.0f ? c.R(177.0f, 183.0f) : -c.R(193.0f, 199.0f), b * s);
			if (!lived)
				for (int i = 0; i < 9; i++) // and some that fell from them
				{
					const float size = c.R(2.0f, 6.0f);
					c.To.Stone(at(a * c.R(60.0f, 170.0f), b * c.R(200.0f, 305.0f), size * 0.3f), vec3(size, size * 0.8f, size * 0.7f), c.Chance);
				}
		});
	}
	make(0.0f, 0.0f, 4.0f, nullptr, [=](Craft& c) // straw and dust on the floor
	{
		for (int i = 0; i < (lived ? 170 : 420); i++)
		{
			const float f = c.R(-150.0f, 178.0f), s = c.R(-1.0f, 1.0f);
			const vec3 p = at(f, 305.0f * s * std::sqrt(std::abs(s)), 0.7f), out = Unit(Up + Scatter(c.Chance) * 0.3f);
			c.Straw(p, Unit(cross(out, Scatter(c.Chance))), out, c.R(5.0f, 15.0f), c.R(0.6f, 1.5f), c.StrawColor(lived ? Hay : OldHay * 0.8f), 0.8f);
		}
	});
	const vec3 daylight(0.20f, 0.25f, 0.33f);
	for (float b : { -235.0f, 235.0f }) // the windows one sees from outside
		make(176.0f, b, 76.0f, wood, [=](Craft& c)
		{
			c.Window(at(183.0f, b, 76.0f), F * -1.0f, Up, timber, false);
			for (size_t v = c.To.Vertices.size() - 4; v < c.To.Vertices.size(); v++) c.To.Vertices[v].Color = vec4(daylight, -2.0f); // the dusk through its gaps
			if (!lived)
				for (int i = 0; i < 3; i++) // whoever hid here nailed it up
					c.Beam(at(177.0f, b - 34.0f, 58.0f + 17.0f * i + c.R(-5.0f, 5.0f)), at(176.0f, b + 34.0f, 58.0f + 17.0f * i + c.R(-5.0f, 5.0f)), F * -1.0f, c.R(8.0f, 11.0f), 2.2f, Oak * c.R(0.7f, 1.1f));
		});

	// ---- the table and what one sits on
	make(-8.0f, 224.0f, 40.0f, wood, [=](Craft& c)
	{
		for (int i = 0; i < 7; i++)
		{
			const float f = -62.8f + 18.3f * i;
			c.Beam(at(f, 123.0f + c.R(0.0f, 4.0f), 36.4f), at(f, 319.0f, 36.4f), Up, 17.6f, 1.6f, timber * c.R(0.9f, 1.25f));
		}
		c.Beam(at(-75.0f, 126.3f, 31.5f), at(59.0f, 126.3f, 31.5f), S * -1.0f, 9.0f, 3.0f, timber * 0.9f);
		for (float f : { -73.6f, 57.6f }) c.Beam(at(f, 125.0f, 31.5f), at(f, 319.0f, 31.5f), F * (f < 0.0f ? -1.0f : 1.0f), 9.0f, 3.0f, timber * 0.9f);
	});
	const float stools[3][2] = { { 90.0f, 270.0f }, { -136.0f, 266.0f }, { 4.0f, 96.0f } };
	for (int i = 0; i < (lived ? 3 : 1); i++)
	{
		const vec3 foot = at(stools[i][0], stools[i][1], 0.0f);
		site.Make(foot + Up * 20.0f, wood, Up, true, [=](Craft& c) { trunk(c, foot - Up * 2.0f, foot + Up * 33.8f, 21.5f); });
	}

	// ---- the bed
	{
		const vec3 middleOf = lived ? at(-78.0f, -271.0f, 46.0f) : vec3(6647.0f, -8530.0f, -1184.0f), x = lived ? F : vec3(1.0f, 0.0f, 0.0f), y(-x.y, x.x, 0.0f);
		const float along = 76.0f, across = 41.0f;
		site.Make(middleOf, wood, Up, true, [=](Craft& c)
		{
			for (float a : { -1.0f, 1.0f })
			{
				for (float b : { -1.0f, 1.0f }) // its posts
				{
					const vec3 p = middleOf + x * (a * (along + 3.5f)) + y * (b * (across + 2.5f));
					c.Pole(p - Up * 46.0f, p + Up * (a < 0.0f ? 27.0f : 13.0f), 4.4f, 3.8f, timber * 1.1f, 0.004f);
					c.Ball(p + Up * (a < 0.0f ? 28.0f : 14.0f), 4.4f, vec3(0.13f, 0.085f, 0.05f));
				}
				for (int i = 0; i < (a < 0.0f ? 3 : 2); i++)
					c.Beam(middleOf + x * (a * (along + 3.0f)) - y * across + Up * (9.0f * i - 4.0f + (a < 0.0f ? 5.0f : 0.0f)), middleOf + x * (a * (along + 3.0f)) + y * across + Up * (9.0f * i - 4.0f + (a < 0.0f ? 5.0f : 0.0f)), x * a, 8.4f, 2.6f, timber * c.R(0.95f, 1.2f));
				c.Pole(middleOf - x * along + y * (a * (across + 3.0f)) - Up * 30.0f, middleOf + x * along + y * (a * (across + 3.0f)) - Up * 30.0f, 3.4f, 3.0f, timber, 0.004f);
			}
		});
		site.Make(middleOf + Up * 2.0f, cloth, Up, true, [=](Craft& c)
		{
			const vec3 base = lived ? vec3(0.95f, 0.80f, 0.58f) : vec3(0.42f, 0.46f, 0.44f), dye = lived ? vec3(0.62f, 0.20f, 0.13f) : vec3(0.26f, 0.27f, 0.33f);
			c.Blanket(middleOf + x * 14.0f, x, y, along - 15.0f, across + 0.6f, 25.0f, [=](float s, float t) { const float band = t * 9.0f - std::floor(t * 9.0f); return (band < 0.28f || t > 0.965f || s < 0.03f || s > 0.97f ? dye : band < 0.36f ? dye * 0.45f : base) * (0.85f + 0.15f * std::sin(t * 90.0f)); });
			// Its pillow, with the dent of a head
			const vec3 o = middleOf - x * (along - 14.0f);
			for (float side : { 1.0f, -1.0f })
				c.Fold(12, 16, [=](float s, float t) { const float u = 2.0f * s - 1.0f, v = 2.0f * t - 1.0f, full = std::pow(std::max((1.0f - u * u * u * u) * (1.0f - v * v * v * v), 0.0f), 0.45f), dent = 2.0f * std::exp(-4.0f * (u * u + v * v)); return o + x * (12.0f * u) + y * (0.72f * across * v) + Up * (4.0f + side * (4.6f * full) - (side > 0.0f ? dent : 0.0f)); }, [](float s, float t) { return vec2(s * 0.4f, t * 0.8f); }, [=](float, float) { return lived ? vec3(1.15f, 1.05f, 0.88f) : vec3(0.62f, 0.62f, 0.55f); });
		});
	}

	// ---- the hearth
	if (lived) Fires.push_back(vec4(at(-166.0f, 24.0f, 14.0f), 2.0f));
	make(-120.0f, 24.0f, 12.0f, rock, [=](Craft& c)
	{
		for (float s = -36.0f; s < 90.0f; s += c.R(13.0f, 18.0f)) { const float size = c.R(7.0f, 9.5f); c.To.Stone(at(-74.0f + c.R(-2.0f, 2.0f), s, 2.5f), vec3(size, size * 0.85f, size * 0.72f), c.Chance); }
		for (float s : { -41.0f, 89.0f })
			for (float f = -160.0f; f < -78.0f; f += c.R(13.0f, 18.0f)) { const float size = c.R(6.5f, 9.0f); c.To.Stone(at(f, s + c.R(-1.5f, 1.5f), 2.5f), vec3(size, size * 0.85f, size * 0.72f), c.Chance); }
		c.Disc(at(-166.0f, 24.0f, 8.5f), Up, 27.0f, lived ? vec3(0.20f, 0.19f, 0.18f) : vec3(0.11f), vec3(0.022f), 22);
		for (int i = 0; i < 40; i++) // embers, or coal
		{
			const float a = c.R(0.0f, 6.2831853f), r = 26.0f * std::sqrt(c.R());
			c.Metal = lived && r < 17.0f && c.R() < 0.6f ? 2.0f : 0.0f;
			c.Ball(at(-166.0f + r * std::cos(a) * 0.8f, 24.0f + r * std::sin(a), 9.2f), c.R(0.8f, 2.0f), c.Metal > 0.0f ? vec3(1.5f, 0.27f, 0.04f) * c.R(0.3f, 1.0f) : vec3(0.02f));
		}
		c.Metal = 0.0f;
	});
	make(-140.0f, 24.0f, 60.0f, wood, [=](Craft& c)
	{
		for (int i = 0; i < 6; i++) // logs in the fire, or what is left of them
		{
			const float a = i * 1.0472f + 0.4f;
			c.Pole(at(-166.0f + 21.0f * std::cos(a), 24.0f + 22.0f * std::sin(a), 10.5f), at(-166.0f - 5.0f * std::cos(a), 24.0f - 5.0f * std::sin(a), lived ? 17.0f : 11.5f), 3.1f, 2.2f, Charred * (lived ? 1.6f : 1.0f));
		}
		c.Beam(at(-119.0f, -46.0f, 81.0f), at(-119.0f, 94.0f, 80.0f), F, 15.0f, 7.0f, timber * 1.15f); // the timber over it
		// Its crane, and what hangs from it
		c.Turn({ vec4(at(-124.0f, 66.0f, 10.0f), 1.2f), vec4(at(-124.0f, 66.0f, 66.0f), 1.2f), vec4(at(-128.0f, 62.0f, 68.0f), 1.1f), vec4(at(-138.0f, 42.0f, 66.0f), 1.0f) }, 7, Plain, Iron * 1.4f);
		c.Turn({ vec4(at(-125.0f, 65.0f, 46.0f), 0.8f), vec4(at(-134.0f, 50.0f, 66.0f), 0.8f) }, 6, Plain, Iron * 1.4f);
		const vec3 hook = at(-137.0f, 45.0f, 66.0f);
		c.Turn({ vec4(hook, 0.45f), vec4(hook - Up * 19.0f, 0.45f) }, 5, Plain, Iron);
		c.Turn({ vec4(hook - Up * 41.0f, 0.2f), vec4(hook - Up * 40.0f, 6.0f), vec4(hook - Up * 35.0f, 9.6f), vec4(hook - Up * 30.0f, 9.4f), vec4(hook - Up * 27.5f, 8.0f), vec4(hook - Up * 26.5f, 9.0f), vec4(hook - Up * 27.0f, 7.6f), vec4(hook - Up * 31.0f, 7.4f), vec4(hook - Up * 31.0f, 0.1f) }, 18, Plain, Iron * 1.2f);
		c.Turn({ vec4(hook + S * 8.4f - Up * 27.0f, 0.45f), vec4(hook + S * 5.0f - Up * 21.0f, 0.45f), vec4(hook - Up * 18.6f, 0.45f), vec4(hook - S * 5.0f - Up * 21.0f, 0.45f), vec4(hook - S * 8.4f - Up * 27.0f, 0.45f) }, 5, Plain, Iron);
		// Poker and shovel against the pillar; on the other side a broom
		c.Turn({ vec4(at(-152.0f, -70.0f, 1.0f), 0.45f), vec4(at(-166.0f, -72.0f, 43.0f), 0.45f), vec4(at(-166.0f, -72.0f, 45.0f), 0.9f), vec4(at(-166.0f, -72.0f, 46.0f), 0.2f) }, 7, Plain, Iron * 1.5f);
		c.Pole(at(-154.5f, -84.0f, 11.0f), at(-166.5f, -86.0f, 52.0f), 0.75f, 0.7f, timber * 1.3f);
		c.Beam(at(-151.5f, -83.5f, 1.0f), at(-155.0f, -84.0f, 13.0f), F, 9.0f, 0.5f, vec3(0.3f, 0.31f, 0.33f));
		const vec3 low = at(-148.0f, 118.0f, 13.0f), high = at(-166.0f, 122.0f, 70.0f);
		c.Pole(low, high, 0.8f, 0.7f, timber * 1.2f, 0.01f);
		for (int i = 0; i < 90; i++) { const vec3 out = Unit(Scatter(c.Chance) * vec3(1.0f, 1.0f, 0.1f)); c.Straw(low + Up * 4.0f + out * 1.4f, Unit(low - high + out * 15.0f), out, c.R(12.0f, 16.0f), 1.0f, c.StrawColor(Hay * 0.9f), 0.5f); }
	});

	// ---- a row of pegs beside the door
	make(178.0f, -142.0f, 110.0f, wood, [=](Craft& c)
	{
		const float fall = lived ? 0.0f : 46.0f, high = 90.0f;
		c.Beam(at(181.0f, -88.0f, high), at(181.0f, -196.0f, high - fall), F * -1.0f, 6.0f, 2.0f, timber * 1.1f);
		for (int i = 0; i < 6; i++) { const vec3 p = at(180.5f, -96.0f - 18.0f * i, high - 1.0f - fall * (8.0f + 18.0f * i) / 108.0f); c.Pole(p, p - F * 5.0f + Up * 1.5f, 0.7f, 0.55f, Oak); }
		if (!lived) return;
		c.Turn({ vec4(at(175.5f, -186.0f, high + 1.0f), 0.7f), vec4(at(176.5f, -186.0f, high - 7.0f), 0.75f) }, 7, Craft::Plank(0.5f), Oak); // a sickle
		std::vector<vec4> blade;
		for (int i = 0; i <= 10; i++) blade.push_back(vec4(at(176.5f, -186.0f + 8.0f * std::sin(i * 0.3f), high - 7.0f - 8.0f * (1.0f - std::cos(i * 0.3f))), 0.7f - 0.06f * i));
		c.Turn(blade, 6, Plain, vec3(0.16f, 0.17f, 0.18f));
		for (int turn = 0; turn < 5; turn++) // a coil of rope
		{
			std::vector<vec4> loop;
			for (int i = 0; i <= 20; i++) { const float a = i * 0.314159f; loop.push_back(vec4(at(178.0f - 0.9f * turn, -132.0f + (6.5f + 0.3f * turn) * std::sin(a), high - 8.5f + 9.5f * std::cos(a) + c.R(-0.3f, 0.3f)), 0.5f)); }
			c.Turn(loop, 6, Plain, Hemp * c.R(0.9f, 1.3f));
		}
	});
	make(174.0f, -105.0f, 70.0f, cloth, [=](Craft& c) // a cloak; in the other house a rag
	{
		const float l = lived ? 62.0f : 30.0f;
		c.Fold(16, 28, [=](float s, float t) { const float w = 3.0f + 9.0f * std::min(s * 2.2f, 1.0f), a = 2.0f * t - 1.0f; return at(175.5f - 3.5f * std::sin(t * 17.0f) * std::min(s * 3.0f, 1.0f) - 3.0f * (1.0f - a * a), -105.0f - a * w, 90.0f - l * s * (1.0f - (lived ? 0.03f : 0.3f) * std::sin(t * 23.0f))); }, [](float s, float t) { return vec2(t * 0.7f, s * 1.1f); }, [=](float s, float) { return (lived ? vec3(0.62f, 0.56f, 0.70f) : vec3(0.32f, 0.30f, 0.27f)) * (s > 0.93f && lived ? 1.8f : 1.0f); });
	});
	make(140.0f, 10.0f, 2.0f, nullptr, [=](Craft& c) // a mat of reeds at the door
	{
		const float turn = lived ? 0.0f : 0.35f;
		const vec3 x = Unit(F * std::cos(turn) + S * std::sin(turn)), y = Unit(S * std::cos(turn) - F * std::sin(turn)), o = at(140.0f, 8.0f, 0.9f);
		for (int i = 0; i < 46; i++)
		{
			const float u = -29.0f + 1.28f * i, short0 = lived ? 0.0f : 14.0f * std::max(NaturalRock::Noise(vec3(i * 0.2f, 1.0f, 2.0f)), 0.0f);
			c.Turn({ vec4(o + x * u - y * (38.0f + c.R(-1.5f, 1.5f)), 0.75f), vec4(o + x * u + Up * c.R(0.0f, 0.5f), 0.8f), vec4(o + x * u + y * (38.0f + c.R(-1.5f, 1.5f) - short0), 0.75f) }, 5, Plain, (i / 5 % 3 == 1 ? vec3(0.20f, 0.10f, 0.05f) : Hay) * c.R(0.6f, 0.95f));
		}
		for (float v : { -30.0f, -10.0f, 10.0f, 30.0f }) c.Turn({ vec4(o + x * -30.0f + y * v + Up * 0.6f, 0.45f), vec4(o + x * 30.0f + y * v + Up * 0.6f, 0.45f) }, 4, Plain, Hemp * 0.6f);
	});
	make(-196.0f, 222.0f, 115.0f, cloth, [=](Craft& c) // what hangs over the wood: the sun of the Nali, woven
	{
		const float w = 34.0f, tall = 78.0f;
		c.Fold(66, 60, [=](float s, float t)
		{
			const float torn = lived ? 0.0f : 0.42f * Ramp(0.2f, 0.9f, t) + 0.10f * NaturalRock::Noise(vec3(t * 9.0f, 3.0f, 1.0f)), a = 2.0f * t - 1.0f;
			return at(-196.5f + 1.6f * std::sin(t * 15.0f + s * 2.0f) * s + 0.8f, 222.0f + a * w, 154.0f - tall * s * (1.0f - std::max(torn, 0.0f)));
		}, [](float s, float t) { return vec2(t * 1.1f, s * 1.3f); }, [=](float s, float t)
		{
			const float x = (2.0f * t - 1.0f) * w, y = (s - 0.47f) * tall, r = std::sqrt(x * x + y * y), rim = std::min(w - std::abs(x), std::min(s, 1.0f - s) * tall), ray = std::cos(std::atan2(y, x) * 12.0f);
			vec3 dye(0.60f, 0.16f, 0.10f);
			if (rim < 2.5f) dye = vec3(0.16f, 0.13f, 0.20f);
			else if (rim < 7.5f) dye = std::fmod(std::abs(x + y) + 100.0f, 8.0f) < 4.0f ? vec3(1.25f, 0.85f, 0.32f) : vec3(0.18f, 0.24f, 0.36f);
			else if (r < 9.0f) dye = vec3(1.5f, 1.05f, 0.38f);
			else if (r < 11.0f) dye = vec3(0.20f, 0.10f, 0.08f);
			else if (r < 21.0f + 3.0f * ray && ray > -0.2f) dye = vec3(1.25f, 0.72f, 0.24f);
			return dye * (lived ? 1.0f : 0.5f);
		}, 6);
	});
	make(-190.0f, 222.0f, 150.0f, wood, [=](Craft& c) { c.Pole(at(-195.0f, 182.0f, 154.5f), at(-195.0f, 262.0f, 154.5f), 1.7f, 1.6f, Oak); });

	// ---- a loft over the bed, with steps up to it. Under it there is room for a person, and on it too
	const float deck = 99.0f, edge = -42.0f, brink = -175.0f;
	Blocks.push_back({ at((edge - 199.0f) * 0.5f, (brink - 319.0f) * 0.5f, deck - 3.0f), vec3((edge + 199.0f) * 0.5f, (brink + 319.0f) * 0.5f, 3.0f), std::atan2(F.y, F.x) });
	Boles.push_back({ at(edge - 4.0f, brink - 5.0f, -10.0f), 5.0f, deck + 4.0f, -1 });
	make(-104.0f, -247.0f, 102.0f, wood, [=](Craft& c)
	{
		for (int i = 0; i < 15; i++) { const float f = -199.0f + (edge + 199.0f) * (i + 0.5f) / 15.0f; c.Beam(at(f, -319.0f, deck - 1.3f), at(f, brink + c.R(-1.0f, 3.0f), deck - 1.3f), Up, 12.3f, 2.6f, timber * c.R(1.0f, 1.3f)); }
		for (float f : { -150.0f, -98.0f, edge - 5.0f }) c.Beam(at(f, -319.0f, deck - 5.4f), at(f, brink + 1.0f, deck - 5.4f), F, 5.6f, 5.0f, timber * 0.9f); // on a beam from the wall to a post
		c.Pole(at(-199.0f, brink - 5.0f, deck - 12.0f), at(edge + 3.0f, brink - 5.0f, deck - 12.0f), 4.6f, 4.3f, timber, 0.004f);
		c.Pole(at(edge - 4.0f, brink - 5.0f, -3.0f), at(edge - 4.0f, brink - 5.0f, deck - 8.0f), 4.8f, 4.4f, timber, 0.006f);
		c.Pole(at(edge - 4.0f, brink - 5.0f, deck - 46.0f), at(edge - 36.0f, brink - 5.0f, deck - 14.0f), 2.8f, 2.6f, timber);
	});
	Stairs(site, at(edge + 60.0f, -202.0f, 0.0f), at(edge, -202.0f, deck), 17.0f, timber * 1.15f, wood, true);
	Rail(site, at(-197.0f, brink - 2.0f, deck), at(edge - 2.0f, brink - 2.0f, deck), timber * 1.1f, wood, true);
	Rail(site, at(edge - 2.0f, -227.0f, deck), at(edge - 2.0f, -317.0f, deck), timber * 1.1f, wood, true);

	if (lived)
	{
		const vec3 quilt[2] = { vec3(0.20f, 0.30f, 0.42f), vec3(0.50f, 0.30f, 0.10f) };
		for (int i = 0; i < 2; i++) // where the children sleep
		{
			const vec3 o = at(-76.0f - 59.0f * i, -284.0f, deck);
			site.Make(o + Up * 6.0f, cloth, Up, true, [=, dye = quilt[i]](Craft& c)
			{
				c.Cushion(o, F, S, 27.0f, 15.0f, 6.0f, vec3(0.8f, 0.7f, 0.52f));
				c.Cushion(o - F * 20.0f + Up * 4.6f, F, S, 6.0f, 10.0f, 4.0f, vec3(1.1f, 1.0f, 0.85f));
				c.Blanket(o + F * 6.0f + Up * 4.8f, F, S, 19.0f, 14.6f, 4.0f, [=](float s, float t) { return (int)(s * 9.0f) % 2 == (int)(t * 8.0f) % 2 ? dye : vec3(0.90f, 0.76f, 0.55f); });
			});
		}
		make(-100.0f, -215.0f, deck + 4.0f, nullptr, [=](Craft& c) // and what they play with
		{
			const vec3 m = at(-96.0f, -214.0f, deck + 0.4f);
			c.Mat(m, F, S, 26.0f, 18.0f);
			for (int k = 0; k < 7; k++) { const vec3 b = m - F * (4.0f + 4.2f * (k % 3)) - S * (4.0f + 3.0f * (k / 3)) + Up * (k == 6 ? 4.2f : 1.5f); c.Grain = 0.02f; c.Beam(b - F * 1.4f, b + F * 1.4f, Up, 2.8f, 2.8f, vec3(0.0f)); c.Grain = 0.0f; const vec3 dye = k % 3 == 0 ? vec3(0.42f, 0.09f, 0.06f) : k % 3 == 1 ? vec3(0.10f, 0.19f, 0.30f) : vec3(0.50f, 0.34f, 0.09f); for (size_t v = c.To.Vertices.size() - 24; v < c.To.Vertices.size(); v++) { c.To.Vertices[v].Color = vec4(dye, 0.0f); c.To.Vertices[v].UV = c.Bare(0.9f); } }
		});
		site.Apart(Breaks(Thing::Wood, 8.0f, true), [&] { make(-100.0f, -215.0f, deck + 4.0f, nullptr, [=](Craft& c)
		{
			const vec3 m = at(-96.0f, -214.0f, deck + 0.4f);
			const vec3 top = m + F * 12.0f + S * 6.0f + Up * 1.2f, lean = Unit(Up + F * 0.9f);
			c.Turn({ vec4(top, 0.1f), vec4(top + lean * 1.6f, 2.0f), vec4(top + lean * 2.6f, 2.1f), vec4(top + lean * 3.2f, 0.5f), vec4(top + lean * 5.0f, 0.4f), vec4(top + lean * 5.1f, 0.1f) }, 14, Plain, vec3(0.45f, 0.10f, 0.05f));
		}); });
		site.Apart(Breaks(Thing::Wood, 8.0f, true), [&] { make(-100.0f, -215.0f, deck + 4.0f, nullptr, [=](Craft& c)
		{
			const vec3 m = at(-96.0f, -214.0f, deck + 0.4f);
			c.Ball(m + F * 18.0f - S * 9.0f + Up * 3.6f, 2.9f, vec3(0.44f, 0.30f, 0.16f));
		}); });
		site.Apart(Breaks(Thing::Wood, 8.0f, true), [&] { make(-100.0f, -215.0f, deck + 4.0f, nullptr, [=](Craft& c)
		{
			const vec3 m = at(-96.0f, -214.0f, deck + 0.4f);
			const vec3 h = m - F * 15.0f + S * 10.0f + Up * 1.2f; // a boat with its sail
			c.Fold(8, 10, [=](float s, float t) { const float q = 2.0f * s - 1.0f, e = 2.0f * t - 1.0f; return h + F * (7.5f * q * (1.0f + 0.1f * e * e)) + S * (e * 2.6f * (1.0f - q * q * 0.95f)) + Up * (2.4f * e * e + 1.0f * q * q); }, [&](float, float) { return c.Bare(0.9f); }, [](float, float) { return vec3(0.26f, 0.15f, 0.07f); });
			c.Turn({ vec4(h, 0.3f), vec4(h + Up * 11.0f, 0.22f) }, 5, Plain, vec3(0.26f, 0.15f, 0.07f));
			c.Fold(5, 5, [=](float s, float t) { return h + Up * (10.5f - 7.5f * s) + F * (6.0f * s * (t - 0.35f) * 1.3f) + S * (1.3f * std::sin(3.14f * t) * s); }, [&](float, float) { return c.Bare(1.0f); }, [](float, float) { return vec3(0.55f, 0.50f, 0.40f); }, 5);
		}); });
		site.Thing = Breaks(Thing::Clay, 5.0f, true);
		site.Make(Candles[2], nullptr, Up, true, [=](Craft& c) { c.Candle(Candles[2] - Up * 12.5f, 5.0f, true); });
		site.Thing = -1;
		Blocks.push_back({ at(-103.0f, -309.0f, deck + 7.3f), vec3(6.0f, 6.0f, 7.5f), 0.0f, -1 });
		make(-103.0f, -309.0f, deck + 8.0f, wood, [=](Craft& c) { const vec3 o = at(-103.0f, -309.0f, deck); c.Log(o, o + Up * 15.0f, 8.5f, OldOak); });
		Chest(site, at(-180.0f, -222.0f, deck), S, 16.0f, 8.0f, 13.0f, Oak * 0.75f, wood);
		make(-100.0f, -250.0f, 170.0f, nullptr, [=](Craft& c) { for (int i = 0; i < 6; i++) c.Herbs(at(-186.0f + 24.0f * i, -309.0f + 5.0f * (i % 2), 183.0f), i); });
		// Light for the evening
		for (int i = 0; i < 2; i++)
		{
			const vec3 flame = Candles[i];
			site.Thing = Breaks(Thing::Clay, 5.0f, true);
			site.Make(flame, nullptr, Up, true, [=](Craft& c) { c.Candle(flame - Up * 13.5f, 6.0f, true); });
			site.Thing = -1;
		}
		// The table is laid; the table itself is of the map
		auto dish = [=](Craft& c, float f, float s, float r, const vec3& color) { const vec3 o = at(f, s, 37.2f); c.Turn({ vec4(o, r * 0.5f), vec4(o + Up * 0.8f, r * 0.8f), vec4(o + Up * 1.8f, r), vec4(o + Up * 1.4f, r * 0.9f), vec4(o + Up * 0.7f, r * 0.6f), vec4(o + Up * 0.7f, 0.1f) }, 20, Plain, color, 0.12f); };
		auto bowl = [=](Craft& c, float f, float s, float r, const vec3& color, const vec3& soup) { const vec3 o = at(f, s, 37.2f); c.Turn({ vec4(o, r * 0.45f), vec4(o + Up * (r * 0.3f), r * 0.85f), vec4(o + Up * (r * 0.75f), r), vec4(o + Up * (r * 0.74f), r * 0.88f), vec4(o + Up * (r * 0.5f), r * 0.78f) }, 20, Plain, color, 0.15f); c.Disc(o + Up * (r * 0.52f), Up, r * 0.8f, soup, soup * 0.6f, 18); };
		site.Apart(Breaks(Thing::Clay, 5.0f, true), [&] { make(-48.0f, 158.0f, 39.0f, nullptr, [=](Craft& c)
		{
			bowl(c, -48.0f, 158.0f, 3.5f, vec3(0.20f, 0.11f, 0.055f), vec3(0.22f, 0.10f, 0.03f));
			c.Turn({ vec4(at(-43.5f, 154.0f, 40.9f), 0.22f), vec4(at(-49.0f, 158.8f, 39.0f), 0.25f), vec4(at(-50.0f, 159.6f, 38.8f), 0.6f) }, 6, Plain, vec3(0.22f, 0.13f, 0.07f)); // a spoon in it
		}); });
		site.Apart(Breaks(Thing::Clay, 5.0f, true), [&] { make(-22.0f, 146.0f, 39.0f, nullptr, [=](Craft& c)
		{
			bowl(c, -22.0f, 146.0f, 3.1f, Clay, vec3(0.20f, 0.13f, 0.05f));
		}); });
		site.Apart(Breaks(Thing::Wood, 5.0f, true), [&] { make(-34.0f, 192.0f, 39.0f, nullptr, [=](Craft& c)
		{
			dish(c, -34.0f, 192.0f, 6.6f, vec3(0.24f, 0.15f, 0.08f));
			{
				const vec3 a = at(-39.0f, 189.0f, 40.4f), b = at(-30.0f, 194.5f, 40.4f); // bread, and what was cut from it
				c.Turn({ vec4(a, 0.3f), vec4(mix(a, b, 0.08f), 1.7f), vec4(mix(a, b, 0.3f), 2.6f), vec4(mix(a, b, 0.6f), 2.7f), vec4(mix(a, b, 0.8f), 2.5f), vec4(mix(a, b, 0.801f), 0.1f) }, 14, Plain, vec3(0.42f, 0.21f, 0.075f), 0.25f);
				c.Disc(mix(a, b, 0.805f), Unit(b - a), 2.4f, vec3(0.72f, 0.56f, 0.34f), vec3(0.62f, 0.44f, 0.24f), 14);
				c.Turn({ vec4(at(-25.5f, 199.5f, 37.3f), 0.1f), vec4(at(-25.5f, 199.5f, 37.3f), 2.4f), vec4(at(-25.5f, 199.5f, 38.0f), 2.4f), vec4(at(-25.5f, 199.5f, 38.0f), 0.1f) }, 14, Plain, vec3(0.70f, 0.53f, 0.32f));
			}
		}); });
		for (int i = 0; i < 6; i++) site.Apart(Breaks(Thing::Wood, 5.0f, true), [&] { make(34.0f, 208.0f, 40.0f, nullptr, [=](Craft& c) { c.Ball(at(32.0f + 3.5f * (i % 3) + (i > 3 ? 1.7f : 0.0f), 206.0f + 3.4f * (i / 3), 38.8f + (i == 5 ? 2.3f : 0.0f)), c.R(1.5f, 1.8f), mix(vec3(0.42f, 0.07f, 0.03f), vec3(0.36f, 0.30f, 0.05f), c.R())); }); });
		for (const vec2& p : { vec2(-60.0f, 178.0f), vec2(-6.0f, 206.0f) }) // cups
		site.Apart(Breaks(Thing::Clay, 5.0f, true), [&] { make(p.x, p.y, 39.0f, nullptr, [=](Craft& c)
		{
				const vec3 o = at(p.x, p.y, 37.2f);
				c.Turn({ vec4(o, 1.4f), vec4(o + Up * 2.4f, 1.75f), vec4(o + Up * 4.2f, 1.65f), vec4(o + Up * 4.1f, 1.4f), vec4(o + Up * 2.7f, 1.45f), vec4(o + Up * 2.7f, 0.1f) }, 12, Plain, Clay * c.R(0.6f, 1.0f), 0.05f);
		}); });
		site.Apart(Breaks(Thing::Wood, 5.0f, true), [&] { make(-20.0f, 182.0f, 39.0f, nullptr, [=](Craft& c)
		{
			c.Turn({ vec4(at(-27.0f, 186.0f, 37.6f), 0.4f), vec4(at(-23.0f, 183.0f, 37.6f), 0.45f) }, 6, Plain, vec3(0.16f, 0.09f, 0.05f)); // a knife
			c.Beam(at(-23.0f, 183.0f, 37.5f), at(-16.5f, 178.2f, 37.5f), Up, 1.0f, 0.2f, vec3(0.3f, 0.31f, 0.33f));
		}); });
		site.Skip();
		auto pot = [&](float f, float s, float size, const vec3& tint, int shape) // over the hearth
		{
			site.Thing = Breaks(Thing::Clay, 5.0f, true);
			make(f, s, 95.0f, rock, [=](Craft& c) { c.Pot(at(f, s, 88.0f), size, tint, shape); });
			site.Thing = -1;
		};
		pot(-158.0f, 62.0f, 15.0f, Clay, 0);
		pot(-150.0f, 80.0f, 11.0f, vec3(0.28f, 0.26f, 0.2f), 1);
		pot(-164.0f, 38.0f, 13.0f, Clay * 0.8f, 2);
		site.Thing = -1;
		Chest(site, at(168.0f, 216.0f, 0.0f), S, 24.0f, 11.0f, 18.0f, Oak * 0.65f, wood); // under the window
		// The loom against the wall, with work on it
		site.Thing = Breaks(Thing::Wood, 35.0f);
		make(100.0f, -300.0f, 60.0f, wood, [=](Craft& c)
		{
			for (float f : { 55.0f, 145.0f })
			{
				c.Pole(at(f, -292.0f, -2.0f), at(f, -312.0f, 116.0f), 3.6f, 3.0f, OldOak * 1.2f, 0.006f);
				c.Pole(at(f, -309.0f, 62.0f), at(f, -293.0f, 66.0f), 1.6f, 1.4f, OldOak * 1.2f);
			}
			c.Pole(at(44.0f, -308.0f, 111.0f), at(156.0f, -308.0f, 111.0f), 3.6f, 3.4f, OldOak * 1.3f, 0.004f);
			c.Pole(at(48.0f, -292.5f, 66.5f), at(152.0f, -292.5f, 66.5f), 1.5f, 1.4f, Oak);
			c.Pole(at(50.0f, -298.5f, 30.0f), at(150.0f, -298.5f, 30.0f), 1.7f, 1.6f, OldOak * 1.3f);
			for (int i = 0; i < 44; i++)
			{
				const float f = 64.0f + 72.0f * i / 43.0f, low = 13.0f + c.R(-1.5f, 1.5f), away = i % 2 ? 0.0f : 3.5f;
				c.Turn({ vec4(at(f, -304.5f, 109.0f), 0.17f), vec4(at(f, -298.0f + away, 66.0f), 0.17f), vec4(at(f, -296.5f + away * 0.4f, low), 0.17f) }, 3, Plain, vec3(0.50f, 0.44f, 0.33f));
				if (i % 3 == 1) c.Turn({ vec4(at(f, -296.5f, low + 0.6f), 0.3f), vec4(at(f, -296.5f, low), 1.1f), vec4(at(f, -296.5f, low - 1.8f), 1.6f), vec4(at(f, -296.5f, low - 3.2f), 1.1f), vec4(at(f, -296.5f, low - 3.5f), 0.1f) }, 9, Plain, Clay * c.R(0.6f, 1.1f));
			}
		});
		make(100.0f, -300.0f, 88.0f, cloth, [=](Craft& c)
		{
			c.Fold(44, 72, [=](float s, float t) { return at(136.0f - 72.0f * t, -305.0f + 5.2f * s + 0.5f * std::sin(t * 40.0f) * s, 110.0f - 36.0f * s - 0.8f * std::sin(t * 9.0f) * s); }, [](float s, float t) { return vec2(t * 1.3f, s * 0.8f); }, [](float s, float t)
			{
				const float x = t * 72.0f, y = s * 36.0f, zig = std::abs(std::fmod(x, 12.0f) - 6.0f);
				if (std::min(x, 72.0f - x) < 2.0f) return vec3(0.20f, 0.16f, 0.24f);
				const float row = std::fmod(y + (std::fmod(y, 18.0f) < 9.0f ? zig * 0.7f : 0.0f), 9.0f);
				return row < 2.0f ? vec3(1.25f, 0.85f, 0.32f) : row < 4.0f ? vec3(0.62f, 0.17f, 0.11f) : row < 5.2f ? vec3(0.18f, 0.25f, 0.38f) : vec3(1.0f, 0.86f, 0.62f);
			}, 4);
		});
		site.Thing = -1;
		// Sacks, and a basket of roots
		for (const vec3& p : { vec3(166.0f, -292.0f, 10.8f), vec3(165.0f, -269.0f, 9.6f) })
			site.Apart(Breaks(Thing::Wood, 1e5f, true), [&]
			{
				solid(p.x, p.y, p.z - 0.7f, 20.0f);
				make(p.x, p.y, 14.0f, cloth, [=](Craft& c)
				{
					const vec3 foot = at(p.x, p.y, 0.0f), lean = Unit(Up + F * 0.18f);
					const float r = p.z;
					c.Turn({ vec4(foot, r * 0.7f), vec4(foot + lean * (r * 0.15f), r), vec4(foot + lean * (r * 0.9f), r * 1.06f), vec4(foot + lean * (r * 1.6f), r * 0.8f), vec4(foot + lean * (r * 2.0f), r * 0.32f), vec4(foot + lean * (r * 2.12f), r * 0.28f), vec4(foot + lean * (r * 2.5f), r * 0.52f), vec4(foot + lean * (r * 2.45f), r * 0.1f) }, 18, vec4(0.0f, 1.0f, 0.0f, 0.012f), vec3(1.0f, 0.85f, 0.62f), 1.6f);
					c.Turn({ vec4(foot + lean * (r * 2.0f), r * 0.36f), vec4(foot + lean * (r * 2.1f), r * 0.36f) }, 10, Plain, Hemp * 0.7f);
				});
			});
		site.Skip();
		site.Thing = Breaks(Thing::Wood, 8.0f, true);
		make(166.0f, -128.0f, 10.0f, nullptr, [=](Craft& c)
		{
			const vec3 foot = at(166.0f, -128.0f, 0.0f);
			for (int i = 0; i < 9; i++) // round after round of willow
			{
				std::vector<vec4> ring;
				const float r = 6.6f + 2.6f * std::sin(i * 0.2f);
				for (int k = 0; k <= 24; k++) { const float a = k * 0.2617994f; ring.push_back(vec4(foot + vec3(std::cos(a), std::sin(a), 0.0f) * (r + (k + i) % 2 * 0.7f) + Up * (0.7f + 1.15f * i), 0.7f)); }
				c.Turn(ring, 5, Plain, Hemp * c.R(0.75f, 1.2f));
			}
			std::vector<vec4> grip;
			for (int k = 0; k <= 12; k++) { const float a = 0.2617994f * k; grip.push_back(vec4(foot + S * (8.9f * std::cos(a)) + Up * (10.0f + 10.0f * std::sin(a)), 0.6f)); }
			c.Turn(grip, 6, Plain, Hemp);
			for (int i = 0; i < 16; i++) { const float a = c.R(0.0f, 6.28f), r = 6.3f * std::sqrt(c.R()); c.Ball(foot + vec3(std::cos(a) * r, std::sin(a) * r, 9.5f + 2.0f * c.R() - r * 0.2f), c.R(1.3f, 2.0f), mix(vec3(0.36f, 0.20f, 0.09f), vec3(0.30f, 0.09f, 0.10f), c.R())); }
		});
		site.Thing = -1;
		for (float s : { 108.0f, 128.0f, -96.0f }) // onions hang from the beam
			make(9.0f, s, 160.0f, nullptr, [=](Craft& c)
			{
				const vec3 top = at(10.0f, s, 180.0f);
				c.Turn({ vec4(top, 0.5f), vec4(top - Up * 36.0f, 0.3f) }, 5, Plain, Hemp);
				for (int i = 0; i < 20; i++) c.Ball(top - Up * (12.0f + 1.25f * i) + vec3(std::cos(i * 2.4f), std::sin(i * 2.4f), 0.0f) * 1.6f, c.R(1.2f, 1.7f), mix(vec3(0.42f, 0.20f, 0.06f), vec3(0.45f, 0.38f, 0.28f), i % 4 == 0 ? 1.0f : 0.3f * c.R()));
			});
		return;
	}

	// ---- the other house: what was left behind, and who came after
	Chest(site, at(-176.0f, -262.0f, deck), S, 16.0f, 8.0f, 13.0f, OldOak * 0.8f, wood);
	make(-100.0f, -285.0f, deck + 4.0f, cloth, [=](Craft& c) // one kept watch up here, and slept little
	{
		c.Cushion(at(-92.0f, -290.0f, deck), F, S, 41.0f, 15.0f, 5.0f, vec3(0.36f, 0.50f, 0.58f));
		c.Cushion(at(-122.0f, -291.0f, deck + 4.0f), F, S, 7.0f, 11.0f, 5.0f, vec3(0.50f, 0.48f, 0.42f));
		c.Blanket(at(-76.0f, -288.0f, deck + 3.5f), Unit(F + S * 0.16f), Unit(S - F * 0.16f), 24.0f, 14.0f, 3.5f, [](float, float t) { return (t > 0.9f ? vec3(0.7f, 0.55f, 0.35f) : vec3(0.30f, 0.34f, 0.28f)); });
	});
	make(-100.0f, -230.0f, deck + 4.0f, nullptr, [=](Craft& c)
	{
		for (int i = 0; i < 9; i++) // what he lived on
		{
			const vec3 p = at(-62.0f - 6.5f * (i % 5) + c.R(-2.0f, 2.0f), -252.0f - 6.0f * (i / 5) + c.R(-2.0f, 2.0f), deck);
			const vec3 way = i % 3 == 1 ? Unit(Scatter(c.Chance) * vec3(1.0f, 1.0f, 0.0f)) : Up, o = p + (i % 3 == 1 ? Up * 1.7f : vec3(0.0f));
			c.Turn({ vec4(o, 0.1f), vec4(o, 1.7f), vec4(o + way * 4.5f, 1.7f), vec4(o + way * 4.4f, 1.5f), vec4(o + way * 0.9f, 1.5f), vec4(o + way * 0.9f, 0.1f) }, 12, Plain, i % 2 ? vec3(0.26f, 0.07f, 0.04f) : vec3(0.10f, 0.15f, 0.20f));
		}
		for (int i = 0; i < 17; i++) { const float f = -146.0f + 3.1f * i + (i / 5) * 3.5f; const bool across = i % 5 == 4; c.Turn({ vec4(at(across ? f - 14.0f : f, -318.0f, deck + (across ? 43.0f : 49.0f)), 0.28f), vec4(at(across ? f + 1.0f : f + c.R(-0.7f, 0.7f), -318.0f, deck + (across ? 48.5f : 42.0f)), 0.22f) }, 4, Plain, vec3(0.26f, 0.26f, 0.24f)); } // the days, scratched in the wall
		c.Candle(at(-146.0f, -300.0f, deck), 1.6f, false);
	});
	site.Apart(Breaks(Thing::Wood, 45.0f, true), [&] { make(-13.0f, 87.0f, 20.0f, wood, [=](Craft& c) { trunk(c, at(-26.0f, 74.0f, 19.0f), at(0.0f, 100.0f, 19.0f), 19.5f); }); }); // a stool that was kicked over
	site.Thing = Breaks(Thing::Wood, 30.0f);
	make(66.0f, 310.0f, 70.0f, wood, [=](Craft& c)
	{
		c.Beam(at(146.0f, 313.0f, 64.0f), at(-14.0f, 313.0f, 64.0f), Up, 13.0f, 1.8f, timber);
		for (float f : { 6.0f, 126.0f }) c.Beam(at(f, 317.0f, 53.0f), at(f, 308.0f, 63.0f), F, 3.0f, 3.0f, timber * 0.8f);
		c.Beam(at(146.0f, 313.0f, 90.0f), at(16.0f, 296.0f, 3.0f), Unit(Up + F * 0.7f), 13.0f, 1.8f, timber * 0.9f); // this one came down
		for (int i = 0; i < 7; i++) c.Beam(at(c.R(-120.0f, -40.0f), c.R(250.0f, 300.0f), 2.0f + i), at(c.R(-190.0f, -120.0f), c.R(200.0f, 300.0f), 2.0f + c.R(0.0f, 14.0f)), Unit(Up + Scatter(c.Chance) * 0.4f), c.R(5.0f, 10.0f), 2.2f, timber * c.R(0.7f, 1.1f));
	});
	site.Thing = -1;
	auto shards = [&](float f, float s, float h, float spread, int count)
	{
		make(f, s, h + 4.0f, nullptr, [=](Craft& c)
		{
			for (int i = 0; i < count; i++)
			{
				const float a = c.R(0.0f, 6.28f), r = spread * c.R(), size = c.R(1.8f, 5.5f), bend = c.R(0.5f, 1.1f), u = c.R(0.5f, 1.0f), v = c.R(0.5f, 1.0f);
				const vec3 n = Unit(Up * (c.R() < 0.4f ? -1.0f : 1.0f) + Scatter(c.Chance) * 0.7f), x = Unit(cross(n, Scatter(c.Chance))), y = cross(n, x), o = at(f, s, h + size * 0.35f) + vec3(std::cos(a), std::sin(a), 0.0f) * r;
				const vec3 color = mix(Clay, vec3(0.28f, 0.24f, 0.18f), std::floor(c.R(0.0f, 2.99f)) * 0.5f) * c.R(0.6f, 1.0f);
				c.Fold(3, 3, [=](float p, float q) { const float b = (p * 2.0f - 1.0f) * bend, w = 2.0f * q - 1.0f; return o + x * (size * std::sin(b) * (1.0f - 0.5f * u * q)) + y * (size * w * (1.0f - 0.45f * v * p)) + n * (size * (std::cos(b) - 1.0f)); }, [&](float, float) { return c.Bare(0.85f); }, [=](float, float) { return color; }, 3);
			}
		});
	};
	shards(64.0f, 286.0f, 0.0f, 34.0f, 34);
	shards(-134.0f, 60.0f, 8.0f, 20.0f, 12);
	shards(24.0f, 236.0f, 37.2f, 14.0f, 9);
	site.Apart(Breaks(Thing::Clay, 5.0f, true), [&] { make(118.0f, 312.0f, 70.0f, rock, [=](Craft& c)
	{
		c.Pot(at(118.0f, 312.0f, 65.0f), 12.0f, Clay, 0);
	}); });
	site.Apart(Breaks(Thing::Clay, 5.0f, true), [&] { make(94.0f, 313.0f, 70.0f, rock, [=](Craft& c)
	{
		c.Pot(at(94.0f, 313.0f, 65.0f), 9.0f, vec3(0.28f, 0.26f, 0.2f), 1);
	}); });
	site.Apart(Breaks(Thing::Clay, 5.0f, true), [&] { make(-160.0f, 60.0f, 94.0f, rock, [=](Craft& c)
	{
		c.Pot(at(-160.0f, 60.0f, 88.0f), 14.0f, Clay * 0.7f, 2);
	}); });
	site.Apart(Breaks(Thing::Clay, 5.0f, true), [&] { make(34.0f, 265.0f, 6.0f, rock, [=](Craft& c)
	{
		const vec3 o = at(30.0f, 262.0f, 6.0f), x = Unit(F + S * 0.6f); // one that rolled away whole
		c.Turn({ vec4(o, 3.6f), vec4(o + x * 2.0f, 5.6f), vec4(o + x * 6.0f, 7.0f), vec4(o + x * 10.0f, 5.6f), vec4(o + x * 12.5f, 3.4f), vec4(o + x * 14.0f, 4.2f), vec4(o + x * 13.6f, 3.3f), vec4(o + x * 8.0f, 2.6f) }, 16, vec4(0.0f, 1.0f, 0.0f, 0.011f), Clay * 4.0f, 0.3f);
	}); });
	site.Skip();
	const float webs[4][5] = { { -199.0f, 319.0f, 1.0f, -1.0f, 46.0f }, { 183.0f, 319.0f, -1.0f, -1.0f, 52.0f }, { 183.0f, -319.0f, -1.0f, 1.0f, 40.0f }, { -199.0f, -319.0f, 1.0f, 1.0f, 50.0f } };
	for (const auto& web : webs) // spiders took the corners
		make(web[0] + web[2] * 20.0f, web[1] + web[3] * 20.0f, 165.0f, nullptr, [=](Craft& c)
		{
			const vec3 heart = at(web[0] + web[2] * 7.0f, web[1] + web[3] * 7.0f, 176.0f);
			std::vector<vec3> ends;
			for (int i = 0; i <= 7; i++) { const float a = i / 7.0f; ends.push_back(at(web[0] + web[2] * (1.0f + web[4] * (1.0f - a)), web[1] + web[3] * (1.0f + web[4] * a), 188.0f - web[4] * 1.1f * std::sin(3.14159f * a) * c.R(0.8f, 1.1f))); }
			const vec3 silk(0.30f, 0.32f, 0.34f);
			for (const vec3& e : ends) c.Turn({ vec4(heart, 0.13f), vec4(mix(heart, e, 0.5f) - Up * 0.8f, 0.12f), vec4(e, 0.13f) }, 3, Plain, silk, 0.0f, 1.0f);
			for (float r = 0.16f; r < 0.95f; r += 0.11f)
				for (size_t i = 0; i + 1 < ends.size(); i++)
				{
					if (c.R() < 0.12f) continue;
					const vec3 a = mix(heart, ends[i], r), b = mix(heart, ends[i + 1], r);
					c.Turn({ vec4(a, 0.09f), vec4(mix(mix(a, b, 0.5f), heart, 0.05f) - Up * (1.4f * r), 0.09f), vec4(b, 0.09f) }, 3, Plain, silk, 0.0f, 1.0f);
				}
		});
	// Somebody of the crew slept here
	make(158.0f, -140.0f, 4.0f, cloth, [=](Craft& c)
	{
		c.Fold(16, 34, [=](float s, float t) { const float u = 2.0f * s - 1.0f, v = 2.0f * t - 1.0f, quilt = std::abs(std::sin(t * 31.4159f)), body = std::pow(std::max(1.0f - u * u * u * u, 0.0f), 0.5f) * std::pow(std::max(1.0f - std::pow(std::abs(v), 8.0f), 0.0f), 0.5f); return at(156.0f + 15.0f * u + 4.0f * std::sin(t * 2.6f), -138.0f + 46.0f * v, 0.4f + body * (3.0f + 1.7f * quilt + 1.0f * NaturalRock::Noise(vec3(s * 3.0f, t * 6.0f, 1.0f)))); }, [](float s, float t) { return vec2(s * 0.6f, t * 1.6f); }, [](float s, float t) { return (std::abs(s - 0.62f) < 0.03f ? vec3(0.55f, 0.55f, 0.5f) : t > 0.86f ? vec3(0.9f, 0.7f, 0.5f) : vec3(0.42f, 0.62f, 0.72f)) * (0.7f + 0.3f * std::abs(std::sin(t * 31.4159f))); });
		const vec3 a = at(152.0f, -87.0f, 5.0f), b = at(174.0f, -85.0f, 5.0f); // a jacket, rolled up for a pillow
		c.Turn({ vec4(a, 0.2f), vec4(a + F * 0.6f, 4.2f), vec4(mix(a, b, 0.5f), 5.2f), vec4(b - F * 0.6f, 4.4f), vec4(b, 0.2f) }, 16, vec4(0.0f, 1.0f, 0.0f, 0.02f), vec3(0.42f, 0.30f, 0.22f), 0.9f);
	});
	make(130.0f, -170.0f, 8.0f, nullptr, [=](Craft& c)
	{
		// The lamp they carried here runs on this
		const vec3 box = at(162.0f, -236.0f, 0.0f), x = Unit(S + F * 0.3f), y = cross(Up, x);
		c.Frame(box + Up * 14.0f, x, y, 13.0f, 8.0f, 2.0f, { vec2(0.0f, -14.0f), vec2(0.0f, -1.2f), vec2(-1.2f, 0.0f), vec2(-7.9f, 0.0f) }, vec3(0.055f, 0.065f, 0.05f), 0.0f, 3);
		c.Frame(box + Up * 14.0f, x, y, 13.0f, 8.0f, 2.0f, { vec2(0.3f, -7.0f), vec2(0.5f, -6.5f), vec2(0.5f, -4.5f), vec2(0.3f, -4.0f) }, vec3(0.34f, 0.25f, 0.03f), 0.0f, 3);
		c.Turn({ vec4(box + x * 6.0f + Up * 14.0f, 1.1f), vec4(box + x * 6.0f + Up * 16.0f, 1.1f), vec4(box + x * 6.0f + Up * 16.1f, 0.1f) }, 8, Plain, vec3(0.30f, 0.10f, 0.05f));
		c.Metal = 2.0f;
		c.Ball(box - x * 8.0f + Up * 14.4f, 0.9f, vec3(0.3f, 2.4f, 0.5f));
		c.Metal = 0.0f;
		const vec3 lamp = at(116.0f, -216.0f, 31.0f);
		c.Turn({ vec4(box + x * 6.0f + Up * 16.0f, 0.75f), vec4(box + x * 9.0f + Up * 19.0f, 0.75f), vec4(box - y * 14.0f + x * 10.0f + Up * 1.0f, 0.75f), vec4(at(150.0f, -204.0f, 0.8f), 0.75f), vec4(at(142.0f, -218.0f, 0.8f), 0.75f), vec4(at(134.0f, -210.0f, 1.2f), 0.75f), vec4(lamp + F * 17.0f - Up * 4.0f, 0.75f) }, 6, Plain, vec3(0.013f));
		for (int i = 0; i < 6; i++) // tins, empty by now
		{
			const vec3 p = at(134.0f - 9.0f * (i % 3) + c.R(-3.0f, 3.0f), -120.0f - 11.0f * (i / 3) + c.R(-3.0f, 3.0f), 0.0f);
			const vec3 way = i % 3 == 1 ? Unit(Scatter(c.Chance) * vec3(1.0f, 1.0f, 0.0f)) : Up, o = p + (i % 3 == 1 ? Up * 1.7f : vec3(0.0f)), label = i % 2 ? vec3(0.26f, 0.07f, 0.04f) : vec3(0.10f, 0.15f, 0.20f);
			c.Turn({ vec4(o, 0.1f), vec4(o, 1.7f), vec4(o + way * 0.6f, 1.7f) }, 14, Plain, vec3(0.20f, 0.20f, 0.19f));
			c.Turn({ vec4(o + way * 0.6f, 1.73f), vec4(o + way * 3.8f, 1.73f) }, 14, Plain, label);
			c.Turn({ vec4(o + way * 3.8f, 1.7f), vec4(o + way * 4.5f, 1.7f), vec4(o + way * 4.4f, 1.5f), vec4(o + way * 0.9f, 1.5f), vec4(o + way * 0.9f, 0.1f) }, 14, Plain, vec3(0.20f, 0.20f, 0.19f));
		}
		c.Fold(6, 10, [=](float s, float t) { return at(-52.0f + 26.0f * s, 196.0f + 38.0f * t, 37.6f + 1.3f * std::pow(std::abs(2.0f * t - 1.0f), 3.0f) + 0.5f * std::abs(std::sin(t * 9.42f))); }, [&](float, float) { return c.Bare(0.95f); }, [](float, float) { return vec3(0.42f, 0.38f, 0.28f); }, 2); // a map drawn by hand
		for (int i = 0; i < 9; i++)
		{
			std::vector<vec4> stroke;
			vec3 p = at(c.R(-49.0f, -30.0f), c.R(200.0f, 226.0f), 39.0f);
			for (int k = 0; k < 4; k++) { stroke.push_back(vec4(p, 0.22f)); p += F * c.R(-4.0f, 4.0f) + S * c.R(-1.0f, 6.0f); }
			c.Turn(stroke, 3, Plain, i % 3 ? vec3(0.03f, 0.03f, 0.05f) : vec3(0.30f, 0.03f, 0.02f));
		}
	});
	make(-140.0f, -24.0f, 92.0f, nullptr, [=](Craft& c) { c.Candle(at(-150.0f, -24.0f, 88.0f), 2.2f, false); c.Candle(at(20.0f, 206.0f, 37.2f), 1.8f, false); });
}
