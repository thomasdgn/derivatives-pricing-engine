#include "AmericanCallOption.h"
#include <algorithm>

AmericanCallOption::AmericanCallOption(double expiry, double strike)
    : AmericanOption(expiry), _strike(strike)
{
    finance_detail::requireNonNegative(strike, "Strike");
}

double AmericanCallOption::payoff(double asset_price) const
{
    finance_detail::requireNonNegative(asset_price, "Asset price");
    return std::max(asset_price - _strike, 0.0);
}

