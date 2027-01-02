#include "NaturalCraft.h"

// Stretches of the real walls that an explosion can knock through, in the few spots chosen here: where there is something to see on both sides, and
// no door, secret or way of a creature depends on the wall. The map itself stays as it is. The faces of the wall get a second version with the hole
// cut out of it, its stones are a Thing like any other (NaturalBreak.cpp), and whatever asks the map where it is solid asks here as well.

struct WeakSpot { vec3 At, Out; }; // on the floor inside, less than 60 from the wall, and the way out
static const WeakSpot WeakSpots[] =
{
	{ vec3(2750.0f, -12270.0f, -5742.0f), vec3(1.0f, 0.0f, 0.0f) },      // the lower house, between the hearth and the bed
	{ vec3(6818.0f, -8471.0f, -1230.0f), vec3(0.883f, -0.469f, 0.0f) },  // the upper one, the blind side
	{ vec3(2686.0f, -12718.0f, -5742.0f), vec3(0.0f, -1.0f, 0.0f) },     // the lower house, the back, at the end of the table
	{ vec3(2585.0f, -12138.0f, -5742.0f), vec3(0.0f, 1.0f, 0.0f) },      // and the side towards the lake, by the chest
	{ vec3(6636.0f, -8620.0f, -1230.0f), vec3(-0.471f, -0.882f, 0.0f) }, // the upper one, the back, at the foot of the bed
};

vec3 NaturalPlants::Hole::In(const vec3& p) const
{
	const vec3 d = p - Foot;
	return vec3(dot(d, Along), dot(d, Out), d.z);
}

bool NaturalPlants::Hole::Holds(const vec3& p, float margin) const
{
	const vec3 at = In(p);
	return at.y > -margin && at.y < FarAt(at.z) + margin && std::any_of(Rows.begin(), Rows.end(), [&](const vec4& row) { return at.z > row.x && at.z <= row.y && at.x > row.z && at.x < row.w; });
}

// The inside of the wall all around the hole: four corners each. back = how far into the wall
std::vector<std::array<vec3, 4>> NaturalPlants::Hole::Lining(float back) const
{
	std::vector<std::array<vec3, 4>> sides;
	std::vector<vec2> path;
	for (const vec4& row : Rows) { path.push_back(vec2(row.w + back, row.x)); path.push_back(vec2(row.w + back, row.y + (&row == &Rows.back() ? back : 0.0f))); }
	for (size_t i = Rows.size(); i-- > 0;) { path.push_back(vec2(Rows[i].z - back, Rows[i].y + (i + 1 == Rows.size() ? back : 0.0f))); path.push_back(vec2(Rows[i].z - back, Rows[i].x)); }
	for (size_t i = 0; i < path.size(); i++)
	{
		const vec2 a = path[i], b = path[(i + 1) % path.size()];
		if (length(a - b) > 0.01f)
			sides.push_back({ At(a.x, 0.0f, a.y), At(b.x, 0.0f, b.y), At(b.x, FarAt(b.y), b.y), At(a.x, FarAt(a.y), a.y) });
	}
	return sides;
}

// The same surface without what lies in the hole
static std::vector<uint32_t> Cut(TerrainRefine::Patch& patch, const NaturalPlants::Hole& hole)
{
	std::vector<uint32_t> kept;
	auto at = [&](uint32_t i) { const vec3 p = hole.In(patch.Flat[i]); return vec2(p.x, p.z); };
	auto between = [&](uint32_t a, uint32_t b, float t)
	{
		patch.Flat.push_back(mix(patch.Flat[a], patch.Flat[b], t));
		patch.Curved.push_back(mix(patch.Curved[a], patch.Curved[b], t));
		patch.Normals.push_back(vec4(Unit(mix(patch.Normals[a].xyz(), patch.Normals[b].xyz(), t)), mix(patch.Normals[a].w, patch.Normals[b].w, t)));
		patch.Weights.push_back(mix(patch.Weights[a], patch.Weights[b], t));
		return (uint32_t)patch.Flat.size() - 1;
	};
	for (size_t t = 0; t + 2 < patch.Indices.size(); t += 3)
	{
		std::vector<std::vector<uint32_t>> pieces = { { patch.Indices[t], patch.Indices[t + 1], patch.Indices[t + 2] } }, rest;
		for (const vec4& row : hole.Rows)
		{
			const vec3 sides[4] = { vec3(1.0f, 0.0f, row.w), vec3(-1.0f, 0.0f, -row.z), vec3(0.0f, 1.0f, row.y), vec3(0.0f, -1.0f, -row.x) }; // inside of each: x * p.x + y * p.y < z
			rest.clear();
			for (std::vector<uint32_t>& piece : pieces)
			{
				if (std::any_of(sides, sides + 4, [&](const vec3& s) { return std::all_of(piece.begin(), piece.end(), [&](uint32_t i) { const vec2 p = at(i); return s.x * p.x + s.y * p.y > s.z - 0.001f; }); }))
				{
					rest.push_back(std::move(piece));
					continue;
				}
				for (const vec3& s : sides)
				{
					std::vector<uint32_t> in, out;
					for (size_t i = 0; i < piece.size(); i++)
					{
						const uint32_t a = piece[i], b = piece[(i + 1) % piece.size()];
						const vec2 pa = at(a), pb = at(b);
						const float da = s.x * pa.x + s.y * pa.y - s.z, db = s.x * pb.x + s.y * pb.y - s.z;
						(da > 0.0f ? out : in).push_back(a);
						if ((da > 0.0f) != (db > 0.0f))
						{
							const uint32_t m = between(a, b, da / (da - db));
							in.push_back(m);
							out.push_back(m);
						}
					}
					if (out.size() > 2) rest.push_back(std::move(out));
					piece = std::move(in);
					if (piece.size() < 3) break;
				}
			}
			pieces.swap(rest);
		}
		for (const std::vector<uint32_t>& piece : pieces)
			for (size_t i = 2; i < piece.size(); i++)
				kept.insert(kept.end(), { piece[0], piece[i - 1], piece[i] });
	}
	return kept;
}

// Before anything is put up in the houses: what climbs their walls keeps off these spots
void NaturalPlants::Weaken(const TerrainRefine& terrain, Site& site)
{
	for (const WeakSpot& spot : WeakSpots)
	{
		uint32_t chance = 4242 + (uint32_t)Holes.size();
		auto random = [&](float lo, float hi) { return lo + (hi - lo) * Random(chance); };
		Hole hole;
		hole.Out = Unit(spot.Out);
		hole.Along = vec3(hole.Out.y, -hole.Out.x, 0.0f); // Along x Out = Up
		TerrainRefine::Hit inner, low, high;
		if (!terrain.Trace(spot.At + Up * 50.0f, hole.Out, 60.0f, inner) || !terrain.Trace(spot.At + Up * 6.0f + hole.Out * 260.0f, hole.Out * -1.0f, 259.0f, low) || !terrain.Trace(spot.At + Up * 100.0f + hole.Out * 260.0f, hole.Out * -1.0f, 259.0f, high))
			continue;
		hole.Foot = spot.At + hole.Out * inner.Distance;
		const float at6 = 260.0f - low.Distance - inner.Distance, at100 = 260.0f - high.Distance - inner.Distance;
		hole.Slope = (at100 - at6) / 94.0f;
		hole.Far = at6 - 6.0f * hole.Slope;
		hole.Deep = std::max(hole.FarAt(0.0f), hole.FarAt(130.0f));
		if (hole.Deep > 110.0f || std::min(hole.FarAt(0.0f), hole.FarAt(130.0f)) < 12.0f) // another map
			continue;
		for (float z = 0.0f; z < 112.0f;)
		{
			const float h = random(12.0f, 18.0f), up = std::max(z + h * 0.5f - 78.0f, 0.0f) / 46.0f, half = hole.Half * std::sqrt(std::max(1.0f - up * up, 0.08f));
			hole.Rows.push_back(vec4(z, z + h, -half - random(3.0f, 13.0f), half + random(3.0f, 13.0f)));
			z += h;
		}
		for (const auto& [node, patch] : terrain.Patches)
		{
			const vec3 n(node->PlaneX, node->PlaneY, node->PlaneZ);
			if (patch->Rock || std::abs(dot(n, hole.Out)) < 0.6f || !std::any_of(patch->Flat.begin(), patch->Flat.end(), [&](const vec3& p) { const vec3 at = hole.In(p); return at.y > -2.0f && at.y < hole.Deep + 2.0f && std::abs(at.x) < 700.0f && std::abs(at.z) < 400.0f; }))
				continue;
			const size_t before = patch->Flat.size();
			std::vector<uint32_t> cut = Cut(*patch, hole);
			if (patch->Flat.size() == before && cut.size() == patch->Indices.size())
				continue;
			patch->Cut = std::move(cut);
			hole.Faces.push_back(node);
		}
		if (hole.Faces.size() < 2)
			continue;

		UTexture* skin = terrain.Model->Surfaces[low.Node->Surf].Material;
		const vec3 tint(1.0f);
		hole.Thing = Breaks(Thing::Stone, 150.0f);
		Things.back().Hole = (int)Holes.size();
		site.Thing = hole.Thing;
		for (int layer = 0; layer < 2; layer++) // those one sees from inside, and those one sees from outside
			site.Make(hole.At(0.0f, layer ? hole.Deep : 0.0f, 45.0f), skin, hole.Out * (layer ? 1.0f : -1.0f), false, [=](Craft& c)
			{
				auto stone = [&](float u0, float u1, float z0, float z1, float whole = 1.0f) // cut to fit: a box with worn edges; whole = how much of it is left
				{
					const float middle = (z0 + z1) * 0.5f, half = hole.FarAt(middle) * 0.5f, lean = c.R(-0.05f, 0.05f), s = 1.0f / 110.0f;
					const vec3 lo(u0 + 0.4f, layer ? half + 0.4f : 0.6f, z0 + 0.3f), hi(u1 - 0.4f, layer ? std::min(hole.FarAt(z0), hole.FarAt(z1)) - 1.2f : half - 0.4f, z1 - 0.3f), at = (lo + hi) * 0.5f, h = (hi - lo) * (0.5f * whole), seed(c.R(0.0f, 90.0f), c.R(0.0f, 90.0f), c.R(0.0f, 90.0f));
					const float worn = std::min(2.6f, 0.35f * std::min(h.x, std::min(h.y, h.z))), tone = c.R(0.75f, 1.2f);
					const vec2 from(c.R(), c.R());
					for (int face = 0; face < 6; face++)
					{
						const int k = face / 2, i = (k + 1) % 3, j = (k + 2) % 3;
						const float sign = face % 2 ? 1.0f : -1.0f;
						const uint32_t first = (uint32_t)c.To.Vertices.size();
						for (int a = 0; a < 4; a++)
							for (int b = 0; b < 4; b++)
							{
								auto along = [&](int step, int axis) { return step == 0 ? -h[axis] : step == 1 ? worn - h[axis] : step == 2 ? h[axis] - worn : h[axis]; };
								vec3 q, core;
								q[k] = sign * h[k];
								q[i] = along(a, i);
								q[j] = along(b, j);
								for (int m = 0; m < 3; m++) core[m] = clamp(q[m], worn - h[m], h[m] - worn);
								const vec3 n = Unit(q - core);
								vec3 p = core + n * (worn + 0.9f * NaturalRock::Noise((at + q) * 0.13f + seed) - 0.5f);
								p = vec3(p.x - p.z * lean, p.y, p.z + p.x * lean) + at;
								const vec3 way = Unit(hole.Along * n.x + hole.Out * n.y + Up * n.z);
								c.To.Add(hole.At(p.x, p.y, p.z), way, vec4(tint * tone, 0.0f), from + vec2(q[i], q[j]) * s);
							}
						for (uint32_t a = 0; a < 3; a++)
							for (uint32_t b = 0; b < 3; b++)
							{
								const uint32_t f = first + a * 4 + b;
								if (sign > 0.0f) c.Both({ f, f + 4, f + 1, f + 4, f + 5, f + 1 });
								else c.Both({ f, f + 1, f + 4, f + 4, f + 1, f + 5 });
							}
					}
				};
				for (const vec4& row : hole.Rows)
				{
					const float left = row.z + c.R(0.0f, 4.5f), right = row.w - c.R(0.0f, 4.5f); // some stick out of what remains
					stone(row.z - c.R(20.0f, 30.0f), left, row.x, row.y);
					stone(right, row.w + c.R(20.0f, 30.0f), row.x, row.y);
					const int count = std::max((int)std::lround((right - left) / c.R(20.0f, 30.0f)), 1);
					for (float i = 0.0f, from = left; i < count; i++)
					{
						const float to = i + 1.0f < count ? mix(left, right, (i + 1.0f + c.R(-0.25f, 0.25f)) / count) : right;
						if (c.R() < 0.6f) // the others are dust by then
							stone(from, to, row.x, row.y, c.R(0.55f, 1.0f));
						from = to;
					}
				}
				const vec4 top = hole.Rows.back();
				const float half = mix(top.z, top.w, c.R(0.35f, 0.65f));
				stone(top.z - 14.0f, half, top.y - c.R(0.0f, 3.0f), top.y + 15.0f);
				stone(half, top.w + 14.0f, top.y - c.R(0.0f, 3.0f), top.y + 15.0f);
				if (layer == 0) // mortar and rubble behind them
					for (const auto& side : hole.Lining(3.0f))
					{
						const vec3 n = Unit(cross(side[1] - side[0], side[3] - side[0]));
						const uint32_t f = (uint32_t)c.To.Vertices.size();
						for (int k = 0; k < 4; k++)
							c.To.Add(side[k], n, vec4(tint * 0.55f, 0.0f), vec2(k == 1 || k == 2 ? 0.2f : 0.0f, k >= 2 ? 0.4f : 0.0f));
						c.Both({ f, f + 1, f + 2, f, f + 2, f + 3 });
					}
			});
		site.Thing = -1;
		Holes.push_back(std::move(hole));
	}
}

