#include "EuropeanDigitalCallOption.h"
#include <algorithm>

EuropeanDigitalCallOption::EuropeanDigitalCallOption(double expiry, double strike)
    : EuropeanDigitalOption(expiry, strike)
{
}

optionType EuropeanDigitalCallOption::GetOptionType() const
{
    return optionType::call;
}

double EuropeanDigitalCallOption::payoff(double asset_price) const
{
    finance_detail::requireNonNegative(asset_price, "Asset price");
    return asset_price >= getStrike() ? 1.0 : 0.0;
}

