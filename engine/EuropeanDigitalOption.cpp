#include "EuropeanDigitalOption.h"

EuropeanDigitalOption::EuropeanDigitalOption(double expiry, double strike)
    : Option(expiry), _strike(strike)
{
    finance_detail::requireNonNegative(strike, "Strike");
}
double EuropeanDigitalOption::getStrike() const { return _strike; }

