#pragma once

#include "NaturalTerrain.h"

class TerrainRefine;

// Trees and large-leaved plants grown on the skeleton of the original models. A frond of the original is three triangles:
// where it starts, how wide it is and where it ends give the curve that carries dozens of real leaflets; colours come from its texture.
// Then what the original never had (NaturalGrowth.cpp): creepers, hanging vines, ferns, bushes and trees that settle on the bare rock.
class NaturalPlants
{
public:
	struct Clump // what grows close together, drawn in one go
	{
		uint32_t First[2] = {}, Count[2] = {}; // whole, and with simple leaves for farther away
		uint32_t Solid = 0; // how much of the simple one is not leaves: these come after it, in no order, and from afar only some are drawn
		enum Way { InWind, InWater, School } Moves = InWind;
		UTexture* Texture = nullptr;
		BBox Box;
		vec3 Ambient = vec3(0.0f);
		bool Sun = false, Shades = false, Metal = false;
		std::vector<vec3> Anchors; // a few open places in it, to find the lights that reach it
		int Thing = -1;            // which of them it is part of
		bool Made = false, Near = false; // by people; only to be seen from near: what is in a hut
		uint64_t Place = 0;        // the part of the level it is in, for what just grows there
		bool Coarse = false;       // nobody gets near it
		uint32_t FirstBroken = 0, BrokenCount = 0; // drawn instead once that is in pieces
		BBox Room;                 // Box, and for what can break also where the pieces may land
		size_t Caster = 0;         // which range of the shadows of the level is its own
	};
	struct Bole { vec3 Foot; float Radius, Tall; int Thing = -1; bool Grown = false; }; // of a tree, or a post, or a round hut: one cannot walk through it
	struct Block { vec3 Middle, Half; float Turn; int Thing = -1; }; // solid, with flat sides: a floor, a step, a rail. Turn: which way its first side looks
	struct Hinge { int Thing, With; vec3 At, Axis; float Angle; }; // what opens when somebody comes near, how far, and the thing it hangs on, -1 = none
	struct Vertex { vec3 Position, Normal; vec4 Color; vec2 UV; vec4 Card = vec4(-1.0f); }; // Card, where a picture of leaves is drawn: where in it, which one (tools/leaves.py), and how many of its vertices come before.
	// Color.w = how much the wind moves it. UV.x: below -5 = a plain leaf, above 5 = a leaf with texture. Below -10 = -10 - how much light gets to it, and UV.y = light around it, 1 = as much as the clump

	// Things people made that a shot can break (NaturalBreak.cpp). The pieces are worked out while the level loads: boards and poles as they were put
	// together, the long ones already torn in two or three. When it breaks they are drawn instead of it, and RigidWorld moves them.
	struct Part
	{
		std::vector<Vertex> Corners; // in its own axes, from its middle
		std::vector<uint32_t> Triangles;
		uint32_t First = 0;          // of its corners, where the renderer keeps them
		vec3 Middle, Axis[3], Half;  // where it is now, and half its size along each axis
		bool Rooted = false;         // it stays in the ground
		bool Wood = false;           // it floats
	};
	struct Thing
	{
		enum Stuff { Wood, Clay, Staves, Stone } Of;
		float Health;                // as the scripts count damage
		bool Gone = false;
		int Hole = -1;               // that it leaves in a wall
		bool Light = false;          // one can pick it up and carry it
		BBox Box;
		std::vector<int> Clumps;
		std::vector<Part> Parts;
		vec3 Struck = vec3(0.0f), Push = vec3(0.0f); // by the last blow: where, and which way as far as the pieces should go in a second
	};
	std::vector<Thing> Things;

	// Where a real wall gives way (NaturalBreach.cpp). In its own terms: x along the wall, y out of the house from the inner face, z above the floor
	struct Hole
	{
		vec3 Foot, Along, Out;
		float Half = 44.0f, Tall = 92.0f; // of what one can walk through: half its width, its height
		float Far = 0.0f, Slope = 0.0f, Deep = 0.0f; // the outer face: how far at the floor, how much more for each unit up, at most
		std::vector<vec4> Rows;      // what one sees missing, course by course: from and to in height, from and to along the wall
		std::vector<const BspNode*> Faces;
		int Thing = -1;
		bool Open = false;
		float FarAt(float z) const { return Far + Slope * z; }
		vec3 At(float x, float y, float z) const { return Foot + Along * x + Out * y + vec3(0.0f, 0.0f, z); }
		vec3 In(const vec3& p) const;
		bool Holds(const vec3& p, float margin) const;
		std::vector<std::array<vec3, 4>> Lining(float back) const;
	};
	std::vector<Hole> Holes;

	void Build(const std::vector<UActor*>& actors, const TerrainRefine& terrain);
	void AddCasters(ShadowCasters& casters); // once, after Build: it lets go of the geometry, which the renderer has by now
	bool Has(const UActor* actor) const { return Plants.find(actor) != Plants.end(); }
	static std::vector<vec4> LanternLights(); // where the lanterns of the villages hang and its candles stand, and how far they shine

	std::vector<Clump> Clumps;
	std::vector<Bole> Boles;
	std::vector<Block> Blocks;
	std::vector<Hinge> Hinges;
	std::vector<vec4> Rooms; // round ones that one can walk into: no grass grows there
	std::vector<vec3> Crowns; // of the trees one can walk up to
	std::vector<vec4> Fires;  // where something burns; w: 0 = smoke from a pipe, 1 = embers in a kiln, 2 = a hearth, 3 = one that has nearly gone out
	std::vector<vec3> Eyes;   // where the player can be
	std::unordered_map<int, bool> Gone; // surfaces of the map that something else stands in for; true = it still covers all that they did

private:
	friend class ModExport;
	struct Skin;
	struct Spot { vec3 Flat, Place, Normal; float Floor = 0.0f, High = 0.0f, Grass = 0.0f; bool Found = false; }; // on the rock: where the map has it, and where it is now
	class Ground;
	struct Seed;
	struct Solid;
	struct Craft;
	struct Site;
	enum Picture { Ivy, Strand, Twig, Tuft, FernLeaf, PalmLeaf, NoPicture = -1 };
	struct Style { int Pairs; float Wide, Droop, Forward, Rib; vec3 Green, Brown; Picture Of = FernLeaf; };
	struct Bend { vec3 Base, Mid, Tip, Side; float Half; }; // a frond: passes through Mid, where it is widest
	struct Plant { uint32_t First = 0, Count = 0, FirstVertex = 0, VertexCount = 0, FirstSimple = 0, SimpleCount = 0; UTexture* Texture = nullptr; std::string Name; };

	void Grow(UActor* actor, UTexture* texture);
	void Frond(const Bend& bend, const Style& style, uint32_t& seed);
	void Blade(const vec3* points, const vec2* uvs, const vec3& up = vec3(0.0f, 0.0f, 1.0f)); // a broad leaf: base, left, right, centre, tip
	void Tube(const std::vector<vec4>& path, int sides, const vec3& color, float sway); // xyz, radius
	void Trunk(const std::vector<vec4>& path, const Skin& skin, const vec4& across, const vec4& along, float relief, int sides = 28, int rows = 120, bool lying = false);

	void Overgrow(const TerrainRefine& terrain);
	int Breaks(Thing::Stuff of, float health, bool light = false) { Things.push_back({ of, health }); Things.back().Light = light; return (int)Things.size() - 1; } // what is made next: for Site::Thing
	std::vector<Part> Shatter(Thing::Stuff of, const Ground& ground, const Seed& seed) const;
	void Weaken(const TerrainRefine& terrain, Site& site);
	void Settle(const TerrainRefine& terrain, Ground& ground, std::vector<Seed>& seeds); // the two homesteads of the Nali (NaturalVillage.cpp)
	void Furnish(Site& site, const vec3& middle, const vec3& front, bool lived, UTexture* wood, UTexture* cloth, UTexture* rock); // a house, inside (NaturalHome.cpp)
	void Chest(Site& site, const vec3& foot, const vec3& x, float w, float d, float h, const vec3& tint, UTexture* wood); // its lid opens
	void Stairs(Site& site, const vec3& low, const vec3& high, float half, const vec3& tint, UTexture* wood, bool indoors); // steep ones, to walk up
	void Rail(Site& site, const vec3& a, const vec3& b, const vec3& tint, UTexture* wood, bool indoors);
	void Wreck(const TerrainRefine& terrain, Ground& ground, std::vector<Seed>& seeds); // the ship that came down (NaturalShip.cpp)
	void Works(const TerrainRefine& terrain, Ground& ground, std::vector<Seed>& seeds); // the mine (NaturalMine.cpp)
	void Settle(const Seed& seed, const Ground& ground, const NaturalPlants& models);
	static bool Through(const TerrainRefine& terrain, const Solid& solid, const NaturalPlants& made, size_t from, size_t to);
	void Creep(const Ground& ground, Spot at, vec3 way, float length, const vec3& tone, uint32_t& seed, int depth);
	void Hang(const Ground& ground, Spot at, float length, const vec3& tone, uint32_t& seed);
	void Fern(const vec3& foot, const vec3& up, float size, uint32_t& seed);
	void Bush(const vec3& foot, const vec3& up, float size, uint32_t& seed);
	void Tree(const vec3& foot, const vec3& lean, float tall, const Skin& bark, uint32_t& seed);
	void Reeds(const vec3& foot, float size, uint32_t& seed);
	void Lilies(const vec3& middle, float size, uint32_t& seed);
	void Weed(const vec3& foot, const vec3& up, float size, uint32_t& seed);
	void Fish(const vec3& middle, float round, uint32_t& seed);
	void Stone(const vec3& middle, const vec3& size, uint32_t& seed);
	void Copy(const NaturalPlants& models, const Plant& model, const vec3& foot, float size, uint32_t& seed);
	void Leaf(const vec3& root, const vec3& way, const vec3& face, float size, float wide, bool lobed, const vec3& color, float sway, float open);
	void Sheet(Picture of, const std::vector<vec3>& points, int columns, const vec3& face, const vec3& color); // rows of points from the root to the tip, that the picture is laid over
	void Spray(Picture of, const vec3& root, const vec3& way, const vec3& face, float tall, float wide, const vec3& color); // a flat one
	static float Random(uint32_t& seed) { seed = (seed ^ seed >> 15) * 2246822519u + 6361u; return (seed >> 8 & 0xffff) / 65535.0f; }

	void Lattice(uint32_t first, int rows, int columns, int skipRows, int skipColumns);
	uint32_t Add(const vec3& p, const vec3& n, const vec4& color, const vec2& uv) { Vertices.push_back({ p, n, color, uv }); return (uint32_t)Vertices.size() - 1; }

	std::unordered_map<const UActor*, Plant> Plants;
	std::vector<Vertex> Vertices;
	std::vector<uint32_t> Indices, Simple; // Simple: the same with fewer triangles
	std::vector<uint32_t> Loose; // where in Simple each leaf begins
	std::vector<std::pair<uint32_t, uint32_t>> Whole; // vertices from and to: a wheel does not come apart
	vec2 Look = vec2(-9.0f); // UV of the plain parts being made
	int Rough = 0; // 0 = to be seen up close, 1 = from a few steps, 2 = never nearer than across a clearing, 3 = on the hills beyond
};
