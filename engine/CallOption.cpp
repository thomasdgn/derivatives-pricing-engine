#include "CallOption.h"
#include <algorithm>

CallOption::CallOption(double expiry, double strike)
    : EuropeanVanillaOption(expiry, strike)
{
}

optionType CallOption::GetOptionType() const
{
    return optionType::call;
}

double CallOption::payoff(double asset_price) const
{
    finance_detail::requireNonNegative(asset_price, "Asset price");
    return std::max(asset_price - getStrike(), 0.0);
}

