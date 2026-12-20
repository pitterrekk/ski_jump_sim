#pragma once
#include <string>
#include <SFML/System/String.hpp>

// Literały w kodzie są UTF-8, a sf::String(const char*) czyta je jako ANSI.
inline sf::String utf8(const std::string& s) { return sf::String::fromUtf8(s.begin(), s.end()); }
