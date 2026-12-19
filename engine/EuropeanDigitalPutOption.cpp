#include "EuropeanDigitalPutOption.h"
#include <algorithm>

EuropeanDigitalPutOption::EuropeanDigitalPutOption(double expiry, double strike)
    : EuropeanDigitalOption(expiry, strike)
{
}

optionType EuropeanDigitalPutOption::GetOptionType() const
{
    return optionType::put;
}

double EuropeanDigitalPutOption::payoff(double asset_price) const
{
    finance_detail::requireNonNegative(asset_price, "Asset price");
    return asset_price <= getStrike() ? 1.0 : 0.0;
}

