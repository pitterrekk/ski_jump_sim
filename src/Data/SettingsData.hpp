#pragma once
#include <cstddef>
#include <filesystem>
#include <iterator>

struct Resolution { unsigned w, h; };
inline constexpr Resolution kResolutions[] = {{1280, 720}, {1600, 900}, {1920, 1080}, {2560, 1440}};

// Kolory kombinezonu do wyboru w Ustawieniach (0xRRGGBB).
inline constexpr unsigned kSuitPalette[] = {0xff8c00, 0xe53935, 0xe91e8c, 0xffd600, 0x2ecc71,
                                            0x00bcd4, 0x1e88e5, 0x8e44ad, 0xf5f5f5, 0x212121};

struct SettingsData {
    int volume = 70; // 0-100
    bool fullscreen = false;
    std::size_t resolution = 2;          // indeks w kResolutions, domyślnie 1920x1080
    unsigned suitColor = kSuitPalette[0]; // kombinezon skoczka

    Resolution current() const { return kResolutions[resolution]; }
    std::size_t suitIndex() const // pozycja w palecie; kolor spoza palety (ręcznie wpisany) pokazuje się jako pierwszy
    {
        for (std::size_t i = 0; i < std::size(kSuitPalette); ++i)
            if (kSuitPalette[i] == suitColor) return i;
        return 0;
    }

    static SettingsData load(const std::filesystem::path& file); // brak lub zły plik = domyślne
    void save(const std::filesystem::path& file) const;
};
