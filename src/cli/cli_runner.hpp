#pragma once

#include <string>
#include <vector>

namespace procray {

inline constexpr const char* kProcRayVersion = "1.2.0";

int RunCliCommand(const std::vector<std::wstring>& args);

} // namespace procray
