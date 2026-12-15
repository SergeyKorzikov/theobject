// Shared declarations of the offline tool chain (compiler, light bake, verification, preview).
#pragma once
#include "TO4World.h"

struct BakeParams { int nee, rays, bounces, threads; BakeParams() : nee(64), rays(160), bounces(3), threads(2) {} };
bool BakeWorld(to4::World& w, const BakeParams& bp, std::string& log);

bool ReadFile(const std::string& path, std::string& out);
bool WriteFile(const std::string& path, const std::string& data);
