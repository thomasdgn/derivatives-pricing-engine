#include "AsianPutOption.h"
#include <algorithm>

AsianPutOption::AsianPutOption(const std::vector<double>& time_steps, double strike)
    : AsianOption(time_steps), _strike(strike)
{
    finance_detail::requireNonNegative(strike, "Strike");
}

double AsianPutOption::payoff(double asset_price) const
{
    finance_detail::requireNonNegative(asset_price, "Asset price");
    return std::max(_strike - asset_price, 0.0);
}

