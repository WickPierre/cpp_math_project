#pragma once
#include "dynamics.hpp"
#include <string>
#include <vector>
struct Settings final {
    bool julia = false;
    Complex c{-0.8, 0.156}, center{-0.6, 0};
    double span = 3.6;
    int width = 960, height = 540, limit = 250;
    std::string palette = "tide";
    void validate() const;
};
using Words = std::vector<std::string>;
Words split(const std::string &line);
Settings configure(Settings current, const Words &options);
Settings loadSettings(const std::string &path);
void saveSettings(const Settings &s, const std::string &path);
double number(const std::string &word);
int integer(const std::string &word);
