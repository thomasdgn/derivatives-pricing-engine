#pragma once
#include "Option.h"
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace dpe
{
struct Market
{
    std::string kind = "European";
    bool call = true;
    double spot = 100, strike = 100, expiry = 1, rate = .05, vol = .2;
    int steps = 200, paths = 20000, seed = 42, fixings = 12;
    void validate() const;
};

using Values = std::map<std::string, double>;
using Matrix = std::vector<std::vector<double>>;
std::unique_ptr<Option> contract(const Market &m);
double analytic(const Market &m);
Values greeks(const Market &m);
double impliedVol(Market m, double premium);
Values prices(const Market &m, Matrix *convergence = nullptr);
Matrix tree(const Market &m, int depth);
Matrix simulate(const Market &m, int count);
} // namespace dpe
