#ifndef BLACK_SCHOLES_PRICER_H
#define BLACK_SCHOLES_PRICER_H
#include "EuropeanVanillaOption.h"
#include "EuropeanDigitalOption.h"
#include <cstddef>

class BlackScholesPricer {
private:
    const EuropeanVanillaOption* _option = nullptr;
    const EuropeanDigitalOption* _digital_option = nullptr;
    double _asset_price;
    double _interest_rate;
    double _volatility;

    const Option& option() const;
    double strike() const;
    bool isCall() const;
    void validate() const;
    void normalArguments(double expiry, double strike, double& d1, double& d2) const;
    static double normalCDF(double x);

public:
    BlackScholesPricer(EuropeanVanillaOption* option, double asset_price,
                       double interest_rate, double volatility);
    BlackScholesPricer(EuropeanDigitalOption* option, double asset_price,
                       double interest_rate, double volatility);
    double operator()() const;
    double delta() const;

private:
    BlackScholesPricer(std::nullptr_t, double, double, double) = delete;
    template <typename P, typename S, typename R, typename V,
        std::enable_if_t<finance_detail::invalid_number<S> ||
                         finance_detail::invalid_number<R> ||
                         finance_detail::invalid_number<V>, int> = 0>
    BlackScholesPricer(P, S, R, V) = delete;
};
#endif

