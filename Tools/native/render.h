// CPU preview renderer. It consumes exactly the packets produced by the game code (sections, lights, spheres)
// and mirrors the shading model of M_Opaque4D / M_Tile4D / M_Water4D. It is a development aid, not the game.
#pragma once
#include "tool.h"

struct PvLight { to4::Vec3 p, dir, color; float cd, radius, ci, co, src; bool shadow; };
struct PvSphere { to4::Vec3 p; float r; int mat; to4::Vec3 probe[8]; to4::Mat4 m; };
struct PvOverlayPixel { uint8_t r, g, b, a; };

struct PvScene
{
	std::vector<to4::MeshSection> sections;      // static slice and loose bodies
	std::vector<to4::MaterialDef> mats;
	std::vector<PvLight> lights;
	std::vector<PvSphere> spheres;
	to4::Vec3 eye, fwd, right, up;               // slice coordinates
	double hfovDeg;                              // at 16:9
	double exposure;
	to4::Vec3 fogColor, tint;
	double fogDensity, bloom, vignette;
	double time;
	to4::Mat4 m;                                 // section basis, needed by water
	PvScene() : hfovDeg(90), exposure(1), tint(1, 1, 1), fogDensity(0), bloom(.35), vignette(.25), time(0) {}
};

bool LoadMaterialLibrary(const std::string& projectRoot);
void RenderPreview(const PvScene& sc, int w, int h, int spp, std::vector<uint8_t>& rgb, int threads = 2);
bool WritePng(const std::string& path, int w, int h, const std::vector<uint8_t>& rgb);
bool WriteJpg(const std::string& path, int w, int h, const std::vector<uint8_t>& rgb, int q);
