#ifndef BLACK_SCHOLES_MC_PRICER_H
#define BLACK_SCHOLES_MC_PRICER_H
#include "Option.h"
#include <cstdint>

class BlackScholesMCPricer {
private:
    const Option* _option;
    double _initial_price;
    double _discount;
    bool _asian;
    bool _deterministic;
    std::vector<double> _drifts;
    std::vector<double> _diffusions;

    std::uint64_t _nb_paths = 0;
    long double _mean = 0.0L;
    long double _m2 = 0.0L;

public:
    BlackScholesMCPricer(Option* option, double initial_price,
                        double interest_rate, double volatility);
    void generate(int nb_paths);
    std::uint64_t getNbPaths() const;
    double operator()() const;
    std::vector<double> confidenceInterval() const;

private:
    template <typename P, typename S, typename R, typename V,
        std::enable_if_t<finance_detail::invalid_number<S> ||
                         finance_detail::invalid_number<R> ||
                         finance_detail::invalid_number<V>, int> = 0>
    BlackScholesMCPricer(P, S, R, V) = delete;
    template <typename N, std::enable_if_t<finance_detail::invalid_index<N>, int> = 0>
    void generate(N) = delete;
};
#endif

