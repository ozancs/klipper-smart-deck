#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string>
// Paths remain under the gcodes root; encode each segment separately for HTTP.
std::string deck_thumbnail_path(const std::string &file, const std::string &relative);
bool deck_thumbnail_decode(const uint8_t *png, size_t size, uint8_t *rgb565);
