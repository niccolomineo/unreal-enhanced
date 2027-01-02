// exporter <level> <folder>: works out the models of NyLeve's Falls. level: what tools/world.py wrote; folder: must hold Models/ and Textures/
#include "ModExport.h"

World Map;

// The level, as numbers in a row: texts and lists have their length before them
struct Reader
{
	FILE* File;
	template<typename T> T One() { T v{}; if (fread(&v, sizeof v, 1, File) != 1) { fprintf(stderr, "Level: ends too early\n"); exit(1); } return v; }
	int Int() { return One<int32_t>(); }
	float Float() { return One<float>(); }
	vec2 Two() { const float x = Float(); return { x, Float() }; }
	vec3 Three() { const float x = Float(), y = Float(); return { x, y, Float() }; }
	std::array<int, 3> Turned() { const int p = Int(), y = Int(); return { p, y, Int() }; }
	std::string Text() { std::string s(Int(), 0); for (char& c : s) c = One<char>(); return s; }
	template<typename F> auto List(const F& one) { std::vector<decltype(one())> v; for (int n = Int(); n > 0; n--) v.push_back(one()); return v; }
	template<typename T> T* Of(const std::vector<std::unique_ptr<T>>& list) { const int i = Int(); return i < 0 ? nullptr : list.at(i).get(); }
};

static bool Read(const char* path)
{
	Reader r{ fopen(path, "rb") };
	if (!r.File) return false;
	Map.Textures = r.List([&]
	{
		auto t = std::make_unique<UTexture>();
		t->Package = r.Text(); t->Name = r.Text(); t->Width = r.Int(); t->Height = r.Int(); t->Flags = r.Int(); t->Scale = r.Float(); t->Moves = r.Int();
		t->Palette = r.List([&] { return r.Three(); });
		t->Pixels = r.List([&] { return r.One<uint8_t>(); });
		return t;
	});
	Map.Meshes = r.List([&]
	{
		auto m = std::make_unique<UMesh>();
		m->Name = r.Text(); m->Scale = r.Three(); m->Origin = r.Three(); m->Turned = r.Turned();
		m->Parts = r.List([&]
		{
			UMesh::Part p{ (uint32_t)r.Int(), r.Of(Map.Textures), {} };
			p.Corners = r.List([&] { const vec3 at = r.Three(); return UMesh::Corner{ at, r.Two() }; });
			return p;
		});
		return m;
	});
	Map.Actors = r.List([&]
	{
		auto a = std::make_unique<UActor>();
		a->Name = r.Text(); a->Kinds = r.List([&] { return r.Text(); });
		a->Location = r.Three(); a->PrePivot = r.Three(); a->MainScale = r.Three(); a->Rotation = r.Turned(); a->DrawScale = r.Float();
		for (int* v : { &a->LightType, &a->LightEffect, &a->LightBrightness, &a->LightHue, &a->LightSaturation, &a->LightRadius, &a->LightCone, &a->LightPhase }) *v = r.Int();
		for (bool* v : { &a->Static, &a->Hidden, &a->NoDelete, &a->Corona, &a->SpecialLit, &a->Water }) *v = r.Int();
		a->Mesh = r.Of(Map.Meshes);
		a->Brush = r.List([&]
		{
			Poly p{ r.Of(Map.Textures), (uint32_t)r.Int() };
			p.Base = r.Three(); p.Normal = r.Three(); p.U = r.Three(); p.V = r.Three(); p.PanU = r.Int(); p.PanV = r.Int();
			p.Corners = r.List([&] { return r.Three(); });
			return p;
		});
		a->BrushBox.min = r.Three(); a->BrushBox.max = r.Three();
		return a;
	});
	UModel& m = Map.Model;
	m.Vectors = r.List([&] { return r.Three(); });
	m.Points = r.List([&] { return r.Three(); });
	m.Vertices = r.List([&] { return r.Int(); });
	m.Nodes = r.List([&]
	{
		BspNode n;
		for (float* v : { &n.PlaneX, &n.PlaneY, &n.PlaneZ, &n.PlaneW }) *v = r.Float();
		for (int* v : { &n.VertPool, &n.Surf, &n.Back, &n.Front, &n.Plane, &n.Zone0, &n.Zone1, &n.NumVertices, &n.Leaf0, &n.Leaf1 }) *v = r.Int();
		return n;
	});
	m.Surfaces = r.List([&]
	{
		BspSurface s{ r.Of(Map.Textures), (uint32_t)r.Int() };
		for (int* v : { &s.pBase, &s.vNormal, &s.vTextureU, &s.vTextureV, &s.LightMap, &s.PanU, &s.PanV }) *v = r.Int();
		return s;
	});
	m.LightMap = r.List([&] { LightMapIndex l; for (float* v : { &l.PanX, &l.PanY, &l.UScale, &l.VScale }) *v = r.Float(); l.UClamp = r.Int(); l.VClamp = r.Int(); return l; });
	m.Zones = r.List([&] { return r.Of(Map.Actors); });
	if (fgetc(r.File) != EOF) { fprintf(stderr, "Level: there is more in it than expected\n"); exit(1); }
	return true;
}

UModel::Region UModel::FindRegion(const vec3& p) const
{
	for (const BspNode* node = &Nodes[0];;)
	{
		const float side = p.x * node->PlaneX + p.y * node->PlaneY + p.z * node->PlaneZ + 1.0f * -node->PlaneW;
		const int next = node->Front >= 0 && side >= 0.0f ? node->Front : side <= 0.0f ? node->Back : -1;
		if (next >= 0) { node = &Nodes[next]; continue; }
		const int zone = side >= 0.0f ? node->Zone1 : node->Zone0;
		return { zone, side >= 0.0f ? node->Leaf1 : node->Leaf0, Zones[zone] };
	}
}

int main(int count, char** args)
{
	if (count < 3 || !Read(args[1])) { fprintf(stderr, "exporter <level> <folder>\n"); return 1; }
	Casters casters;
	TerrainRefine terrain(&Map.Model);
	terrain.Load(casters);
	ModExport::Write(terrain, casters, args[2]);
}
