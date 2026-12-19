#include "AmericanPutOption.h"
#include <algorithm>

AmericanPutOption::AmericanPutOption(double expiry, double strike)
    : AmericanOption(expiry), _strike(strike)
{
    finance_detail::requireNonNegative(strike, "Strike");
}

double AmericanPutOption::payoff(double asset_price) const
{
    finance_detail::requireNonNegative(asset_price, "Asset price");
    return std::max(_strike - asset_price, 0.0);
}

