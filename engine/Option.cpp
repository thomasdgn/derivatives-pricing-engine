#include "Option.h"

Option::Option(double expiry) : _expiry(expiry)
{
    finance_detail::requireNonNegative(expiry, "Expiry");
}
double Option::getExpiry() const { return _expiry; }

double Option::payoffPath(const std::vector<double>& asset_prices) const
{
    if (asset_prices.empty())
        throw std::invalid_argument("The price path must not be empty.");
    for (double price : asset_prices)
        finance_detail::requireNonNegative(price, "Path price");
    return payoff(asset_prices.back());
}
bool Option::isAsianOption() const { return false; }
bool Option::isAmericanOption() const { return false; }

