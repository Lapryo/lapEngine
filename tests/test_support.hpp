#pragma once
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <initializer_list>
#include <utility>

namespace lap_test {
inline void require(bool ok, const char* expr, const char* file, int line) {
    if (!ok) throw std::runtime_error(std::string(file) + ":" + std::to_string(line) + ": " + expr);
}
#define CHECK(...) ::lap_test::require(bool((__VA_ARGS__)), #__VA_ARGS__, __FILE__, __LINE__)
template<class F> void throws(F&& f) {
    bool caught = false;
    try { f(); } catch (const std::exception&) { caught = true; }
    CHECK(caught);
}
inline bool near(double a, double b, double epsilon = 0.0001) { return std::abs(a-b) <= epsilon; }
struct TempDir {
    std::filesystem::path path;
    TempDir() {
        auto root = std::filesystem::temp_directory_path();
        auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
        for (int i=0; i<100; ++i) {
            path=root/("lap-tests-"+std::to_string(stamp)+"-"+std::to_string(i));
            if (std::filesystem::create_directory(path)) return;
        }
        throw std::runtime_error("Could not create isolated test directory");
    }
    ~TempDir() { std::error_code ec; std::filesystem::remove_all(path,ec); }
    void write(const std::filesystem::path& relative, std::string_view text) {
        auto p=path/relative;
        std::filesystem::create_directories(p.parent_path());
        std::ofstream out(p,std::ios::binary); out << text; out.close(); CHECK(out.good());
    }
};
using Case = std::pair<std::string_view, void(*)()>;
inline int run(int argc, char** argv, std::initializer_list<Case> cases) {
    if (argc != 2) { std::cerr << "Specify one test case\n"; return 2; }
    for (auto [name, fn]:cases) if (name == argv[1]) {
        try { fn(); std::cout << "PASS " << name << '\n'; return 0; }
        catch(const std::exception& e) { std::cerr << "FAIL " << name << ": " << e.what() << '\n'; return 1; }
        catch(...) { std::cerr << "FAIL " << name << ": unknown exception\n"; return 1; }
    }
    std::cerr << "Unknown case: " << argv[1] << '\n'; return 2;
}
}
