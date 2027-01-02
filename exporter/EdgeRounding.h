#pragma once

#include "NaturalRock.h"

// Wears down every edge of a set of flat polygons, outward and inward ones alike.
// The polygons are cut finely beside their edges, welded into one surface without gaps, and that surface is smoothed.
// Where nothing continues the surface (ground, water, glass) its border stays exactly where it was.
class EdgeRounding
{
public:
	struct Polygon
	{
		std::vector<vec3> Points;
		vec3 Normal;
		float Strip = 128.0f; // length of the pieces along its edges
		float Wear = 0.0f;    // 0 = worn evenly, 1 = chipped, as old stone and wood
		float Reach = 0.0f;   // how far from its edges it is worn; 0 = as the rest
	};
	struct Face // what a polygon has become: triangles over the vertices below
	{
		std::vector<uint32_t> Vertices, Indices;
		std::vector<vec3> Core; // the part of it that surely still hides what is behind
	};
	std::vector<vec3> Flat, Curved, Normals;
	std::vector<Face> Faces;
	int Rounds = 0; // it took to settle

	void Build(const std::vector<Polygon>& polygons, float reach, bool parallel);

private:
	struct Edge { vec3 A, Along, Inward; float Length, Reach; int Plane; bool Open, Outward; float Want; };
	static constexpr float Close = 0.2f; // points nearer than this are the same one

	struct Grid
	{
		float Size;
		std::unordered_map<uint64_t, std::vector<int>> Cells;
		static uint64_t Key(int x, int y, int z) { return ((uint64_t)(x & 0x1fffff) << 42) | ((uint64_t)(y & 0x1fffff) << 21) | (uint64_t)(z & 0x1fffff); }
		int Of(float v) const { return (int)std::floor(v / Size); }

		// Every cell a segment passes through, with some slack
		template<typename Visit> void Along(const vec3& a, const vec3& b, const Visit& visit) const
		{
			int steps = (int)(length(b - a) / (Size * 0.5f)) + 1;
			uint64_t seen[27]; int count = 0; // neighbouring steps mostly repeat the same cells
			for (int i = 0; i <= steps; i++)
			{
				vec3 p = mix(a, b, (float)i / steps);
				uint64_t now[27]; int n = 0;
				for (int x = Of(p.x - 1.0f); x <= Of(p.x + 1.0f); x++)
				for (int y = Of(p.y - 1.0f); y <= Of(p.y + 1.0f); y++)
				for (int z = Of(p.z - 1.0f); z <= Of(p.z + 1.0f); z++)
				{
					uint64_t key = Key(x, y, z);
					now[n++] = key;
					if (std::find(seen, seen + count, key) == seen + count)
						visit(key);
				}
				std::copy(now, now + n, seen);
				count = n;
			}
		}
		void Add(const vec3& a, const vec3& b, int item)
		{
			Along(a, b, [&](uint64_t key) { auto& cell = Cells[key]; if (cell.empty() || cell.back() != item) cell.push_back(item); });
		}
		template<typename Visit> void Find(const vec3& a, const vec3& b, const Visit& visit) const
		{
			Along(a, b, [&](uint64_t key) { auto it = Cells.find(key); if (it != Cells.end()) for (int item : it->second) visit(item); });
		}
	};

	static void Split(const std::vector<vec3>& polygon, const vec3& normal, float at, std::vector<vec3>& below, std::vector<vec3>& above);
	int Weld(const vec3& p);
	void ComputeNormals(const std::vector<vec3>& points, std::vector<vec3>& normals) const;

	Grid Points;
	std::vector<uint32_t> Triangles;
};

inline void EdgeRounding::Split(const std::vector<vec3>& polygon, const vec3& normal, float at, std::vector<vec3>& below, std::vector<vec3>& above)
{
	below.clear();
	above.clear();
	for (size_t i = 0; i < polygon.size(); i++)
	{
		const vec3& a = polygon[i];
		const vec3& b = polygon[(i + 1) % polygon.size()];
		float da = dot(a, normal) - at, db = dot(b, normal) - at;
		if (da < Close) below.push_back(a);
		if (da > -Close) above.push_back(a);
		if ((da <= -Close && db >= Close) || (da >= Close && db <= -Close))
		{
			vec3 p = mix(a, b, da / (da - db));
			below.push_back(p);
			above.push_back(p);
		}
	}
}

inline int EdgeRounding::Weld(const vec3& p)
{
	for (int x = Points.Of(p.x - Close); x <= Points.Of(p.x + Close); x++)
	for (int y = Points.Of(p.y - Close); y <= Points.Of(p.y + Close); y++)
	for (int z = Points.Of(p.z - Close); z <= Points.Of(p.z + Close); z++)
	{
		auto it = Points.Cells.find(Grid::Key(x, y, z));
		if (it == Points.Cells.end())
			continue;
		for (int i : it->second)
		{
			vec3 d = Flat[i] - p;
			if (dot(d, d) < Close * Close)
				return i;
		}
	}
	Points.Cells[Grid::Key(Points.Of(p.x), Points.Of(p.y), Points.Of(p.z))].push_back((int)Flat.size());
	Flat.push_back(p);
	return (int)Flat.size() - 1;
}

inline void EdgeRounding::ComputeNormals(const std::vector<vec3>& points, std::vector<vec3>& normals) const
{
	normals.assign(points.size(), vec3(0.0f));
	for (size_t i = 0; i < Triangles.size(); i += 3)
	{
		const uint32_t* t = &Triangles[i];
		vec3 n = cross(points[t[1]] - points[t[0]], points[t[2]] - points[t[0]]); // large faces count for more, so they stay flat
		for (int k = 0; k < 3; k++)
			normals[t[k]] += n;
	}
	for (vec3& n : normals)
		n = normalize(n);
}

inline void EdgeRounding::Build(const std::vector<Polygon>& polygons, float reach, bool parallel)
{
	auto run = [&](int count, const auto& work)
	{
		if (parallel)
			ParallelFor(count, work);
		else
			for (int i = 0; i < count; i++) work(i);
	};
	Faces.assign(polygons.size(), {});

	// Which polygons lie on the same plane
	std::vector<vec4> planes;
	std::vector<int> planeOf(polygons.size());
	std::vector<std::vector<int>> onPlane;
	std::vector<Edge> edges;
	std::vector<int> firstEdge;
	Grid edgeGrid{ 64.0f };
	for (size_t i = 0; i < polygons.size(); i++)
	{
		const Polygon& polygon = polygons[i];
		float w = dot(polygon.Points[0], polygon.Normal);
		int found = -1;
		for (size_t k = 0; k < planes.size() && found < 0; k++)
			if (std::abs(planes[k].w - w) < 0.5f && dot(planes[k].xyz(), polygon.Normal) > 0.99995f)
				found = (int)k;
		if (found < 0)
		{
			found = (int)planes.size();
			planes.push_back(vec4(polygon.Normal, w));
			onPlane.push_back({});
		}
		planeOf[i] = found;
		onPlane[found].push_back((int)i);

		firstEdge.push_back((int)edges.size());
		vec3 middle(0.0f);
		for (const vec3& p : polygon.Points)
			middle += p * (1.0f / polygon.Points.size());
		for (size_t k = 0; k < polygon.Points.size(); k++)
		{
			vec3 a = polygon.Points[k], d = polygon.Points[(k + 1) % polygon.Points.size()] - a;
			float len = length(d);
			vec3 along = normalize(d), inward = normalize(cross(polygon.Normal, along));
			if (dot(inward, middle - a) < 0.0f)
				inward = -inward;
			edges.push_back({ a, along, inward, len, 0.0f, found, false, false, polygon.Reach > 0.0f ? polygon.Reach : reach });
			if (len > Close)
				edgeGrid.Add(a, a + d, (int)edges.size() - 1);
		}
	}
	firstEdge.push_back((int)edges.size());

	// An edge is worth rounding where the surface bends at it. How far the rounding reaches is found next.
	run((int)edges.size(), [&](int i)
	{
		Edge& e = edges[i];
		if (e.Length <= Close)
			return;
		bool bends = false, open = true;
		edgeGrid.Find(e.A, e.A + e.Along * e.Length, [&](int j)
		{
			const Edge& f = edges[j];
			if (j == i || std::abs(dot(e.Along, f.Along)) < 0.999f)
				return;
			vec3 d = f.A - e.A;
			float t0 = dot(d, e.Along), t1 = t0 + f.Length * dot(f.Along, e.Along);
			vec3 off = d - e.Along * t0;
			if (dot(off, off) > 0.25f || std::max(t0, t1) < 0.5f || std::min(t0, t1) > e.Length - 0.5f)
				return;
			const vec3 n = planes[e.Plane].xyz(), m = planes[f.Plane].xyz();
			if (e.Plane == f.Plane && dot(e.Inward, f.Inward) > 0.0f)
				return; // the same border seen from another polygon lying on this one
			open = false;
			if (dot(n, m) < 0.995f)
			{
				bends = true;
				e.Outward = e.Outward || dot(f.Inward, n) < 0.0f;
			}
		});
		e.Open = open;
		if (bends || open)
			e.Reach = e.Want;
	});

	// No further than halfway to the edge on the other side of the same face: columns come out truly round
	std::vector<float> limit(edges.size());
	run((int)onPlane.size(), [&](int plane)
	{
		std::vector<int> sharp;
		for (int p : onPlane[plane])
			for (int i = firstEdge[p]; i < firstEdge[p + 1]; i++)
				if (edges[i].Reach > 0.0f)
					sharp.push_back(i);
		for (int i : sharp)
		{
			const Edge& e = edges[i];
			float width = reach * 2.0f;
			for (int j : sharp)
			{
				const Edge& f = edges[j];
				if (std::abs(dot(e.Along, f.Along)) < 0.7f)
					continue;
				vec3 d = f.A - e.A;
				float t0 = dot(d, e.Along), t1 = t0 + f.Length * dot(f.Along, e.Along), h0 = dot(d, e.Inward), h1 = h0 + f.Length * dot(f.Along, e.Inward);
				if (std::min(h0, h1) < 1.5f || std::max(t0, t1) < 0.5f || std::min(t0, t1) > e.Length - 0.5f)
					continue;
				float at0 = std::clamp((0.0f - t0) / (t1 - t0), 0.0f, 1.0f), at1 = std::clamp((e.Length - t0) / (t1 - t0), 0.0f, 1.0f);
				width = std::min(width, std::min(h0 + (h1 - h0) * at0, h0 + (h1 - h0) * at1));
			}
			limit[i] = width * 0.5f;
		}
	});
	for (size_t i = 0; i < edges.size(); i++)
		if (edges[i].Reach > 0.0f)
			edges[i].Reach = std::min(edges[i].Reach, limit[i]);

	// Cut every polygon along the edges it runs beside
	std::vector<std::vector<std::vector<vec3>>> pieces(polygons.size());
	std::vector<std::vector<int>> beside(polygons.size()); // the edges each polygon bends at
	run((int)polygons.size(), [&](int p)
	{
		pieces[p] = { polygons[p].Points };
		Faces[p].Core = polygons[p].Points;
		std::vector<vec3> below, above;
		struct Line { vec3 At, Normal; };
		std::vector<Line> done; // cuts made, and the sides of the polygon itself: another one hardly apart would only leave slivers
		for (int i = firstEdge[p]; i < firstEdge[p + 1]; i++)
			done.push_back({ edges[i].A, edges[i].Inward });
		for (int q : onPlane[planeOf[p]])
		{
			for (int i = firstEdge[q]; i < firstEdge[q + 1]; i++)
			{
				const Edge& e = edges[i];
				if (e.Reach <= 0.0f)
					continue;
				float t0 = 1e30f, t1 = -1e30f, h0 = 1e30f, h1 = -1e30f;
				for (const vec3& v : polygons[p].Points)
				{
					vec3 d = v - e.A;
					t0 = std::min(t0, dot(d, e.Along)); t1 = std::max(t1, dot(d, e.Along));
					h0 = std::min(h0, dot(d, e.Inward)); h1 = std::max(h1, dot(d, e.Inward));
				}
				if (t1 < -Close || t0 > e.Length + Close || h1 < Close || h0 > e.Reach || (q != p && h0 < -Close))
					continue;
				if (!e.Open)
					beside[p].push_back(i);
				static const float parts[] = { 0.12f, 0.3f, 0.6f, 1.0f, 0.2f, 0.5f, 1.0f, 0.4f, 1.0f }; // fewer where the edge is small
				const int first = e.Reach > 14.0f ? 0 : e.Reach > 5.0f ? 4 : 7, last = e.Reach > 14.0f ? 4 : e.Reach > 5.0f ? 7 : 9;
				for (int row = first; row < last; row++)
				{
					const float part = parts[row];
					float at = dot(e.A, e.Inward) + e.Reach * part;
					vec3 from = e.A + e.Inward * (e.Reach * part) + e.Along * t0, to = from + e.Along * (t1 - t0);
					bool repeated = false;
					for (const Line& line : done)
						repeated = repeated || (std::abs(dot(from - line.At, line.Normal)) < e.Reach * 0.08f && std::abs(dot(to - line.At, line.Normal)) < e.Reach * 0.08f);
					if (repeated || pieces[p].size() > 600)
						continue;
					done.push_back({ from, e.Inward });
					std::vector<std::vector<vec3>> next;
					for (const std::vector<vec3>& piece : pieces[p])
					{
						Split(piece, e.Inward, at, below, above);
						if (below.size() >= 3) next.push_back(below);
						if (above.size() >= 3) next.push_back(above);
					}
					pieces[p] = std::move(next);
				}
				const int strips = (int)(e.Length / polygons[p].Strip);
				for (int k = 1; k < strips; k++)
				{
					float t = e.Length * k / strips;
					if (t < t0 || t > t1)
						continue;
					// and crosswise now and then, only the strip itself
					float at = dot(e.A, e.Along) + t, edge = dot(e.A, e.Inward) + e.Reach + Close;
					std::vector<std::vector<vec3>> next;
					for (std::vector<vec3>& piece : pieces[p])
					{
						bool inStrip = pieces[p].size() < 1500;
						for (const vec3& v : piece)
							inStrip = inStrip && dot(v, e.Inward) < edge;
						if (inStrip)
							Split(piece, e.Along, at, below, above);
						if (inStrip && below.size() >= 3 && above.size() >= 3)
						{
							next.push_back(below);
							next.push_back(above);
						}
						else
							next.push_back(std::move(piece));
					}
					pieces[p] = std::move(next);
				}
				if (e.Outward && !Faces[p].Core.empty())
				{
					Split(Faces[p].Core, e.Inward, dot(e.A, e.Inward) + e.Reach * 0.45f, below, above);
					Faces[p].Core = above.size() >= 3 ? above : std::vector<vec3>();
				}
			}
		}
	});

	// Weld, and give each piece the points its neighbours have on its sides
	Points.Size = 16.0f;
	Points.Cells.clear();
	Flat.clear();
	std::vector<std::vector<std::vector<int>>> corners(polygons.size());
	for (size_t p = 0; p < pieces.size(); p++)
	{
		for (const std::vector<vec3>& piece : pieces[p])
		{
			std::vector<int> ids;
			for (const vec3& v : piece)
			{
				int id = Weld(v);
				if (std::find(ids.begin(), ids.end(), id) == ids.end())
					ids.push_back(id);
			}
			if (ids.size() >= 3)
				corners[p].push_back(std::move(ids));
		}
	}
	run((int)corners.size(), [&](int p)
	{
		for (std::vector<int>& piece : corners[p])
		{
			std::vector<int> full;
			for (size_t k = 0; k < piece.size(); k++)
			{
				int a = piece[k], b = piece[(k + 1) % piece.size()];
				vec3 d = Flat[b] - Flat[a];
				float len = length(d);
				d = normalize(d);
				std::vector<std::pair<float, int>> between;
				Points.Find(Flat[a], Flat[b], [&](int v)
				{
					vec3 o = Flat[v] - Flat[a];
					float t = dot(o, d);
					vec3 off = o - d * t;
					if (v != a && v != b && t > Close && t < len - Close && dot(off, off) < 0.09f)
						between.push_back({ t, v });
				});
				std::sort(between.begin(), between.end());
				full.push_back(a);
				for (auto& it : between)
					if (std::find(piece.begin(), piece.end(), it.second) == piece.end() && std::find(full.begin(), full.end(), it.second) == full.end())
						full.push_back(it.second);
			}
			piece = std::move(full);
		}
	});

	Triangles.clear();
	std::vector<size_t> faceStart;
	for (size_t p = 0; p < corners.size(); p++)
	{
		faceStart.push_back(Triangles.size());
		for (const std::vector<int>& piece : corners[p])
		{
			auto add = [&](int a, int b, int c)
			{
				vec3 n = cross(Flat[b] - Flat[a], Flat[c] - Flat[a]);
				if (dot(n, n) < 1e-6f)
					return;
				if (dot(n, polygons[p].Normal) < 0.0f)
					std::swap(b, c);
				Triangles.insert(Triangles.end(), { (uint32_t)a, (uint32_t)b, (uint32_t)c });
			};
			if (piece.size() <= 3)
			{
				add(piece[0], piece[1], piece[2]);
				continue;
			}
			vec3 middle(0.0f); // of its area: the points may crowd on one side
			float area = 0.0f;
			for (size_t k = 2; k < piece.size(); k++)
			{
				vec3 a = Flat[piece[0]], b = Flat[piece[k - 1]], d = Flat[piece[k]];
				float part = length(cross(b - a, d - a));
				middle += (a + b + d) * (part / 3.0f);
				area += part;
			}
			if (area < 0.01f)
				continue;
			middle = middle * (1.0f / area);
			int c = (int)Flat.size();
			Flat.push_back(middle);
			for (size_t k = 0; k < piece.size(); k++)
				add(c, piece[k], piece[(k + 1) % piece.size()]);
		}
	}
	faceStart.push_back(Triangles.size());

	run((int)Faces.size(), [&](int p)
	{
		std::unordered_map<uint32_t, uint32_t> local;
		for (size_t i = faceStart[p]; i < faceStart[p + 1]; i++)
		{
			auto it = local.insert({ Triangles[i], (uint32_t)Faces[p].Vertices.size() });
			if (it.second)
				Faces[p].Vertices.push_back(Triangles[i]);
			Faces[p].Indices.push_back(it.first->second);
		}
	});

	// Only what lies beside a bend moves, and never a border with nothing beyond it
	std::vector<uint8_t> moves(Flat.size(), 0), border(Flat.size(), 0);
	for (size_t p = 0; p < Faces.size(); p++)
	{
		for (uint32_t v : Faces[p].Vertices)
		{
			for (size_t k = 0; k < beside[p].size() && !moves[v]; k++)
			{
				const Edge& e = edges[beside[p][k]];
				vec3 d = Flat[v] - e.A;
				float t = dot(d, e.Along), h = dot(d, e.Inward);
				moves[v] = t > -Close && t < e.Length + Close && h > -Close && h < e.Reach - Close;
			}
		}
	}
	// Every side of every triangle, once, with how many triangles have it
	const int buckets = 64;
	std::vector<std::vector<uint64_t>> sides(buckets);
	std::vector<std::vector<int>> shared(buckets);
	const uint64_t perBucket = Flat.size() / buckets + 1;
	for (std::vector<uint64_t>& bucket : sides)
		bucket.reserve(Triangles.size() / buckets * 2);
	for (size_t i = 0; i < Triangles.size(); i++)
	{
		uint64_t a = Triangles[i], b = Triangles[i / 3 * 3 + (i + 1) % 3];
		if (a > b) std::swap(a, b);
		sides[a / perBucket].push_back(a << 32 | b);
	}
	run(buckets, [&](int k)
	{
		std::vector<uint64_t>& bucket = sides[k];
		std::sort(bucket.begin(), bucket.end());
		size_t n = 0;
		for (size_t i = 0; i < bucket.size(); i++)
		{
			if (n > 0 && bucket[n - 1] == bucket[i]) { shared[k].back()++; continue; }
			bucket[n++] = bucket[i];
			shared[k].push_back(1);
		}
		bucket.resize(n);
	});
	struct Link { int To; float Weight, Back; }; // Back = the weight of this same link seen from the other end
	struct List { Link* First; int Count; Link* begin() const { return First; } Link* end() const { return First + Count; } };
	std::vector<List> links(Flat.size(), { nullptr, 0 });
	for (const std::vector<uint64_t>& bucket : sides)
		for (uint64_t side : bucket) { links[side >> 32].Count++; links[side & 0xffffffff].Count++; }
	size_t linkCount = 0;
	for (const List& list : links)
		linkCount += list.Count;
	std::vector<Link> store(linkCount);
	linkCount = 0;
	for (List& list : links) { list.First = store.data() + linkCount; linkCount += list.Count; list.Count = 0; }
	std::vector<float> total(Flat.size(), 0.0f);
	for (int k = 0; k < buckets; k++)
	{
		for (size_t i = 0; i < sides[k].size(); i++)
		{
			int a = (int)(sides[k][i] >> 32), b = (int)(sides[k][i] & 0xffffffff);
			float w = 1.0f / std::max(length(Flat[b] - Flat[a]), 0.05f);
			links[a].First[links[a].Count++] = { b, w, w };
			links[b].First[links[b].Count++] = { a, w, w };
			total[a] += w;
			total[b] += w;
			if (shared[k][i] != 2)
				border[a] = border[b] = 1;
		}
	}
	std::vector<int> active; // what moves, and what it hangs on
	std::vector<uint8_t> near(Flat.size(), 0);
	for (size_t i = 0; i < Flat.size(); i++)
	{
		moves[i] = moves[i] && !border[i];
		if (moves[i])
		{
			near[i] = 1;
			for (const Link& l : links[i])
				near[l.To] = 1;
		}
	}
	for (size_t i = 0; i < Flat.size(); i++)
	{
		if (near[i])
			active.push_back((int)i);
		for (Link& l : links[i])
		{
			l.Weight /= total[i];
			l.Back /= total[l.To];
		}
	}

	// The surface that bends the least: leaves each side along it, turns evenly in between.
	// Least squares over the bend at every point, solved by conjugate gradients.
	const int block = 2048, blocks = ((int)active.size() + block - 1) / block;
	auto each = [&](const auto& work)
	{
		run(blocks, [&](int b) { for (int k = b * block; k < std::min((b + 1) * block, (int)active.size()); k++) work(active[k]); });
	};
	auto product = [&](const std::vector<vec3>& a, const std::vector<vec3>& b)
	{
		std::vector<double> parts(blocks, 0.0);
		run(blocks, [&](int k) { for (int i = k * block; i < std::min((k + 1) * block, (int)active.size()); i++) parts[k] += dot(a[active[i]], b[active[i]]); });
		double sum = 0.0;
		for (double part : parts)
			sum += part;
		return sum;
	};
	const vec3 zero(0.0f);
	std::vector<vec3> bend(Flat.size(), zero), slide(Flat.size(), zero), rest(Flat.size(), zero), eased(Flat.size(), zero), way(Flat.size(), zero), image(Flat.size(), zero);
	std::vector<float> ease(Flat.size(), 0.0f), weight(Flat.size(), 0.0f);
	auto bendOf = [&](const std::vector<vec3>& field, int i)
	{
		vec3 sum(0.0f);
		for (const Link& l : links[i])
			sum += (field[l.To] - field[i]) * l.Weight;
		return sum;
	};
	auto spread = [&](int i) // how a move of this point would change all bends around it
	{
		vec3 sum = -bend[i];
		for (const Link& l : links[i])
			sum += bend[l.To] * l.Back;
		return sum;
	};
	// Points stand closer near an edge: without this the bend would gather there and leave it half sharp
	for (size_t i = 0; i < Flat.size(); i++)
	{
		float apart = links[i].Count == 0 ? reach : links[i].Count / total[i];
		weight[i] = border[i] ? 0.0f : std::clamp(std::pow(reach * 0.25f / apart, 1.5f), 0.02f, 50.0f);
	}
	Curved = Flat;
	ComputeNormals(Flat, Normals);
	each([&](int i)
	{
		// The part along the surface comes from the uneven cutting, not from a bend: left in, it would drag the texture
		vec3 p = bendOf(Flat, i);
		slide[i] = p - Normals[i] * dot(p, Normals[i]);
		bend[i] = (p - slide[i]) * weight[i];
		float own = weight[i];
		for (const Link& l : links[i])
			own += l.Back * l.Back * weight[l.To];
		ease[i] = moves[i] ? 1.0f / own : 0.0f;
	});
	each([&](int i) { rest[i] = moves[i] ? -spread(i) : zero; eased[i] = way[i] = rest[i] * ease[i]; });
	double left = product(rest, eased);
	const double enough = left * 1e-5;
	for (int round = 0; round < 100 && left > enough; round++)
	{
		each([&](int i) { bend[i] = bendOf(way, i) * weight[i]; });
		each([&](int i) { image[i] = moves[i] ? spread(i) : zero; });
		double along = product(way, image);
		if (along <= 0.0)
			break;
		float step = (float)(left / along);
		each([&](int i) { Curved[i] += way[i] * step; rest[i] -= image[i] * step; eased[i] = rest[i] * ease[i]; });
		double now = product(rest, eased);
		float keep = (float)(now / left);
		left = now;
		each([&](int i) { way[i] = eased[i] + way[i] * keep; });
		Rounds = round + 1;
	}
	std::vector<float> wear(Flat.size(), 1.0f);
	std::vector<uint8_t> owned(Flat.size(), 0);
	bool chipped = false;
	for (size_t p = 0; p < Faces.size(); p++)
	{
		chipped = chipped || polygons[p].Wear > 0.0f;
		for (uint32_t v : Faces[p].Vertices)
		{
			wear[v] = owned[v] ? std::min(wear[v], polygons[p].Wear) : polygons[p].Wear;
			owned[v] = 1;
		}
	}
	for (size_t i = 0; chipped && i < Flat.size(); i++)
	{
		if (wear[i] > 0.0f && moves[i])
			Curved[i] = Flat[i] + (Curved[i] - Flat[i]) * std::max(1.0f + wear[i] * (1.3f * NaturalRock::Noise(Flat[i] * (1.0f / 31.0f)) + 0.9f * NaturalRock::Noise(Flat[i] * (1.0f / 11.0f))), 0.25f);
	}
	ComputeNormals(Curved, Normals);
}
