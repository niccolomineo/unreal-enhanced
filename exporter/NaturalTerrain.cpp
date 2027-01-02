
#include "NaturalTerrain.h"
#include "NaturalRock.h"

static const float ChunkSize = 480.0f;
static const float TuftArea = 150.0f; // one for this much ground

void NaturalTerrain::Count(const Chunk& chunk, int level, uint32_t& vertices, uint32_t& indices) const
{
	const size_t n = (size_t)1 << level, triangles = chunk.Triangles.size();
	vertices = (uint32_t)(chunk.Corners + chunk.Edges * (n - 1) + triangles * (n - 1) * (n - 2) / 2);
	indices = (uint32_t)(triangles * n * n * 3);
}

void NaturalTerrain::Build(std::vector<Source>&& sources)
{
	Sources = std::move(sources);
	for (size_t s = 0; s < Sources.size(); s++)
	{
		const Source& source = Sources[s];
		std::unordered_map<uint64_t, Chunk*> cells;
		for (uint32_t t = 0; t + 2 < source.Indices.size(); t += 3)
		{
			vec3 c = (source.Smooth[source.Indices[t]] + source.Smooth[source.Indices[t + 1]] + source.Smooth[source.Indices[t + 2]]) * (1.0f / (3.0f * ChunkSize));
			uint64_t key = ((uint64_t)((int)std::floor(c.x) & 0xfffff) << 40) | ((uint64_t)((int)std::floor(c.y) & 0xfffff) << 20) | (uint64_t)((int)std::floor(c.z) & 0xfffff);
			Chunk*& chunk = cells[key];
			if (!chunk)
			{
				Chunks.push_back(std::make_unique<Chunk>());
				chunk = Chunks.back().get();
				chunk->Source = (int)s;
			}
			chunk->Triangles.push_back(t);
		}
	}
	ParallelFor((int)Sources.size(), [&](int i)
	{
		Source& s = Sources[i];
		s.Rough.resize(s.Flat.size());
		for (size_t v = 0; v < s.Flat.size(); v++)
			s.Rough[v] = s.Smooth[v] + s.Way[v] * NaturalRock::At(s.Flat[v], { s.Floor[v], s.High[v], s.Vast[v], s.Deep[v] }, 1, false).Height;
	});
	ParallelFor((int)Chunks.size(), [&](int i)
	{
		Chunk& chunk = *Chunks[i];
		const Source& source = Sources[chunk.Source];
		std::vector<uint32_t> corners;
		std::vector<uint64_t> edges;
		vec3 lo(1e30f), hi(-1e30f);
		for (uint32_t t : chunk.Triangles)
		{
			for (int k = 0; k < 3; k++)
			{
				uint32_t a = source.Indices[t + k], b = source.Indices[t + (k + 1) % 3];
				corners.push_back(a);
				edges.push_back((uint64_t)std::min(a, b) << 32 | std::max(a, b));
				const vec3& p = source.Rough[a];
				for (int j = 0; j < 3; j++) { lo[j] = std::min(lo[j], p[j]); hi[j] = std::max(hi[j], p[j]); }
			}
		}
		std::sort(corners.begin(), corners.end());
		std::sort(edges.begin(), edges.end());
		chunk.Corners = std::unique(corners.begin(), corners.end()) - corners.begin();
		chunk.Edges = std::unique(edges.begin(), edges.end()) - edges.begin();
		for (uint32_t t : chunk.Triangles)
		{
			if (source.Grass < 0)
				break;
			const uint32_t* c = &source.Indices[t];
			float grows = 0.0f;
			for (int k = 0; k < 3; k++)
				grows = std::max(grows, source.Weights[c[k]][source.Grass] * source.Floor[c[k]]);
			if (grows < 0.3f)
				continue;
			float area = length(cross(source.Flat[c[1]] - source.Flat[c[0]], source.Flat[c[2]] - source.Flat[c[0]])) * 0.5f;
			uint32_t seed = (uint32_t)(chunk.Source * 7919 + t) * 2654435761u;
			int count = (int)(area / TuftArea + (seed >> 8 & 1023) / 1024.0f);
			for (int i = 0; i < count; i++)
			{
				seed = (seed ^ seed >> 15) * 2246822519u + 12345u;
				chunk.Tufts[(seed >> 5) % 3 == 0].push_back({ t, seed });
			}
		}
		chunk.Center = (lo + hi) * 0.5f;
		chunk.Radius = length(hi - lo) * 0.5f + Between;
	});

	uint32_t vertices = 0, indices = 0;
	for (auto& chunk : Chunks)
	{
		for (int level = 0; level < 2; level++)
		{
			Mesh& mesh = chunk->Meshes[level];
			Count(*chunk, level, mesh.VertexCount, mesh.IndexCount);
			mesh.FirstVertex = vertices;
			mesh.FirstIndex = indices;
			vertices += mesh.VertexCount;
			indices += mesh.IndexCount;
		}
	}
	Vertices.resize(vertices);
	Indices.resize(indices);
	ParallelFor((int)Chunks.size() * 2, [&](int i) { Generate(*Chunks[i / 2], i % 2, Vertices, Indices); });
}

static void PackNormal(int16_t* to, const vec3& n) // octahedral
{
	float s = 1.0f / (std::abs(n.x) + std::abs(n.y) + std::abs(n.z) + 1e-9f), x = n.x * s, y = n.y * s;
	if (n.z < 0.0f)
	{
		float ox = (1.0f - std::abs(y)) * (x < 0.0f ? -1.0f : 1.0f);
		y = (1.0f - std::abs(x)) * (y < 0.0f ? -1.0f : 1.0f);
		x = ox;
	}
	to[0] = (int16_t)std::lround(std::clamp(x, -1.0f, 1.0f) * 32767.0f);
	to[1] = (int16_t)std::lround(std::clamp(y, -1.0f, 1.0f) * 32767.0f);
}

static void PackMove(int16_t* to, const vec3& v)
{
	for (int k = 0; k < 3; k++)
		to[k] = (int16_t)std::lround(std::clamp(v[k] * (1.0f / 128.0f), -1.0f, 1.0f) * 32767.0f);
}

// Every point depends only on the corners of the edge or triangle it lies on, so neighbours meet exactly
void NaturalTerrain::Generate(const Chunk& chunk, int level, std::vector<TerrainVertex>& vertices, std::vector<uint32_t>& indices) const
{
	const Source& s = Sources[chunk.Source];
	const Mesh& mesh = chunk.Meshes[level];
	TerrainVertex* out = &vertices[mesh.FirstVertex];
	uint32_t* index = &indices[mesh.FirstIndex];
	uint32_t used = 0;
	const int n = 1 << level;

	struct Point { vec3 Flat, Smooth, Way; NaturalRock::Ground Ground; };
	auto row = [](int size, int i, int k) { return k * (size + 1) - k * (k - 1) / 2 + i; };

	std::unordered_map<uint32_t, uint32_t> corners;
	std::unordered_map<uint64_t, uint32_t> edges;
	corners.reserve(chunk.Corners * 2);
	edges.reserve(chunk.Edges * 2);
	std::vector<uint32_t> ids((size_t)(n + 1) * (n + 2) / 2);
	std::vector<vec3> coarse, known; // the surface of the next coarser mesh, and the one that casts the shadows

	for (uint32_t t : chunk.Triangles)
	{
		const uint32_t c[3] = { s.Indices[t], s.Indices[t + 1], s.Indices[t + 2] };
		auto point = [&](int size, int i, int k, float* w)
		{
			w[1] = (float)i / size;
			w[2] = (float)k / size;
			w[0] = (float)(size - i - k) / size;
			Point p;
			p.Flat = s.Flat[c[0]] * w[0] + s.Flat[c[1]] * w[1] + s.Flat[c[2]] * w[2];
			p.Smooth = s.Smooth[c[0]] * w[0] + s.Smooth[c[1]] * w[1] + s.Smooth[c[2]] * w[2];
			p.Way = s.Way[c[0]] * w[0] + s.Way[c[1]] * w[1] + s.Way[c[2]] * w[2];
			p.Ground.Floor = s.Floor[c[0]] * w[0] + s.Floor[c[1]] * w[1] + s.Floor[c[2]] * w[2];
			p.Ground.High = s.High[c[0]] * w[0] + s.High[c[1]] * w[1] + s.High[c[2]] * w[2];
			p.Ground.Vast = s.Vast[c[0]] * w[0] + s.Vast[c[1]] * w[1] + s.Vast[c[2]] * w[2];
			p.Ground.Deep = s.Deep[c[0]] * w[0] + s.Deep[c[1]] * w[1] + s.Deep[c[2]] * w[2];
			return p;
		};
		auto surface = [&](int band, std::vector<vec3>& to)
		{
			const int size = 1 << band;
			to.resize((size_t)(size + 1) * (size + 2) / 2);
			for (int k = 0; k <= size; k++)
			for (int i = 0; i + k <= size; i++)
			{
				float w[3];
				Point p = point(size, i, k, w);
				to[row(size, i, k)] = p.Smooth + p.Way * NaturalRock::At(p.Flat, p.Ground, band, false).Height;
			}
		};
		auto on = [&](const std::vector<vec3>& grid, int size, int i, int k) // of a coarser mesh, at a point of this one
		{
			const int r = n / size, i0 = i / r, k0 = k / r;
			const float fi = (float)(i - i0 * r) / r, fk = (float)(k - k0 * r) / r;
			if (fi == 0.0f && fk == 0.0f)
				return grid[row(size, i0, k0)];
			if (fi + fk <= 1.0f)
				return grid[row(size, i0, k0)] * (1.0f - fi - fk) + grid[row(size, i0 + 1, k0)] * fi + (fk > 0.0f ? grid[row(size, i0, k0 + 1)] * fk : vec3(0.0f));
			return grid[row(size, i0 + 1, k0 + 1)] * (fi + fk - 1.0f) + grid[row(size, i0, k0 + 1)] * (1.0f - fi) + grid[row(size, i0 + 1, k0)] * (1.0f - fk);
		};
		if (level > 0)
			surface(level - 1, coarse);
		if (level > 1)
			surface(1, known);

		auto make = [&](int i, int k)
		{
			float w[3];
			Point p = point(n, i, k, w);
			NaturalRock::Relief relief = NaturalRock::At(p.Flat, p.Ground, level, true);
			vec3 here = p.Smooth + p.Way * relief.Height, base = level > 0 ? on(coarse, n / 2, i, k) : here;
			vec3 smooth = normalize(s.Normal[c[0]] * w[0] + s.Normal[c[1]] * w[1] + s.Normal[c[2]] * w[2]);
			const float amount = length(p.Way);
			auto tilted = [&](const vec3& slope) { return normalize(smooth - (slope - smooth * dot(slope, smooth)) * amount); };

			TerrainVertex& v = out[used];
			v.Base = base;
			PackMove(v.Detail, here - base);
			v.Detail[3] = (int16_t)std::lround((1.0f - relief.Hollow) * 32767.0f);
			PackMove(v.Shadow, (level > 1 ? on(known, 2, i, k) : here) - base);
			PackNormal(v.Normals, tilted(level > 0 ? relief.CoarseSlope : relief.Slope));
			PackNormal(v.Normals + 2, tilted(relief.Slope));
			v.LightUV = s.LightUV[c[0]] * w[0] + s.LightUV[c[1]] * w[1] + s.LightUV[c[2]] * w[2];
			vec3 weights = s.Weights[c[0]] * w[0] + s.Weights[c[1]] * w[1] + s.Weights[c[2]] * w[2];
			if (s.Grass >= 0 && p.Ground.Floor < 1.0f)
			{
				float up = std::clamp((tilted(relief.LedgeSlope).z - 0.75f) / 0.2f, 0.0f, 1.0f) * std::clamp(0.7f + NaturalRock::Noise(p.Flat * (1.0f / 60.0f)), 0.0f, 1.0f) * (1.0f - p.Ground.Floor);
				weights = weights * (1.0f - up);
				weights[s.Grass] += up;
			}
			v.Weights[0] = (uint8_t)std::lround(std::clamp(weights.x, 0.0f, 1.0f) * 255.0f);
			v.Weights[1] = (uint8_t)std::lround(std::clamp(weights.y, 0.0f, 1.0f) * 255.0f);
			vec3 facing = normalize(s.Facing[c[0]] * w[0] + s.Facing[c[1]] * w[1] + s.Facing[c[2]] * w[2]);
			facing = normalize(facing - (relief.Slope - facing * dot(relief.Slope, facing)) * amount);
			vec3 axes(std::max(std::abs(facing.x) - 0.35f, 0.0f), std::max(std::abs(facing.y) - 0.35f, 0.0f), std::max(std::abs(facing.z) - 0.35f, 0.0f));
			axes = axes * axes * axes;
			axes = axes * (1.0f / (axes.x + axes.y + axes.z));
			v.Weights[2] = (uint8_t)std::lround(axes.x * 255.0f);
			v.Weights[3] = (uint8_t)std::lround(axes.y * 255.0f);
			return used++;
		};
		auto corner = [&](int which, int i, int k)
		{
			auto it = corners.find(c[which]);
			if (it == corners.end())
				it = corners.insert({ c[which], make(i, k) }).first;
			ids[row(n, i, k)] = it->second;
		};
		corner(0, 0, 0);
		corner(1, n, 0);
		corner(2, 0, n);
		if (n > 1)
		{
			auto edge = [&](int from, int to, const auto& at)
			{
				const bool forward = c[from] < c[to];
				uint64_t key = (uint64_t)std::min(c[from], c[to]) << 32 | std::max(c[from], c[to]);
				auto it = edges.find(key);
				if (it == edges.end())
				{
					it = edges.insert({ key, used }).first;
					for (int j = 1; j < n; j++)
					{
						auto [i, k] = at(forward ? j : n - j);
						make(i, k);
					}
				}
				for (int j = 1; j < n; j++)
				{
					auto [i, k] = at(forward ? j : n - j);
					ids[row(n, i, k)] = it->second + j - 1;
				}
			};
			edge(0, 1, [&](int j) { return std::pair<int, int>(j, 0); });
			edge(0, 2, [&](int j) { return std::pair<int, int>(0, j); });
			edge(1, 2, [&](int j) { return std::pair<int, int>(n - j, j); });
			for (int k = 1; k < n; k++)
				for (int i = 1; i + k < n; i++)
					ids[row(n, i, k)] = make(i, k);
		}
		for (int k = 0; k < n; k++)
		{
			for (int i = 0; i + k < n; i++)
			{
				*index++ = ids[row(n, i, k)];
				*index++ = ids[row(n, i + 1, k)];
				*index++ = ids[row(n, i, k + 1)];
				if (i + k + 1 < n)
				{
					*index++ = ids[row(n, i + 1, k)];
					*index++ = ids[row(n, i + 1, k + 1)];
					*index++ = ids[row(n, i, k + 1)];
				}
			}
		}
	}
}

void NaturalTerrain::AddCasters(ShadowCasters& casters) const
{
	for (const auto& chunk : Chunks)
	{
		const Mesh& mesh = chunk->Meshes[1];
		const uint32_t first = (uint32_t)casters.Vertices.size();
		for (uint32_t i = 0; i < mesh.VertexCount; i++)
		{
			const TerrainVertex& v = Vertices[mesh.FirstVertex + i];
			casters.Vertices.push_back({ v.Base + vec3(v.Detail[0], v.Detail[1], v.Detail[2]) * (128.0f / 32767.0f), vec2(0.0f) });
		}
		for (uint32_t i = 0; i < mesh.IndexCount; i++)
			casters.Indices.push_back(first + Indices[mesh.FirstIndex + i]);
		casters.EndRange(false);
	}
}

