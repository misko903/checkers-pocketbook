#pragma once
#include <string>
bool readFile(const std::string& path, std::string& out);
bool writeFile(const std::string& path, const std::string& text);  // whole or not at all
void makeDirs(const std::string& path);
void logLine(const std::string& text);
