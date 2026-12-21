#pragma once
#include <filesystem>
#include <nlohmann/json.hpp>

namespace dw::autoplay {
using Json=nlohmann::json;
void writeReport(const std::filesystem::path &root,const Json &manifest,const Json &pairs);
}
