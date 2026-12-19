#pragma once
#include "Records.h"
std::string trim(const std::string& value);
std::set<std::string> parseSkills(const std::string& value);
std::string joinSkills(const std::set<std::string>& values);
void validate(const Record& record);
