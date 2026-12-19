#include "EuropeanVanillaOption.h"

EuropeanVanillaOption::EuropeanVanillaOption(double expiry, double strike)
    : Option(expiry), _strike(strike)
{
    finance_detail::requireNonNegative(strike, "Strike");
}
double EuropeanVanillaOption::getStrike() const { return _strike; }

