#pragma once

#include "World.h"

// Triangles that stop the light
struct ShadowCasters
{
	struct Vertex { vec3 Point; vec2 UV; };
	struct Range { uint32_t First = 0, Count = 0; bool Holes = false; }; // Holes: leaves and gratings, which let light through
	std::vector<Vertex> Vertices;
	std::vector<uint32_t> Indices;
	std::vector<Range> Ranges;

	void AddPolygon(const std::vector<vec3>& points) // to the range in progress
	{
		const uint32_t first = (uint32_t)Vertices.size();
		for (const vec3& p : points)
			Vertices.push_back({ p, vec2() });
		for (uint32_t i = 2; i < points.size(); i++)
			Indices.insert(Indices.end(), { first, first + i - 1, first + i });
	}
	void EndRange(bool holes = false) // everything added since the last one
	{
		const uint32_t first = Ranges.empty() ? 0 : Ranges.back().First + Ranges.back().Count;
		if (Indices.size() > first)
			Ranges.push_back({ first, (uint32_t)Indices.size() - first, holes });
	}
};
struct Casters { ShadowCasters Level, Sky; };

struct TerrainVertex
{
	vec3 Base;           // on the next coarser mesh
	int16_t Detail[4];   // from there to where it belongs, in 128ths of the full range; w = how open it is, 0 at the bottom of a crack
	int16_t Shadow[3];   // from Base to the surface that casts the shadows
	int16_t Normals[4];  // two of them, without and with the detail
	vec2 LightUV;
	uint8_t Weights[4];  // of the first two materials, the third has the rest; of the x and y projections of the textures, z has the rest
};

// The rock of the level as real geometry. Three meshes, each with triangles half the size of the one before and one more band of NaturalRock on it.
// The two coarse ones cover the whole level; the finest is made for what lies where one plays.
class NaturalTerrain
{
public:
	static constexpr float Between = 40.0f; // most the rock sticks out between the corners of a Source

	// One polygon of the original level, smoothed and cut into triangles of about 40 units
	struct Source
	{
		std::vector<vec3> Flat, Smooth, Normal;
		std::vector<vec3> Facing;  // like Normal, but a wall does not bend towards the ground it meets: for laying out the textures
		std::vector<vec3> Way;     // which way the relief goes, its length = how much of it
		std::vector<float> Floor, High, Vast, Deep; // NaturalRock::Ground
		std::vector<vec2> LightUV;
		std::vector<vec3> Weights; // of the three materials
		std::vector<uint32_t> Indices;
		int Grass = -1;            // which material can grow on ledges
		std::vector<vec3> Rough;   // where the two largest bands put each corner; worked out by Build
	};

	void Build(std::vector<Source>&& sources);
	void AddCasters(ShadowCasters& casters) const;
	const std::vector<Source>& GetSources() const { return Sources; }

private:
	friend class ModExport;
	struct Mesh { uint32_t FirstVertex = 0, VertexCount = 0, FirstIndex = 0, IndexCount = 0; };
	struct Chunk
	{
		int Source = 0;
		std::vector<uint32_t> Triangles;
		vec3 Center = vec3(0.0f);
		float Radius = 0.0f;
		size_t Corners = 0, Edges = 0;
		struct Tuft { uint32_t Triangle, Seed; };
		std::vector<Tuft> Tufts[2]; // where grass grows: thick close by, a few of them farther out
		Mesh Meshes[3];
	};
	void Count(const Chunk& chunk, int level, uint32_t& vertices, uint32_t& indices) const;
	void Generate(const Chunk& chunk, int level, std::vector<TerrainVertex>& vertices, std::vector<uint32_t>& indices) const;

	std::vector<TerrainVertex> Vertices;
	std::vector<uint32_t> Indices;
	std::vector<Source> Sources;
	std::vector<std::unique_ptr<Chunk>> Chunks;
};
