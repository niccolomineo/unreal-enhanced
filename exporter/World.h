#pragma once

// The maths, and the level of the game as tools/world.py wrote it down

#include <algorithm>
#include <array>
#include <atomic>
#include <cfloat>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>

struct vec2
{
	float x = 0.0f, y = 0.0f;
	vec2() = default;
	explicit vec2(float v) : x(v), y(v) {}
	vec2(float x, float y) : x(x), y(y) {}
	float& operator[](int i) { return i == 0 ? x : y; }
	float operator[](int i) const { return i == 0 ? x : y; }
};

template<typename T> struct Vector3
{
	T x = 0, y = 0, z = 0;
	Vector3() = default;
	explicit Vector3(T v) : x(v), y(v), z(v) {}
	Vector3(T x, T y, T z) : x(x), y(y), z(z) {}
	Vector3(const vec2& a, T z) : x(a.x), y(a.y), z(z) {}
	template<typename U> explicit Vector3(const Vector3<U>& v) : x((T)v.x), y((T)v.y), z((T)v.z) {}
	T& operator[](int i) { return i == 0 ? x : i == 1 ? y : z; }
	T operator[](int i) const { return i == 0 ? x : i == 1 ? y : z; }
	vec2 xy() const { return vec2(x, y); }
	Vector3 operator-() const { return { -x, -y, -z }; }
	Vector3& operator+=(const Vector3& b) { x += b.x; y += b.y; z += b.z; return *this; }
	Vector3& operator-=(const Vector3& b) { x -= b.x; y -= b.y; z -= b.z; return *this; }
	Vector3& operator*=(const Vector3& b) { x *= b.x; y *= b.y; z *= b.z; return *this; }
	Vector3& operator*=(T b) { x *= b; y *= b; z *= b; return *this; }
	friend Vector3 operator+(const Vector3& a, const Vector3& b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
	friend Vector3 operator-(const Vector3& a, const Vector3& b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
	friend Vector3 operator*(const Vector3& a, const Vector3& b) { return { a.x * b.x, a.y * b.y, a.z * b.z }; }
	friend Vector3 operator*(const Vector3& a, T b) { return { a.x * b, a.y * b, a.z * b }; }
	friend Vector3 operator*(T a, const Vector3& b) { return { a * b.x, a * b.y, a * b.z }; }
	friend Vector3 operator/(const Vector3& a, T b) { return { a.x / b, a.y / b, a.z / b }; }
	friend bool operator==(const Vector3& a, const Vector3& b) { return a.x == b.x && a.y == b.y && a.z == b.z; }
};
typedef Vector3<float> vec3;
typedef Vector3<double> dvec3;

struct vec4
{
	float x = 0.0f, y = 0.0f, z = 0.0f, w = 0.0f;
	vec4() = default;
	explicit vec4(float v) : x(v), y(v), z(v), w(v) {}
	vec4(const vec3& v, float w) : x(v.x), y(v.y), z(v.z), w(w) {}
	vec4(float x, float y, float z, float w) : x(x), y(y), z(z), w(w) {}
	float& operator[](int i) { return i == 0 ? x : i == 1 ? y : i == 2 ? z : w; }
	float operator[](int i) const { return i == 0 ? x : i == 1 ? y : i == 2 ? z : w; }
	vec2 xy() const { return { x, y }; }
	vec3 xyz() const { return { x, y, z }; }
	vec4& operator+=(const vec4& b) { x += b.x; y += b.y; z += b.z; w += b.w; return *this; }
};

inline vec2 operator+(const vec2& a, const vec2& b) { return { a.x + b.x, a.y + b.y }; }
inline vec2 operator-(const vec2& a, const vec2& b) { return { a.x - b.x, a.y - b.y }; }
inline vec2 operator*(const vec2& a, float b) { return { a.x * b, a.y * b }; }
inline vec4 operator+(const vec4& a, const vec4& b) { return { a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w }; }
inline vec4 operator-(const vec4& a, const vec4& b) { return { a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w }; }
inline vec4 operator*(const vec4& a, float b) { return { a.x * b, a.y * b, a.z * b, a.w * b }; }

inline float dot(const vec2& a, const vec2& b) { return a.x * b.x + a.y * b.y; }
inline float dot(const vec3& a, const vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline double dot(const dvec3& a, const dvec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline float length(const vec2& v) { return std::sqrt(dot(v, v)); }
inline float length(const vec3& v) { return std::sqrt(dot(v, v)); }
inline double length(const dvec3& v) { return std::sqrt(dot(v, v)); }
inline vec3 normalize(const vec3& v) { const float l = length(v); return l > FLT_EPSILON ? v / l : vec3(0.0f); }
inline dvec3 normalize(const dvec3& v) { const double l = length(v); return l > FLT_EPSILON ? v / l : dvec3(0.0); }
template<typename T> Vector3<T> cross(const Vector3<T>& a, const Vector3<T>& b) { return { a.y * b.z - b.y * a.z, a.z * b.x - b.z * a.x, a.x * b.y - b.x * a.y }; }
template<typename T> T clamp(T v, T lo, T hi) { return std::max(std::min(v, hi), lo); }
template<typename T> T mix(const T& a, const T& b, float t) { return a * (1.0f - t) + b * t; }

// Turned, made larger and moved: three columns and a place
struct Turn
{
	vec3 X = vec3(1.0f, 0.0f, 0.0f), Y = vec3(0.0f, 1.0f, 0.0f), Z = vec3(0.0f, 0.0f, 1.0f), At;
	static Turn Move(const vec3& to) { Turn t; t.At = to; return t; }
	static Turn Scale(const vec3& by) { Turn t; t.X.x = by.x; t.Y.y = by.y; t.Z.z = by.z; return t; }
	static Turn Rotate(const std::array<int, 3>& r) // pitch, yaw, roll: 65536 are a whole turn
	{
		auto angle = [](int a) { return (float)(a & 0xffff) * (3.14159265359f / 32768.0f); };
		const float sp = std::sin(angle(r[0])), cp = std::cos(angle(r[0])), sy = std::sin(angle(r[1])), cy = std::cos(angle(r[1])), sr = std::sin(angle(r[2])), cr = std::cos(angle(r[2]));
		Turn t;
		t.X = { cp * cy, cp * sy, sp };
		t.Y = { sr * sp * cy - cr * sy, sr * sp * sy + cr * cy, -sr * cp };
		t.Z = { -(cr * sp * cy + sr * sy), sr * cy - cr * sp * sy, cr * cp };
		return t;
	}
	vec3 Way(const vec3& v) const { return X * v.x + Y * v.y + Z * v.z; }
	vec3 operator*(const vec3& v) const { return Way(v) + At; }
	Turn operator*(const Turn& b) const { Turn t; t.X = Way(b.X); t.Y = Way(b.Y); t.Z = Way(b.Z); t.At = *this * b.At; return t; }
};

struct BBox
{
	vec3 min, max;
	vec3 center() const { return max * 0.5f + min * 0.5f; }
	vec3 extents() const { return max * 0.5f - min * 0.5f; } // half its size
};

// Runs f(0) .. f(count - 1) at the same time
template<typename F> void ParallelFor(int count, const F& f)
{
	std::atomic<int> next{ 0 };
	std::vector<std::thread> threads;
	for (int i = 0; i < std::min(count, std::max(1, (int)std::thread::hardware_concurrency() - 2)); i++)
		threads.emplace_back([&] { for (int k; (k = next++) < count;) f(k); });
	for (std::thread& t : threads)
		t.join();
}

// The level. What is not here the game has, but it is not needed
enum { PF_Invisible = 1, PF_Masked = 2, PF_Translucent = 4, PF_NotSolid = 8, PF_Modulated = 0x40, PF_FakeBackdrop = 0x80, PF_TwoSided = 0x100, PF_AutoUPan = 0x200, PF_AutoVPan = 0x400, PF_BigWavy = 0x1000, PF_SmallWavy = 0x2000, PF_SpecialLit = 0x100000, PF_Unlit = 0x400000, PF_Portal = 0x4000000, PF_Mirrored = 0x8000000 };

struct UTexture
{
	std::string Package, Name;
	int Width = 0, Height = 0;
	uint32_t Flags = 0;
	float Scale = 1.0f;
	bool Moves = false;
	std::vector<uint8_t> Pixels; // places in the Palette
	std::vector<vec3> Palette;   // 0 to 1
	bool Readable() const { return !Palette.empty() && Pixels.size() == (size_t)Width * Height; }
};

struct UMesh // as it stands in its first frame
{
	struct Corner { vec3 Point; vec2 UV; };
	struct Part { uint32_t Flags; UTexture* Texture; std::vector<Corner> Corners; };
	std::string Name;
	vec3 Scale, Origin;
	std::array<int, 3> Turned;
	std::vector<Part> Parts;
	Turn ToObject() const { return Turn::Rotate(Turned) * Turn::Scale(Scale) * Turn::Move(-Origin); }
};

struct Poly { UTexture* Texture; uint32_t Flags; vec3 Base, Normal, U, V; int PanU, PanV; std::vector<vec3> Corners; }; // a side of a moving part

struct UActor
{
	std::string Name;
	std::vector<std::string> Kinds; // its class and those that one comes from
	vec3 Location, PrePivot, MainScale;
	std::array<int, 3> Rotation;
	float DrawScale;
	int LightType, LightEffect, LightBrightness, LightHue, LightSaturation, LightRadius, LightCone, LightPhase;
	bool Static, Hidden, NoDelete, Corona, SpecialLit, Water;
	UMesh* Mesh = nullptr;
	std::vector<Poly> Brush;
	BBox BrushBox;
	bool IsA(const char* kind) const { return std::find(Kinds.begin(), Kinds.end(), kind) != Kinds.end(); }
	float Reach() const { return (LightRadius + 1) * 25.0f; }
};

struct BspNode { float PlaneX, PlaneY, PlaneZ, PlaneW; int VertPool, Surf, Back, Front, Plane, Zone0, Zone1, NumVertices, Leaf0, Leaf1; };
struct BspSurface { UTexture* Material; uint32_t PolyFlags; int pBase, vNormal, vTextureU, vTextureV, LightMap, PanU, PanV; };
struct LightMapIndex { float PanX, PanY, UScale, VScale; int UClamp, VClamp; };

struct UModel
{
	std::vector<vec3> Vectors, Points;
	std::vector<int> Vertices; // places in Points
	std::vector<BspNode> Nodes;
	std::vector<BspSurface> Surfaces;
	std::vector<LightMapIndex> LightMap;
	std::vector<UActor*> Zones; // nullptr: nothing special

	struct Region { int Zone, Leaf; UActor* Actor; };
	Region FindRegion(const vec3& p) const;
	bool InSky(const BspNode& node) const { return IsSky(node.Zone0) || IsSky(node.Zone1); }
	bool IsSky(int zone) const { return Zones[zone] && Zones[zone]->IsA("SkyZoneInfo"); }
};

struct World
{
	std::vector<std::unique_ptr<UTexture>> Textures;
	std::vector<std::unique_ptr<UMesh>> Meshes;
	std::vector<std::unique_ptr<UActor>> Actors;
	UModel Model;
};
extern World Map;

