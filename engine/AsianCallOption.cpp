#include "AsianCallOption.h"
#include <algorithm>

AsianCallOption::AsianCallOption(const std::vector<double>& time_steps, double strike)
    : AsianOption(time_steps), _strike(strike)
{
    finance_detail::requireNonNegative(strike, "Strike");
}

double AsianCallOption::payoff(double asset_price) const
{
    finance_detail::requireNonNegative(asset_price, "Asset price");
    return std::max(asset_price - _strike, 0.0);
}

