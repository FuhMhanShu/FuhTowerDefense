#pragma once
#include <filesystem>
namespace towerdefense::startup {
enum class Result { Continue, Quit };
// Called before the normal desktop host, on the UI thread.
Result show(const std::filesystem::path& projectRoot,float musicVolume=.7f);
bool preview(const std::filesystem::path& projectRoot,const std::filesystem::path& output);
}
