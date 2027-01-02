#pragma once
#include "TerrainRefine.h"

// Writes the level as models, each with the light that falls on it, for the mod
class ModExport
{
public:
	static void Keep(const NaturalPlants& plants); // before they let go of the geometry
	static void Write(TerrainRefine& terrain, const Casters& all, const std::string& folder);

private:
	struct Bvh;
	struct Piece;
	struct Light;
	static std::vector<NaturalPlants::Vertex> Vertices;
	static std::vector<uint32_t> Indices, Simple;
};
