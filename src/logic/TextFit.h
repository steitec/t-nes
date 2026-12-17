// t-NES: UTF-8 text for the 40-column screens (GPL-3.0)
#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

std::vector<uint32_t> utf8Decode(const std::string &utf8); // broken bytes become '?'
size_t utf8Columns(const std::string &utf8);               // one column per code point
// cut to maxCols columns; "…" (U+2026) as the last column if shortened
std::string fitText(const std::string &utf8, size_t maxCols);
// word wrap to lines of at most maxCols columns; words longer than a line are split
std::vector<std::string> wrapText(const std::string &utf8, size_t maxCols);
