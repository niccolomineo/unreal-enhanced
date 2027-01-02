#pragma once

#include "EdgeRounding.h"
#include "NaturalPlants.h"
#include "NaturalWater.h"

enum { LE_StaticSpot = 8, LE_Spotlight = 12, LE_NonIncidence = 13, LE_Cylinder = 17 }; // what a lamp does, as the game counts them

// The level as it is to look, worked out from the map. Shape, texture blend and light are functions of world position only, so polygons sharing an edge always agree on it.
class TerrainRefine
{
public:
	struct Patch
	{
		std::vector<vec3> Flat, Curved;
		std::vector<vec4> Normals; // xyz = normal, w = 1 for rock, 0 for buildings
		std::vector<vec4> Weights; // rock: blend of the three materials (x, y, the rest) and of the axes they are projected from (z, w, the rest); buildings: light from around at a rounded edge, and how much it replaces the lightmap
		std::vector<uint32_t> Indices, Cut; // Cut: once the wall has a hole (NaturalPlants::Hole)
		size_t Range = 0;          // of the shadows of the level: its own, and the next one is that of Cut
		uint32_t CutCount = 0;
		UTexture* Materials[3] = {}; // rock only
		vec4 Sizes = vec4(1.0f);   // world units covered by one repeat of each material
		vec3 Center = vec3(0.0f);
		bool Rock = false;
		int Source = -1;           // in Natural, which then draws it
	};

	// Light from the sky and from lit surfaces around, for one light map of the game
	struct Bake
	{
		int Width = 0, Height = 0;
		std::vector<vec3> Light;
	};


	NaturalTerrain Natural;
	NaturalWater Water;
	NaturalPlants Plants;
	explicit TerrainRefine(UModel* model) : Model(model) {}
	void Load(Casters& casters);
	const Patch* GetPatch(const BspNode* node) const; // nullptr = as it is in the map
	static EdgeRounding Worn(const std::vector<Poly>& sides); // a door or lift with its edges worn; one face per side
	static std::vector<uint8_t> Grit(int size);       // what rock looks like up close
	void GetProbe(const vec3& position, vec3& ambient, bool& sun); // light around a thing, and whether the sun is near
	static vec3 SunDirection;
	static const vec3 SunColor;

private:
	friend class ModExport;
	friend class NaturalPlants; // asks where there is room, and what light
	struct Sample { vec3 Point, Normal; float Area; int Material; vec3 Albedo, Radiance; }; // Material -1 = building
	struct Material { UTexture* Texture; float Area, Size; };
	struct Lamp { const UActor* Actor; vec3 Location, Color; float Radius; int Effect; bool Special; };
	struct Hit { float Distance; const BspNode* Node; };
	struct Shape { vec3 Offset, Normal, Facing; vec3 Way; float Floor, High, Vast, Deep; }; // Normal for the light; Facing for the textures, which must not bend where a wall meets the ground
	struct Around { vec3 Rounding, Normal, Shading, Facing; float Agree, Beside, High, Free, Level; };
	struct Probe { vec3 Ambient; bool Sun; };
	struct Glow { vec3 Sum = vec3(0.0f); float Area = 0.0f; };

	void AddSamples(const std::vector<vec3>& polygon, const vec3& normal, int material, const vec3& albedo);
	void FindLamps();
	void FindWater();
	vec3 LightAt(const vec3& p) const; // all but the sun, from every side
	void AddCasters(ShadowCasters& level, const std::vector<const BspNode*>& others);
	bool Wet(const vec3& p) const; // whether one can swim there
	Around LookAround(const vec3& p, const vec3& flatNormal) const;
	Shape Evaluate(const vec3& p, const vec3& flatNormal) const;
	void MaterialWeights(const vec3& p, std::vector<float>& weights) const;
	void BuildPatch(Patch& patch, const BspNode* node, NaturalTerrain::Source& natural) const;
	void RoundEdges(const std::vector<const BspNode*>& nodes);
	void AddBuildings(const std::vector<const BspNode*>& nodes);
	void BuildBake(Bake& bake, int lightMap) const;

	bool Walk(int node, const vec3& origin, const vec3& dir, float tmin, float tmax, Hit& hit) const;
	bool Trace(const vec3& origin, const vec3& dir, float distance, Hit& hit) const;
	vec3 LiftOff(const vec3& p, const vec3& flatNormal, const vec3& normal) const;
	bool Sees(const vec3& from, const vec3& to) const;
	bool SeesSky(const vec3& from, const vec3& dir) const;
	vec3 Gather(const vec3& p, const vec3* normal) const;
	vec3 RadianceAt(const vec3& p, const vec3& normal) const;
	float LampAmount(const Lamp& lamp, const vec3& p, const vec3& normal) const;

	UModel* Model;
	bool HasSky = false;
	vec3 SkyColor = vec3(0.0f);
	std::unordered_map<uint64_t, vec3> WallAround; // area times normal of the rock within two cells
	std::unordered_map<uint64_t, std::vector<vec4>> Rims; // where water or sky (w = 1) meets the level
	std::unordered_map<uint64_t, std::vector<Sample>> Cells;
	std::set<UTexture*> Textures;
	std::vector<Material> MaterialList;
	std::unordered_map<int, std::vector<const BspNode*>> SurfaceNodes;
	std::unordered_map<int, int> SurfaceMaterial, LightmapSurface;
	std::unordered_map<const BspNode*, std::unique_ptr<Patch>> Patches;
	std::unordered_map<int, std::unique_ptr<Bake>> Bakes;
	std::unordered_map<uint64_t, Probe> Probes;
	std::unordered_map<uint64_t, std::array<Glow, 6>> Glows; // light given back by the surfaces of a small cell, by the way they face
	EdgeRounding Edges;
	std::vector<Lamp> Lamps;
};
