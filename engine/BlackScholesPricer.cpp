#include "BlackScholesPricer.h"
#include <algorithm>

BlackScholesPricer::BlackScholesPricer(
    EuropeanVanillaOption* option, double asset_price,
    double interest_rate, double volatility)
    : _option(option), _asset_price(asset_price),
      _interest_rate(interest_rate), _volatility(volatility)
{
    validate();
}
BlackScholesPricer::BlackScholesPricer(
    EuropeanDigitalOption* option, double asset_price,
    double interest_rate, double volatility)
    : _digital_option(option), _asset_price(asset_price),
      _interest_rate(interest_rate), _volatility(volatility)
{
    validate();
}
const Option& BlackScholesPricer::option() const
{
    if (_digital_option)
        return *_digital_option;
    return *_option;
}
double BlackScholesPricer::strike() const
{
    return _digital_option ? _digital_option->getStrike() : _option->getStrike();
}
bool BlackScholesPricer::isCall() const
{
    const optionType type = _digital_option
        ? _digital_option->GetOptionType() : _option->GetOptionType();
    return type == optionType::call;
}
void BlackScholesPricer::validate() const
{
    if (!_option && !_digital_option)
        throw std::invalid_argument("Option must not be null.");
    finance_detail::requirePositive(_asset_price, "Asset price");
    finance_detail::requireFinite(_interest_rate, "Interest rate");
    finance_detail::requireNonNegative(_volatility, "Volatility");
    finance_detail::requireNonNegative(option().getExpiry(), "Expiry");
    finance_detail::requireNonNegative(strike(), "Strike");
}
double BlackScholesPricer::normalCDF(double x)
{
    return 0.5 * std::erfc(-x / std::sqrt(2.0));
}
void BlackScholesPricer::normalArguments(
    double expiry, double exercisePrice, double& d1, double& d2) const
{
    const long double scale =
        static_cast<long double>(_volatility) * std::sqrt(static_cast<long double>(expiry));
    const long double growth = static_cast<long double>(_interest_rate) * expiry;
    if (!std::isfinite(scale) || scale == 0.0L || !std::isfinite(growth))
        throw std::overflow_error("Black-Scholes parameters exceed the numerical range.");
    const long double centered =
        (std::log(static_cast<long double>(_asset_price)) -
         std::log(static_cast<long double>(exercisePrice)) + growth) / scale;
    // Separate formulas avoid inf - inf when volatility is very large.
    d1 = static_cast<double>(centered + 0.5L * scale);
    d2 = static_cast<double>(centered - 0.5L * scale);
}

double BlackScholesPricer::operator()() const
{
    const double expiry = option().getExpiry();
    const double exercisePrice = strike();
    const bool call = isCall();
    const bool digital = _digital_option != nullptr;
    if (expiry == 0.0)
        return option().payoff(_asset_price);
    const long double discount =
        std::exp(-static_cast<long double>(_interest_rate) * expiry);
    if (exercisePrice == 0.0)
        return digital ? (call ? finance_detail::checkedResult(discount) : 0.0)
                       : (call ? _asset_price : 0.0);
    const long double discountedStrike = exercisePrice * discount;

    if (_volatility == 0.0) {
        if (digital) {
            const bool exercised = call ? _asset_price >= discountedStrike
                                        : _asset_price <= discountedStrike;
            return exercised ? finance_detail::checkedResult(discount) : 0.0;
        }
        const long double intrinsic = call ? _asset_price - discountedStrike
                                          : discountedStrike - _asset_price;
        return finance_detail::checkedResult(std::max(intrinsic, 0.0L));
    }
    double d1, d2;
    normalArguments(expiry, exercisePrice, d1, d2);
    if (digital)
        return finance_detail::checkedResult(discount * normalCDF(call ? d2 : -d2));
    const long double price = call
        ? _asset_price * static_cast<long double>(normalCDF(d1)) -
            discountedStrike * normalCDF(d2)
        : discountedStrike * normalCDF(-d2) -
            _asset_price * static_cast<long double>(normalCDF(-d1));
    return finance_detail::checkedResult(std::max(price, 0.0L));
}

double BlackScholesPricer::delta() const
{
    const double expiry = option().getExpiry();
    const double exercisePrice = strike();
    const bool call = isCall();
    const bool digital = _digital_option != nullptr;
    if (exercisePrice == 0.0)
        return digital ? 0.0 : (call ? 1.0 : 0.0);
    if (expiry == 0.0 || _volatility == 0.0) {
        const double boundary = finance_detail::checkedResult(
            exercisePrice * std::exp(-static_cast<long double>(_interest_rate) * expiry));
        if (_asset_price == boundary)
            throw std::domain_error("Delta is undefined at the exercise boundary.");
        if (digital)
            return 0.0;
        return call ? (_asset_price > boundary ? 1.0 : 0.0)
                    : (_asset_price < boundary ? -1.0 : 0.0);
    }
    double d1, d2;
    normalArguments(expiry, exercisePrice, d1, d2);
    if (!digital)
        return call ? normalCDF(d1) : normalCDF(d1) - 1.0;
    // Work in logarithms to avoid underflow in density/denominator separately.
    const long double logMagnitude =
        -static_cast<long double>(_interest_rate) * expiry -
        0.5L * static_cast<long double>(d2) * d2 -
        0.5L * std::log(2.0L * std::acos(-1.0L)) -
        std::log(static_cast<long double>(_asset_price)) -
        std::log(static_cast<long double>(_volatility)) -
        0.5L * std::log(static_cast<long double>(expiry));
    const double magnitude = finance_detail::checkedResult(std::exp(logMagnitude));
    return call ? magnitude : -magnitude;
}

