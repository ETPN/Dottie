#pragma once

#include <cstdint>

namespace OtaManifest {

int compareSemver(const char* a, const char* b);
bool isSafeHttpUrl(const char* url);

}  // namespace OtaManifest
