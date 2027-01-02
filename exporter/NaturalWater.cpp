
#include "NaturalWater.h"

void NaturalWater::Build(const std::vector<Sheet>& sheets)
{
	Sheets = sheets;
	for (const Sheet& sheet : sheets)
	{
		if (sheet.What == Lake)
			Lakes.push_back(sheet.Polygon);
		else if (sheet.What == Fall)
		{
			const vec3 side(-sheet.Out.y, sheet.Out.x, 0.0f);
			float left = 1e30f, right = -1e30f, low = 1e30f, high = -1e30f;
			for (const vec3& p : sheet.Polygon)
			{
				left = std::min(left, dot(p, side)); right = std::max(right, dot(p, side));
				low = std::min(low, p.z); high = std::max(high, p.z);
			}
			const vec3 top = sheet.Out * dot(sheet.Polygon[0], sheet.Out) + side * ((left + right) * 0.5f);
			Feet.push_back({ vec3(top.x, top.y, low) + sheet.Out * (40.0f + 38.0f * std::sqrt((high - low) / 475.0f)), right - left }); // the arc it falls in ends here
		}
	}
	std::sort(Feet.begin(), Feet.end(), [](const Foot& a, const Foot& b) { return a.Width > b.Width; });
}

float NaturalWater::DepthOf(const vec3& eye) const
{
	for (const std::vector<vec3>& lake : Lakes)
	{
		if (eye.z >= lake[0].z || eye.z < lake[0].z - 1500.0f)
			continue;
		bool left = false, right = false;
		for (size_t i = 0; i < lake.size(); i++)
		{
			vec3 a = lake[i], ab = lake[(i + 1) % lake.size()] - a;
			float side = ab.x * (eye.y - a.y) - ab.y * (eye.x - a.x);
			left = left || side > 0.0f;
			right = right || side < 0.0f;
		}
		if (!(left && right))
			return lake[0].z - eye.z;
	}
	return 0.0f;
}

