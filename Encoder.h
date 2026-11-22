#pragma once

#include "BMP.h"
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

bool EncodeMessage(Image& image, const std::string& message, const std::string& key, std::string& error);
bool DecodeMessage(const Image& image, const std::string& key, std::string& out_message, std::string& error);


