#include "BlackScholesMCPricer.h"
#include "AsianOption.h"
#include "MT.h"
#include <limits>

BlackScholesMCPricer::BlackScholesMCPricer(
    Option* option, double initial_price, double interest_rate, double volatility)
    : _option(option), _initial_price(initial_price), _discount(0.0),
      _asian(false), _deterministic(false)
{
    if (!option)
        throw std::invalid_argument("Option must not be null.");
    finance_detail::requirePositive(initial_price, "Initial price");
    finance_detail::requireFinite(interest_rate, "Interest rate");
    finance_detail::requireNonNegative(volatility, "Volatility");
    if (option->isAmericanOption())
        throw std::invalid_argument("This Monte Carlo estimator prices European and Asian options.");
    const double expiry = option->getExpiry();
    finance_detail::requireNonNegative(expiry, "Expiry");
    _discount = finance_detail::checkedResult(std::exp(
        -static_cast<long double>(interest_rate) * expiry));
    _asian = option->isAsianOption();
    _deterministic = volatility == 0.0 || expiry == 0.0;

    std::vector<double> dates;
    if (_asian) {
        const auto* asian = dynamic_cast<const AsianOption*>(option);
        if (!asian)
            throw std::invalid_argument("An Asian option must derive from AsianOption.");
        dates = asian->getTimeSteps();
    } else {
        dates.resize(1);
        dates[0] = expiry;
    }
    _drifts.resize(dates.size());
    _diffusions.resize(dates.size());
    long double previous = 0.0L;
    for (std::size_t k = 0; k < dates.size(); ++k) {
        const double date = dates[k];
        const long double dt = static_cast<long double>(date) - previous;
        if (dt == 0.0L) {
            _drifts[k] = 0.0;
            _diffusions[k] = 0.0;
            previous = date;
            continue;
        }
        const long double sigma = volatility;
        _drifts[k] = finance_detail::checkedResult(
            (static_cast<long double>(interest_rate) - 0.5L * sigma * sigma) * dt);
        _diffusions[k] = finance_detail::checkedResult(sigma * std::sqrt(dt));
        previous = date;
    }
}

void BlackScholesMCPricer::generate(int nb_paths)
{
    if (nb_paths < 0)
        throw std::invalid_argument("The number of paths must be non-negative.");
    if (static_cast<std::uint64_t>(nb_paths) >
        std::numeric_limits<std::uint64_t>::max() - _nb_paths)
        throw std::overflow_error("Path counter overflow.");
    if (nb_paths == 0)
        return;

    // A trajectory is local to this call; it is never kept in the object.
    std::vector<double> path;
    if (_asian)
        path.resize(_drifts.size());
    const long double initialLog = std::log(static_cast<long double>(_initial_price));
    auto count = _nb_paths;
    long double mean = _mean;
    long double m2 = _m2;

    for (int p = 0; p < nb_paths; ++p) {
        long double logPrice = initialLog;
        long double deterministicGrowth = 0.0L;
        double terminal = _initial_price;
        for (std::size_t k = 0; k < _drifts.size(); ++k) {
            logPrice += _drifts[k];
            if (_diffusions[k] != 0.0)
                logPrice += static_cast<long double>(_diffusions[k]) * MT::rand_norm();
            deterministicGrowth += _drifts[k];
            terminal = _deterministic
                ? finance_detail::checkedResult(static_cast<long double>(_initial_price) * std::exp(deterministicGrowth))
                : finance_detail::assetFromLog(logPrice);
            if (_asian)
                path[k] = terminal;
        }
        const double payoff = _asian ? _option->payoffPath(path) : _option->payoff(terminal);
        finance_detail::requireFinite(payoff, "Payoff");
        const long double sample = static_cast<long double>(_discount) * payoff;
        finance_detail::checkedResult(sample);

        // Welford updates mean and centered sum of squares without storing samples.
        ++count;
        const long double difference = sample - mean;
        mean += difference / count;
        m2 += difference * (sample - mean);
        if (!std::isfinite(m2))
            throw std::overflow_error("Monte Carlo variance overflow.");
    }
    // Commit statistics only after the entire batch succeeds.
    _nb_paths = count;
    _mean = mean;
    _m2 = m2;
}

std::uint64_t BlackScholesMCPricer::getNbPaths() const { return _nb_paths; }

double BlackScholesMCPricer::operator()() const
{
    if (_nb_paths == 0)
        throw std::logic_error("Generate paths before requesting an estimate.");
    return finance_detail::checkedResult(_mean);
}

std::vector<double> BlackScholesMCPricer::confidenceInterval() const
{
    if (_nb_paths == 0)
        throw std::logic_error("Generate paths before requesting a confidence interval.");
    // A small sample of identical digital payoffs does not imply certainty.
    if (!_deterministic && _nb_paths < 30 && _m2 == 0.0L) {
        const double infinity = std::numeric_limits<double>::infinity();
        return {-infinity, infinity};
    }
    if (_nb_paths < 2)
        return {operator()(), operator()()};
    const long double variance = std::max(0.0L, _m2 / (_nb_paths - 1));
    const long double halfWidth =
        1.959963984540054L * std::sqrt(variance / _nb_paths);
    return {finance_detail::checkedResult(_mean - halfWidth),
            finance_detail::checkedResult(_mean + halfWidth)};
}


