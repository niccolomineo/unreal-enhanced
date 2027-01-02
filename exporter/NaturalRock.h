#pragma once

#include "World.h"

// The shape of weathered rock, as heights over a smooth surface. Broken blocks inside broken blocks, ledges
// where one layer sticks out over the next, cracks between them. Functions of world position only, so neighbours always agree.
// Four bands from large to small: each finer mesh adds the band it is dense enough to show.
class NaturalRock
{
public:
	enum { Bands = 4 };

	// What the surface is like at a point
	struct Ground
	{
		float Floor = 0.0f; // 1 = a floor one walks on: only gentle unevenness
		float High = 0.0f;  // 1 = out of reach: larger blocks, and they may stick out
		float Vast = 0.0f;  // 1 = part of a cliff, not of a boulder: spurs and hollows as large as a house
		float Deep = 500.0f; // no deeper than this: water or sky meets the rock here, and would show a gap
	};

	struct Relief
	{
		float Height = 0.0f;
		vec3 Slope = vec3(0.0f), CoarseSlope = vec3(0.0f); // with and without the finest band asked for
		vec3 LedgeSlope = vec3(0.0f);                      // of the two largest only: where grass can hold on
		float Hollow = 0.0f;                               // 0 = open, 1 = bottom of a crack
	};

	// Bands 0..last. Slopes cost four times as much: ask for them only when needed
	static Relief At(const vec3& p, const Ground& ground, int last, bool slopes)
	{
		const vec3 warp = vec3(Noise(p * (1.0f / 210.0f)), Noise(p * (1.0f / 210.0f) + vec3(31.0f, 7.0f, 13.0f)), Noise(p * (1.0f / 210.0f) + vec3(5.0f, 43.0f, 29.0f))) * 24.0f
			+ vec3(Noise(p * (1.0f / 61.0f) + vec3(3.0f)), Noise(p * (1.0f / 61.0f) + vec3(17.0f)), Noise(p * (1.0f / 61.0f) + vec3(41.0f))) * 3.0f; // stone breaks along straight lines
		const float step[Bands] = { 14.0f, 7.0f, 3.5f, 2.0f };
		Relief r;
		float open = 1.0f;
		for (int band = 0; band <= last; band++)
		{
			float crack = 0.0f;
			float h = Band(band, p, warp, ground, crack);
			r.Height += h;
			open *= 1.0f - (band == 0 ? 0.0f : 0.45f) * crack * (1.0f - ground.Floor);
			if (!slopes)
				continue;
			const float e = step[band];
			float unused = 0.0f;
			vec3 slope((Band(band, p + vec3(e, 0, 0), warp, ground, unused) - h) / e, (Band(band, p + vec3(0, e, 0), warp, ground, unused) - h) / e, (Band(band, p + vec3(0, 0, e), warp, ground, unused) - h) / e);
			r.CoarseSlope = band == last && last > 0 ? r.CoarseSlope : r.CoarseSlope + slope;
			r.LedgeSlope = band < 2 ? r.LedgeSlope + slope : r.LedgeSlope;
			r.Slope += slope;
		}
		r.Hollow = 1.0f - open;

		// The game still collides with the original wall: within reach the rock is carved in, hardly ever built out
		const float wall = 1.0f - ground.Floor;
		r.Height -= 9.0f * wall * (1.0f - ground.High);
		const float out = 7.0f + 45.0f * ground.High + 110.0f * ground.Vast;
		if (r.Height > 0.0f)
		{
			float keep = std::exp(-r.Height / out);
			r.Height = out * (1.0f - keep);
			r.Slope = r.Slope * keep;
			r.CoarseSlope = r.CoarseSlope * keep;
		}
		else if (r.Height < 0.0f)
		{
			const float deep = std::max(ground.Deep, 0.01f), keep = std::exp(r.Height / deep);
			r.Height = -deep * (1.0f - keep);
			r.Slope = r.Slope * keep;
			r.CoarseSlope = r.CoarseSlope * keep;
		}
		return r;
	}

	static float Noise(const vec3& p)
	{
		int x = (int)std::floor(p.x), y = (int)std::floor(p.y), z = (int)std::floor(p.z);
		float fx = Ease(p.x - x), fy = Ease(p.y - y), fz = Ease(p.z - z);
		auto corner = [&](int i, int j, int k) { return (Hash(x + i, y + j, z + k) & 0xffff) / 32767.5f - 1.0f; };
		auto row = [&](int j, int k) { float a = corner(0, j, k); return a + (corner(1, j, k) - a) * fx; };
		float a = row(0, 0), b = row(0, 1);
		a += (row(1, 0) - a) * fy;
		b += (row(1, 1) - b) * fy;
		return a + (b - a) * fz;
	}

private:
	static float Ease(float t) { return t * t * (3.0f - 2.0f * t); }
	static float Step(float lo, float hi, float x) { return Ease(std::clamp((x - lo) / (hi - lo), 0.0f, 1.0f)); }

	static uint32_t Hash(int x, int y, int z)
	{
		uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + (uint32_t)z * 2246822519u;
		h = (h ^ (h >> 15)) * 2246822519u;
		h = (h ^ (h >> 13)) * 3266489917u;
		return h ^ (h >> 16);
	}

	static float Band(int band, const vec3& p, const vec3& warp, const Ground& ground, float& crack)
	{
		static const float size[Bands] = { 330.0f, 125.0f, 47.0f, 18.0f }, tall[Bands] = { 52.0f, 21.0f, 7.5f, 2.6f }, deep[Bands] = { 14.0f, 11.0f, 5.0f, 1.8f };
		float h = 0.0f;
		if (ground.Floor < 1.0f)
		{
			vec3 q = p + warp * (band == 0 ? 1.0f : band == 1 ? 0.6f : band == 2 ? 0.3f : 0.12f);
			float grow = band == 0 ? 0.55f + 0.25f * ground.High + 1.0f * ground.Vast : band == 1 ? 0.9f + 0.6f * ground.Vast : 1.0f; // a boulder has no room for blocks as deep as a cliff's
			const float bent = 150.0f * Noise(p * (1.0f / 480.0f) + vec3(9.0f, 2.0f, 5.0f)); // the layers of the stone do not lie flat
			q.z += bent;
			float blocks = Blocks(vec3(q.x, q.y, q.z * 1.45f) * (1.0f / size[band]), band, crack); // wider than tall
			h = (blocks * tall[band] - crack * deep[band]) * grow;
			if (band < 2)
				h += Layers(p, p.z + bent + warp.z * 1.3f, band) * grow;
			if (band == 0 && ground.Vast > 0.0f)
			{
				float far = 0.0f;
				h += ground.Vast * (Blocks(vec3(p.x + warp.x * 5.0f, p.y + warp.y * 5.0f, q.z * 0.42f) * (1.0f / 1150.0f), 7, far) * 290.0f - far * 70.0f + 130.0f * Noise(vec3(p.x, p.y, p.z * 0.6f) * (1.0f / 1700.0f) + vec3(4.0f)) - 60.0f);
			}
			h *= 1.0f - ground.Floor;
		}
		if (ground.Floor > 0.0f)
		{
			static const float wide[Bands] = { 270.0f, 95.0f, 36.0f, 13.0f }, high[Bands] = { 3.5f, 2.6f, 1.5f, 0.8f };
			h += Noise(p * (1.0f / wide[band]) + vec3(band * 7.7f)) * high[band] * ground.Floor;
		}
		return h;
	}

	// Broken stone: every block has its own depth and tilt. crack = 1 where two meet
	static float Blocks(const vec3& q, int seed, float& crack)
	{
		const int x = (int)std::floor(q.x), y = (int)std::floor(q.y), z = (int)std::floor(q.z);
		float distance[27], height[27], near = 1e9f, second = 1e9f;
		int n = 0;
		for (int i = -1; i <= 1; i++)
		for (int j = -1; j <= 1; j++)
		for (int k = -1; k <= 1; k++, n++)
		{
			uint32_t h = Hash(x + i, y + j, z + k + seed * 1013);
			vec3 d(q.x - (x + i + 0.1f + 0.8f * (h & 1023) / 1023.0f), q.y - (y + j + 0.1f + 0.8f * (h >> 10 & 1023) / 1023.0f), q.z - (z + k + 0.1f + 0.8f * (h >> 20 & 1023) / 1023.0f));
			distance[n] = std::sqrt(dot(d, d));
			uint32_t g = h * 2654435761u;
			height[n] = ((g & 255) / 127.5f - 1.0f) * 0.4f + dot(d, vec3((g >> 8 & 255) / 127.5f - 1.0f, (g >> 16 & 255) / 127.5f - 1.0f, (g >> 24) / 127.5f - 1.0f)) * 0.8f;
			if (distance[n] < near) { second = near; near = distance[n]; }
			else if (distance[n] < second) second = distance[n];
		}
		float sum = 0.0f, total = 0.0f; // a narrow slope between blocks, however many meet
		for (int i = 0; i < n; i++)
		{
			float w = 1.0f - (distance[i] - near) * (1.0f / 0.09f);
			if (w > 0.0f) { sum += height[i] * w * w; total += w * w; }
		}
		crack = 1.0f - Step(0.0f, 0.06f, second - near);
		return sum / total;
	}

	// Layers of stone, some worn back more than others
	static float Layers(const vec3& p, float height, int band)
	{
		const float thick = band == 0 ? 170.0f : 62.0f, tall = band == 0 ? 20.0f : 8.0f;
		float z = height / thick;
		int layer = (int)std::floor(z);
		float f = z - layer;
		auto depth = [&](int n) { return (Hash(n, band * 31 + 5, 77) & 0xffff) / 32767.5f - 1.0f; };
		float edge = Step(0.88f, 1.0f, f);
		float lasting = 0.5f + 0.5f * Noise(vec3(p.x / (thick * 5.0f), p.y / (thick * 5.0f), z * 0.9f)); // each fades in and out along the wall
		return (depth(layer) + (depth(layer + 1) - depth(layer)) * edge) * tall * lasting;
	}
};
