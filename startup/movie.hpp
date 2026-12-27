#pragma once
#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>
namespace towerdefense::startup {
// Owns MPEG program-stream bytes and the MIT decoder. CPU-only.
class Movie {
public:
    Movie(); ~Movie();
    Movie(const Movie&)=delete; Movie& operator=(const Movie&)=delete;
    bool open(const std::filesystem::path&,std::string& error);
    bool advanceTo(double seconds);
    int width() const; int height() const; double fps() const;
    size_t frames() const; bool ended() const;
    const std::vector<uint8_t>& pixels() const;
private:
    struct Impl; std::unique_ptr<Impl> data_;
};
}
