#pragma once

#include "World.h"

// The water of a level. Lakes are drawn over a copy of the scene, so one looks into them and sees the banks reflected;
// a fall is several veils of water dropping in an arc, with spray around it and mist where it lands. Fires are here too: they flow the same way.
class NaturalWater
{
public:
	enum Kind { None, Hidden, Lake, Fall, Fire }; // Hidden: painted smoke and ripples the new water makes for itself
	struct Sheet // a water polygon of the original level
	{
		const BspNode* Node = nullptr;
		Kind What = None;
		std::vector<vec3> Polygon;
		vec3 Out = vec3(0.0f); // of a fall: away from the rock behind it
		vec3 Light = vec3(0.0f); // and what lies on it besides the sun
	};
	struct Foot { vec3 Place; float Width; }; // where a fall lands

	void Build(const std::vector<Sheet>& sheets);
	float DepthOf(const vec3& eye) const; // under a lake; 0 = not in one
	const std::vector<std::vector<vec3>>& GetLakes() const { return Lakes; }

	std::vector<Foot> Feet;
	std::vector<Sheet> Sheets; // as they were found

private:
	std::vector<std::vector<vec3>> Lakes;
};
