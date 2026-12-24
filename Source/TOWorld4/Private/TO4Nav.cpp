#include "TO4World.h"

namespace to4
{

static const uint32_t kNavMagic = 0x32564E54u; // TNV2
template <class T> static void Put(std::string& o, const T& v) { o.append((const char*)&v, sizeof(T)); }
template <class T> static bool Take(const std::string& d, size_t& at, T& v)
{
	if (at + sizeof(T) > d.size()) return false;
	std::memcpy(&v, d.data() + at, sizeof(T));
	at += sizeof(T);
	return true;
}

void NavGraph::Save(std::string& o) const
{
	o.clear();
	Put(o, kNavMagic);
	Put(o, (uint32_t)nodes.size());
	Put(o, (uint32_t)links.size());
	for (size_t i = 0; i < nodes.size(); ++i) for (int k = 0; k < 4; ++k) Put(o, (float)nodes[i].v[k]);
	for (size_t i = 0; i < nodes.size(); ++i) Put(o, i < room.size() ? room[i] : (uint8_t)60);
	for (size_t i = 0; i < nodes.size(); ++i) Put(o, (uint8_t)(first[i + 1] - first[i]));
	for (size_t i = 0; i < links.size(); ++i) { Put(o, (uint32_t)links[i].to); Put(o, (int8_t)links[i].gate); }
}

bool NavGraph::Load(const std::string& d)
{
	nodes.clear(); first.clear(); links.clear(); room.clear();
	size_t at = 0;
	uint32_t magic = 0, n = 0, m = 0;
	if (!Take(d, at, magic) || magic != kNavMagic || !Take(d, at, n) || !Take(d, at, m) || n > 4000000u || m > 40000000u) return false;
	if (d.size() != at + (size_t)n * 18 + (size_t)m * 5) return false;
	std::vector<Vec4> p(n);
	std::vector<int> f(n + 1, 0);
	std::vector<NavLink> l(m);
	for (uint32_t i = 0; i < n; ++i) for (int k = 0; k < 4; ++k) { float v = 0; Take(d, at, v); if (!std::isfinite(v)) return false; p[i].v[k] = v; }
	std::vector<uint8_t> r(n);
	for (uint32_t i = 0; i < n; ++i) Take(d, at, r[i]);
	for (uint32_t i = 0; i < n; ++i) { uint8_t c = 0; Take(d, at, c); f[i + 1] = f[i] + c; }
	if (f[n] != (int)m) return false;
	for (uint32_t i = 0, k = 0; i < n; ++i)
		for (; (int)k < f[i + 1]; ++k)
		{
			uint32_t to = 0;
			int8_t g = -1;
			Take(d, at, to);
			Take(d, at, g);
			if (to >= n) return false;
			l[k].to = (int)to;
			l[k].gate = g;
			l[k].len = (float)(p[to] - p[i]).Len();
		}
	nodes.swap(p); first.swap(f); links.swap(l); room.swap(r);
	return true;
}

} // namespace to4
