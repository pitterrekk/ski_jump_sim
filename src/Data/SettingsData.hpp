#pragma once
#include <cstddef>
#include <filesystem>
#include <iterator>

struct Resolution { unsigned w, h; };
inline constexpr Resolution kResolutions[] = {{1280, 720}, {1600, 900}, {1920, 1080}, {2560, 1440}};

struct SettingsData {
    int volume = 70; // 0-100
    bool fullscreen = false;
    std::size_t resolution = 2; // indeks w kResolutions, domyślnie 1920x1080

    Resolution current() const { return kResolutions[resolution]; }

    static SettingsData load(const std::filesystem::path& file); // brak lub zły plik = domyślne
    void save(const std::filesystem::path& file) const;
};
