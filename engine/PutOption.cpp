#include "PutOption.h"
#include <algorithm>

PutOption::PutOption(double expiry, double strike)
    : EuropeanVanillaOption(expiry, strike)
{
}

optionType PutOption::GetOptionType() const
{
    return optionType::put;
}

double PutOption::payoff(double asset_price) const
{
    finance_detail::requireNonNegative(asset_price, "Asset price");
    return std::max(getStrike() - asset_price, 0.0);
}

