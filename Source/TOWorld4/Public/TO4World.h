// Production world: authoring manifest, compiled boundary of the four dimensional free space,
// collision bodies, puzzle stations, map contours and baked light.
#pragma once

#include "TO4Json.h"
#include "TO4Math.h"

#ifndef TOWORLD4_API
#define TOWORLD4_API
#endif

namespace to4
{

// ---------------------------------------------------------------------------
// Definitions shared by the manifest and by the compiled world.

struct MaterialDef
{
	std::string id;      // content material name
	Vec3 albedo;         // linear average, light transport
	Vec3 emissive;       // linear radiance, exposure 1
	double period;       // metres, integer UV offsets are multiples of it
	double rough;
	double metal;
	int surface;         // ESurfaceKind for footsteps
	bool translucent;
	bool water;
	MaterialDef() : period(4.0), rough(0.7), metal(0.0), surface(0), translucent(false), water(false) {}
};

enum ESurfaceKind { SurfConcrete = 0, SurfTile = 1, SurfMetal = 2, SurfWet = 3, SurfRubber = 4, SurfSoil = 5 };

// Optional smooth shading: gradient of sum(((x-c).a_i / r_i)^2).
struct SmoothDef
{
	Vec4 c;
	Vec4 a[3];
	double r[3];
	int axes;
	double sign;
	SmoothDef() : axes(0), sign(1.0) { r[0] = r[1] = r[2] = 1.0; }
};

struct UvFrame
{
	Vec4 o;
	Vec4 t[3];
};

struct BodyPlane
{
	Plane4 p;
	int mat;
	int frame;   // index or -1 for the world aligned default
	int smooth;  // index or -1
	BodyPlane() : mat(0), frame(-1), smooth(-1) {}
};

struct BodyDef
{
	std::string name;
	std::string station; // puzzle station this body activates, may be empty
	int group;
	int priority;     // lower value owns coplanar overlaps
	bool collide;
	bool light;       // participates in the light bake as an occluder
	bool map;         // large solid drawn on the map
	int gate;         // moving barrier index or -1
	double texel;     // light grid spacing in metres
	double texelW;    // spacing along the hidden axis
	std::vector<BodyPlane> planes;
	BodyDef() : group(0), priority(0), collide(true), light(true), map(false), gate(-1), texel(0.5), texelW(1.2) {}
};

struct GroupDef
{
	std::string id;
	std::string a, b;   // edge end nodes, empty for a node
	std::string kind;   // start, room, key, goal, edge, exit
	Vec4 anchor;
	int mood;
	int reverb;
	int mapFloor;       // storey index for the map
	bool landmark;
	double exposure;    // filled by the light bake from the mood key
	GroupDef() : mood(0), reverb(0), mapFloor(0), landmark(false), exposure(1.0) {}
};

struct MoodDef
{
	std::string id;
	double key;             // target log-average brightness of the space after exposure
	double exposure;        // extra artistic multiplier
	Vec3 fogColor;
	double fogDensity;      // 1/m
	Vec3 tint;
	double bloom;
	double vignette;
	MoodDef() : key(0.12), exposure(1.0), fogDensity(0.0), tint(1, 1, 1), bloom(0.35), vignette(0.25) {}
};

struct LightDef
{
	std::string id;
	int group;
	Vec4 c;
	Vec4 dir;          // unit, zero for point lights
	Vec3 color;
	double candela;
	double radius;
	double inner, outer;  // degrees
	double sourceRadius;
	bool shadow;
	int rank;             // 0 = kept on Low
	LightDef() : group(0), color(1, 1, 1), candela(0), radius(10), inner(0), outer(0), sourceRadius(0.05), shadow(true), rank(0) {}
};

struct SphereDef
{
	std::string id;
	int group;
	Vec4 c;
	double r;
	int mat;
	bool collide;
	Vec3 probe[8];       // irradiance for -x,+x,-y,+y,-z,+z,-w,+w
	SphereDef() : group(0), r(1), mat(0), collide(true) {}
};

struct GateDef
{
	std::string id;
	std::string edgeA, edgeB;
	int body;
	Vec4 open;          // translation when fully open
	double seconds;
	GateDef() : body(-1), seconds(1.8) {}
};

struct FrameDef
{
	std::string id;
	int group;
	Vec4 dock;          // feet point (gravity) or sphere centre (free4)
	Vec4 center;        // rail centre, eye level
	Mat4 target;
	double halfLen, tol, dockRadius, fwdTolDeg, upTolDeg; // upTol < 0: unused
	int gate;
	FrameDef() : group(0), halfLen(1.5), tol(0.16), dockRadius(0.05), fwdTolDeg(8), upTolDeg(-1), gate(-1) {}
};

struct KeyDef
{
	std::string id;
	int group;
	Vec4 home;          // centre on the pedestal
	Vec4 socket;        // centre of the finite socket
	Vec4 half;
	Vec4 normal[4];
	double socketHalf[4];
	double clearance;
	Vec4 axis;          // insertion direction, unit
	int gate;
	int mat;
	Vec3 probe[8];
	KeyDef() : group(0), clearance(0.02), gate(-1), mat(0) {}
};

struct CompassDef
{
	std::string id;
	int group;
	Vec4 dock;
	Vec4 center;
	std::vector<Vec4> targets;
	std::vector<std::string> targetIds;
	std::vector<int> symbols;
	double tolDeg;
	double dockRadius;
	int gate;
	CompassDef() : group(0), tolDeg(15), dockRadius(0.05), gate(-1) {}
};

struct LandmarkDef
{
	std::string id;
	int group;
	Vec4 pos;
	int symbol;          // number of notches
	LandmarkDef() : group(0), symbol(2) {}
};

struct CheckpointDef
{
	int group;
	Vec4 p;
	double radius;
	CheckpointDef() : group(0), radius(1.5) {}
};

struct SoundDef
{
	std::string id;      // asset key: vent_loop, drip, pool_roomtone ...
	Vec4 c;
	double radius;
	double gain;
	double minGap, maxGap; // seconds, 0 for loops
	SoundDef() : radius(12), gain(1), minGap(0), maxGap(0) {}
};

struct ViewDef
{
	std::string id;
	Vec4 p;
	double yawDeg, pitchDeg;
	std::vector<std::pair<std::string, double>> turns; // local rotations after yaw
	bool eye;            // p is the eye position already
	ViewDef() : yawDeg(0), pitchDeg(0), eye(false) {}
};

struct RouteStep
{
	std::string op;      // go, turn, look, frame, key, compass, wait, exit
	Vec4 p;
	std::string arg;
	std::vector<double> num;
};

struct HintDef
{
	std::string pair;    // move_n, rotate_fn ...
	int group;
	HintDef() : group(0) {}
};

struct ExitDef
{
	Plane4 plane;        // crossing from a.x < b to a.x > b
	int group;
	Vec4 center;
	bool light;          // L12: luminous threshold
	ExitDef() : group(-1), light(false) {}
};

// Walkable places of a chapter, compiled by Tools/native/nav.cpp with the real rules of the body.
struct NavLink { int to; int gate; float len; };      // gate: the barrier that has to be open, or -1
struct NavGraph
{
	std::vector<Vec4> nodes;
	std::vector<uint8_t> room;          // free distance to the nearest wall in centimetres, up to 60
	std::vector<int> first;             // links of node i: first[i] .. first[i + 1]
	std::vector<NavLink> links;         // directed
	bool Empty() const { return nodes.empty(); }
	TOWORLD4_API void Save(std::string& out) const;
	TOWORLD4_API bool Load(const std::string& data);
};

struct Manifest
{
	std::string id, name;
	bool free4;
	double cell;
	Vec4 start;
	double startYawDeg;
	ExitDef exit;
	std::vector<std::string> abilities;
	std::vector<MaterialDef> materials;
	std::vector<SmoothDef> smooths;
	std::vector<UvFrame> uvFrames;
	std::vector<GroupDef> groups;
	std::vector<MoodDef> moods;
	std::vector<BodyDef> freeCells;
	std::vector<BodyDef> solids;
	std::vector<LightDef> lights;
	std::vector<SphereDef> spheres;
	std::vector<GateDef> gates;
	std::vector<FrameDef> frames;
	std::vector<KeyDef> keys;
	std::vector<CompassDef> compasses;
	std::vector<LandmarkDef> landmarks;
	std::vector<CheckpointDef> checkpoints;
	std::vector<SoundDef> sounds;
	std::vector<ViewDef> views;
	std::vector<RouteStep> route;
	std::vector<HintDef> hints;
	std::string sourceHash;
	Manifest() : free4(false), cell(8), startYawDeg(0) {}

	int FindGroup(const std::string& gid) const;
	int FindMaterial(const std::string& mid) const;
	int FindGate(const std::string& gid) const;
	// Returns false with a readable developer error.
	static TOWORLD4_API bool Load(const std::string& json, Manifest& out, std::string& err);
};

// ---------------------------------------------------------------------------
// Compiled boundary.

struct Facet
{
	Vec4 n;              // unit normal, points into the free space
	double d;            // n.x = d
	Vec4 o;
	Vec4 t[3];
	int mat;
	int group;
	int smooth;
	int body;            // index in free cells (>=0) or ~index of solids (<0)
	int gate;
	float gmin[3];
	float gstep[3];
	int dim[3];
	uint32_t texel;      // first texel, 0xffffffff when unlit
	float lightMax;      // decode scale
	int grid;            // build time: coplanar neighbours share the light grid of this facet
	Facet() : d(0), mat(0), group(0), smooth(-1), body(0), gate(-1), texel(0xffffffffu), lightMax(1.f), grid(-1)
	{
		for (int i = 0; i < 3; ++i) { gmin[i] = 0; gstep[i] = 1; dim[i] = 0; }
	}
};

struct PieceEdge { uint8_t a, b, f0, f1; };

struct Piece
{
	int facet;
	uint32_t vert;
	uint32_t edge;
	uint16_t nv, ne;
	uint16_t nf, pad;
};

struct LightTexel { uint8_t r, g, b, a; int8_t d0, d1, d2; uint8_t pad; };

struct BvhNode
{
	float lo[4], hi[4];
	int left;    // child index, or ~first for a leaf
	int count;   // leaf: number of items, inner: right child
};

// Outline of one storey of one group in a coordinate plane.
struct MapSegment { float a0, a1, b0, b1; };
struct MapOutline
{
	int group;
	int solid;           // index of a mapped solid or -1 for the free volume of the group
	int plane;           // 0..5 in the order XY XZ XW YZ YW ZW
	std::vector<MapSegment> seg;
};

struct TOWORLD4_API World
{
	Manifest m;
	std::vector<Facet> facets;
	std::vector<Piece> pieces;
	std::vector<std::array<float, 4>> verts;
	std::vector<PieceEdge> edges;
	std::vector<LightTexel> texels;
	std::vector<BvhNode> bvh;
	std::vector<int> bvhItems;
	std::vector<MapOutline> outlines;
	std::vector<Convex4> freeGeo;    // vertices for support queries
	std::vector<Convex4> solidGeo;
	Aabb4 bounds;

	// Deterministic 4D CSG. Returns false and an error on invalid bodies.
	bool Compile(const Manifest& manifest, std::string& err, std::string* log = nullptr);
	void BuildBvh();
	void BuildOutlines();
	void PrepareGeometry();
	// Trilinear baked light. rgb linear irradiance (albedo*rgb = outgoing), dir = tangential flow in facet axes.
	void SampleLight(const Facet& f, const double u[3], float rgb[3], float dir[3]) const;

	bool Save(std::string& out) const;
	bool LoadBinary(const std::string& data, const std::string& manifestJson, std::string& err);
	NavGraph nav;        // optional, only for the help of the player
	std::string HashString() const;
};

// ---------------------------------------------------------------------------
// Section of the compiled boundary.

struct MeshVertex
{
	float p[3];      // slice coordinates (m1, m2, m3), metres, relative to the anchor
	float n[3];
	float t[3];      // tangential light flow in slice coordinates
	float uv[8];
	uint8_t c[4];    // irradiance: rgb^2 * a^2 * kLightScale
};

struct MeshSection
{
	int mat;
	int group;
	std::vector<MeshVertex> v;
	std::vector<uint32_t> i;
};

static const float kLightScale = 16.0f;

TOWORLD4_API void EncodeLight(const float rgb[3], uint8_t out[4]);
TOWORLD4_API void DecodeLight(const uint8_t c[4], float rgb[3]);

struct SliceRequest
{
	Vec4 anchor;                 // point of the section, origin of the local coordinates
	Mat4 m;                      // m.c[3] = n
	Vec3 eye;                    // local viewer position for LOD
	double maxDistance;
	double lod;                  // 1 = full light resolution near the viewer
	double lodDistance;          // metres per LOD step
	double tolerance;            // relative light error allowed when merging cells
	std::vector<Vec4> gateOffset; // current translation per gate
	std::vector<uint8_t> groupVisible; // empty = all
	SliceRequest() : maxDistance(260), lod(1), lodDistance(14), tolerance(0.035) {}
};

struct SliceStats { int pieces, polygons, tris, verts; };

class TOWORLD4_API Slicer
{
public:
	explicit Slicer(const World& w) : world(w) {}
	void Build(const SliceRequest& rq, std::vector<MeshSection>& out, SliceStats* stats = nullptr);
	// Raw polygons without tessellation: facet index and loop.
	struct RawPolygon { int facet; std::vector<Vec3> pts; };
	void BuildRaw(const SliceRequest& rq, std::vector<RawPolygon>& out);

private:
	const World& world;
};

// Section of one loose convex body (keys, rails, gates) with a constant light probe set.
TOWORLD4_API void AppendConvexSection(const Convex4& body, const Vec4& anchor, const Mat4& m, const Vec4& uvOrigin, const Mat4& uvAxes,
	const Vec3* probes8, MeshSection& out);

// Ambient hypercube lookup for a unit normal.
TOWORLD4_API Vec3 ProbeIrradiance(const Vec3* probes8, const Vec4& n);

// Default material frame of a hyperface.
TOWORLD4_API void DefaultFrame(const Vec4& n, UvFrame& f);

TOWORLD4_API const char* PlaneName(int plane);
TOWORLD4_API void PlaneAxes(int plane, int& a, int& b);

} // namespace to4
