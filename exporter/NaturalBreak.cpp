#include "NaturalGround.h"

// What people made and a shot can break. A thing comes apart into what it was put together from: every pole, board or ring was made by itself, so
// that its triangles hang together and with no others. Long ones are torn across, pots fall into shards, barrels into staves.

typedef std::vector<NaturalPlants::Vertex> Soup; // three for each triangle

// The box around it that fits best
static void Fit(NaturalPlants::Part& part, const Soup& soup)
{
	vec3 mean(0.0f);
	for (const auto& v : soup) mean += v.Position * (1.0f / soup.size());
	vec3 spread[3], axes[3] = { vec3(1.0f, 0.0f, 0.0f), vec3(0.0f, 1.0f, 0.0f), vec3(0.0f, 0.0f, 1.0f) };
	for (const auto& v : soup)
	{
		const vec3 d = v.Position - mean;
		for (int i = 0; i < 3; i++) spread[i] += d * d[i];
	}
	for (int i = 0; i < 48; i++) // turned about one axis after the other, until what is beside the diagonal is gone
	{
		const int p = i % 3 == 2, q = i % 3 ? 2 : 1;
		if (std::abs(spread[p][q]) < 1e-12f) continue;
		const float a = (spread[q][q] - spread[p][p]) / (2.0f * spread[p][q]), t = (a < 0.0f ? -1.0f : 1.0f) / (std::abs(a) + std::sqrt(a * a + 1.0f)), c = 1.0f / std::sqrt(t * t + 1.0f), s = t * c;
		for (vec3& row : spread) row = [&] { vec3 r = row; r[p] = c * row[p] - s * row[q]; r[q] = s * row[p] + c * row[q]; return r; }();
		const vec3 x = spread[p], y = spread[q], u = axes[p], v = axes[q];
		spread[p] = x * c - y * s; spread[q] = x * s + y * c;
		axes[p] = u * c - v * s; axes[q] = u * s + v * c;
	}
	for (int k = 0; k < 2; k++)
		part.Axis[k] = Unit(axes[k]);
	part.Axis[2] = cross(part.Axis[0], part.Axis[1]);
	vec3 lo(1e30f), hi(-1e30f);
	for (const auto& v : soup)
		for (int k = 0; k < 3; k++)
		{
			const float d = dot(v.Position, part.Axis[k]);
			lo[k] = std::min(lo[k], d);
			hi[k] = std::max(hi[k], d);
		}
	part.Middle = vec3(0.0f);
	for (int k = 0; k < 3; k++)
		part.Middle += part.Axis[k] * ((lo[k] + hi[k]) * 0.5f);
	part.Half = (hi - lo) * 0.5f;
}

static float Away(const NaturalPlants::Part& part, const vec3& p)
{
	vec3 out;
	for (int k = 0; k < 3; k++) out[k] = std::max(std::abs(dot(p - part.Middle, part.Axis[k])) - part.Half[k], 0.0f);
	return length(out);
}

// Tears it across. n = the way of the grain, more or less
static void Tear(const Soup& from, const vec3& n, float at, Soup& low, Soup& high, uint32_t& chance)
{
	auto random = [&](float lo, float hi) { return lo + (hi - lo) * (Scatter(chance).x / 1.5f + 0.5f); };
	std::vector<std::pair<NaturalPlants::Vertex, NaturalPlants::Vertex>> rim;
	for (size_t t = 0; t < from.size(); t += 3)
	{
		std::vector<NaturalPlants::Vertex> sides[2], cut;
		for (int i = 0; i < 3; i++)
		{
			const auto &a = from[t + i], &b = from[t + (i + 1) % 3];
			const float da = dot(a.Position, n) - at, db = dot(b.Position, n) - at;
			sides[da > 0.0f].push_back(a);
			if ((da > 0.0f) != (db > 0.0f))
			{
				const float s = da / (da - db);
				const NaturalPlants::Vertex m = { mix(a.Position, b.Position, s), Unit(mix(a.Normal, b.Normal, s)), mix(a.Color, b.Color, s), mix(a.UV, b.UV, s) };
				sides[0].push_back(m);
				sides[1].push_back(m);
				cut.push_back(m);
			}
		}
		for (int s = 0; s < 2; s++)
			for (size_t i = 2; i < sides[s].size(); i++)
				(s ? high : low).insert((s ? high : low).end(), { sides[s][0], sides[s][i - 1], sides[s][i] });
		if (cut.size() == 2)
			rim.push_back({ cut[0], cut[1] });
	}
	if (rim.empty())
		return;
	vec3 heart(0.0f);
	for (const auto& r : rim) heart += (r.first.Position + r.second.Position) * (0.5f / rim.size());
	float wide = 0.0f;
	for (const auto& r : rim) wide += length(r.first.Position - heart) / rim.size();
	for (int s = 0; s < 2; s++) // splinters, and the wood inside is lighter
		for (const auto& r : rim)
		{
			const vec3 out = n * (s ? -1.0f : 1.0f), middle = mix(r.first.Position, r.second.Position, 0.5f);
			auto fresh = [&](const NaturalPlants::Vertex& v, const vec3& p) { return NaturalPlants::Vertex{ p, Unit(out + (p - heart) * (0.4f / wide)), vec4(mix(v.Color.xyz(), vec3(1.25f, 1.12f, 0.92f), 0.7f), v.Color.w), v.UV }; };
			const auto a = fresh(r.first, r.first.Position), b = fresh(r.second, r.second.Position), tip = fresh(r.first, mix(middle, heart, random(0.1f, 0.7f)) + out * (wide * random(0.2f, 2.4f))), in = fresh(r.second, heart - out * (wide * 0.4f));
			(s ? high : low).insert((s ? high : low).end(), { a, b, tip, a, tip, in, tip, b, in });
		}
}

std::vector<NaturalPlants::Part> NaturalPlants::Shatter(Thing::Stuff of, const Ground& ground, const Seed& seed) const
{
	uint32_t chance = seed.Chance ^ 0x9e3779b9u;
	auto random = [&](float lo, float hi) { return lo + (hi - lo) * Random(chance); };

	// What hangs together
	std::vector<uint32_t> next(Vertices.size());
	for (uint32_t i = 0; i < next.size(); i++) next[i] = i;
	auto root = [&](uint32_t i) { while (next[i] != i) i = next[i] = next[next[i]]; return i; };
	std::unordered_map<uint64_t, uint32_t> places;
	for (uint32_t i = 0; i < next.size(); i++)
		if (auto [it, isNew] = places.try_emplace(KeyOf(Vertices[i].Position, 0.05f), i); !isNew)
			next[root(i)] = root(it->second);
	for (size_t t = 0; t + 2 < Indices.size(); t += 3)
		for (int k = 1; k < 3; k++)
			next[root(Indices[t + k])] = root(Indices[t]);
	for (const auto& [from, to] : Whole)
		for (uint32_t i = from + 1; i < to; i++)
			next[root(i)] = root(from);
	std::unordered_map<uint32_t, size_t> which;
	struct Piece { Soup Of; Part Box; float Bulk = 0.0f; bool Rooted = false; };
	std::vector<Piece> pieces, made;
	for (size_t t = 0; t < Indices.size(); t += 3)
	{
		auto [it, isNew] = which.try_emplace(root(Indices[t]), pieces.size());
		if (isNew) pieces.emplace_back();
		for (int k = 0; k < 3; k++)
		{
			Vertex v = Vertices[Indices[t + k]];
			if ((v.Color.w <= -1.5f && v.Color.w > -2.5f) || (v.UV.x < -9.5f && std::max(v.Color.x, v.Color.y) > 1.5f)) // a flame goes out
				v.Color = vec4(v.Color.xyz() * 0.03f, 0.0f);
			pieces[it->second].Of.push_back(v);
		}
	}
	for (Piece& piece : pieces)
	{
		Fit(piece.Box, piece.Of);
		piece.Bulk = 8.0f;
		for (int k = 0; k < 3; k++) piece.Bulk *= std::max(piece.Box.Half[k], 0.15f);
	}
	std::stable_sort(pieces.begin(), pieces.end(), [](const Piece& a, const Piece& b) { return a.Bulk > b.Bulk; });

	size_t large = 0;
	for (; large < pieces.size() && large < (of == Thing::Stone ? 300 : 48) && (large == 0 || pieces[large].Bulk > 60.0f); large++)
	{
		Piece& piece = pieces[large];
		const Part& box = piece.Box;
		if ((of == Thing::Clay && piece.Bulk > 400.0f) || (of == Thing::Staves && large == 0))
		{
			std::vector<vec3> hearts;
			for (int i = 0; i < 11; i++)
				hearts.push_back(piece.Of[std::min((size_t)random(0.0f, piece.Of.size() / 3.0f), piece.Of.size() / 3 - 1) * 3].Position);
			std::vector<Soup> shards(hearts.size());
			for (size_t t = 0; t < piece.Of.size(); t += 3)
			{
				const vec3 p = (piece.Of[t].Position + piece.Of[t + 1].Position + piece.Of[t + 2].Position) * (1.0f / 3.0f);
				size_t to = 0;
				if (of == Thing::Staves) // two columns of Craft::Turn each
					to = (size_t)(std::fmod((std::atan2(p.y - box.Middle.y, p.x - box.Middle.x) - 2.8262f) / 6.2831853f + 2.0f, 1.0f) * 9.999f);
				else
					for (size_t i = 1; i < hearts.size(); i++)
						if (length(p - hearts[i]) < length(p - hearts[to])) to = i;
				shards[to].insert(shards[to].end(), piece.Of.begin() + t, piece.Of.begin() + t + 3);
			}
			for (Soup& shard : shards)
				if (!shard.empty()) made.push_back({ std::move(shard) });
			continue;
		}
		int along = 0;
		for (int k = 1; k < 3; k++) if (box.Half[k] > box.Half[along]) along = k;
		const float half = box.Half[along], thick = std::max(box.Half[(along + 1) % 3], box.Half[(along + 2) % 3]);
		if (of == Thing::Clay || of == Thing::Stone || !seed.Skin || half < 15.0f || thick > 7.0f)
		{
			made.push_back({ std::move(piece.Of) });
			continue;
		}
		const vec3 way = box.Axis[along] * (box.Axis[along].z < 0.0f ? -1.0f : 1.0f);
		std::vector<float> cuts;
		if (way.z > 0.85f && !seed.Indoors) // a post: it breaks off near the ground
		{
			const vec3 foot = box.Middle - way * half;
			const Spot spot = ground.At(foot, Up);
			const float level = (spot.Found ? spot.Place.z : seed.Where.Place.z) - foot.z;
			if (level > 2.0f && level < half)
				cuts.push_back(-half + level + random(6.0f, 15.0f));
		}
		const bool rooted = !cuts.empty();
		const float start = rooted ? cuts.back() : -half;
		const int parts = std::min((int)((half - start) / 32.0f), 3);
		for (int i = 1; i < parts; i++)
			cuts.push_back(mix(start, half, (i + random(-0.25f, 0.25f)) / parts));
		Soup rest = std::move(piece.Of);
		for (float at : cuts)
		{
			const vec3 n = Unit(way + Scatter(chance) * 0.7f);
			Soup low, high;
			Tear(rest, n, dot(box.Middle + way * at, n), low, high, chance);
			made.push_back({ std::move(low), {}, 0.0f, rooted && at == cuts.front() });
			rest = std::move(high);
		}
		made.push_back({ std::move(rest) });
	}
	std::erase_if(made, [](const Piece& piece) { return piece.Of.empty(); });
	for (Piece& piece : made)
		Fit(piece.Box, piece.Of);
	for (; large < pieces.size(); large++) // straws, nails and the like go with what is next to them
	{
		auto near = std::min_element(made.begin(), made.end(), [&](const Piece& a, const Piece& b) { return Away(a.Box, pieces[large].Box.Middle) < Away(b.Box, pieces[large].Box.Middle); });
		if (near != made.end())
			near->Of.insert(near->Of.end(), pieces[large].Of.begin(), pieces[large].Of.end());
	}

	std::vector<Part> parts;
	for (Piece& piece : made)
	{
		Part part;
		Fit(part, piece.Of);
		part.Rooted = piece.Rooted;
		part.Wood = of != Thing::Clay && of != Thing::Stone;
		static_assert(sizeof(Vertex) == 64); // no gaps in it: the same bytes are the same corner
		std::unordered_map<std::string_view, uint32_t> known;
		for (const Vertex& v : piece.Of)
		{
			auto [it, isNew] = known.try_emplace(std::string_view((const char*)&v, sizeof(v)), (uint32_t)part.Corners.size());
			if (isNew)
			{
				Vertex own = v;
				for (int k = 0; k < 3; k++)
				{
					own.Position[k] = dot(v.Position - part.Middle, part.Axis[k]);
					own.Normal[k] = dot(v.Normal, part.Axis[k]);
				}
				part.Corners.push_back(own);
			}
			part.Triangles.push_back(it->second);
		}
		parts.push_back(std::move(part));
	}
	return parts;
}

