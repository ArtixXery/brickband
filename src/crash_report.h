// lrb - what is left when the game ends by itself: logs/crash_<date>.txt and .dmp, for a report.
#pragma once

#include <filesystem>

namespace lrb {

void InstallCrashReport(const std::filesystem::path& logs);

}  // namespace lrb
