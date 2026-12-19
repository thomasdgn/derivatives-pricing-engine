#include "CRRPricer.h"
#include <algorithm>

void CRRPricer::validateOption() const
{
    if (!_option)
        throw std::invalid_argument("Option must not be null.");
    if (_depth < 0)
        throw std::invalid_argument("Tree depth must be non-negative.");
    finance_detail::requirePositive(_asset_price, "Asset price");
    if (_option->isAsianOption())
        throw std::invalid_argument("A recombining CRR tree cannot price Asian options.");
    finance_detail::requireNonNegative(_option->getExpiry(), "Expiry");
}

CRRPricer::CRRPricer(Option* option, int depth, double asset_price,
                     double up, double down, double interest_rate)
    : _option(option), _depth(depth), _asset_price(asset_price),
      _log_up(0), _log_down(0), _log_risk_free(0), _q(0)
{
    validateOption();
    finance_detail::requireFinite(up, "Up return");
    finance_detail::requireFinite(down, "Down return");
    finance_detail::requireFinite(interest_rate, "Interest return");
    if (!(down > -1.0 && up > down && interest_rate > down && interest_rate < up))
        throw std::invalid_argument("CRR requires -1 < down < interest_rate < up.");
    _log_up = std::log1p(static_cast<long double>(up));
    _log_down = std::log1p(static_cast<long double>(down));
    _log_risk_free = std::log1p(static_cast<long double>(interest_rate));
    _q = (interest_rate - down) / (up - down);
}

CRRPricer::CRRPricer(Option* option, int depth, double asset_price,
                     double r, double volatility)
    : _option(option), _depth(depth), _asset_price(asset_price),
      _log_up(0), _log_down(0), _log_risk_free(0), _q(0.5)
{
    validateOption();
    finance_detail::requireFinite(r, "Interest rate");
    finance_detail::requireNonNegative(volatility, "Volatility");
    if (_depth == 0)
        return;
    const long double h = static_cast<long double>(_option->getExpiry()) / _depth;
    const long double scale = static_cast<long double>(volatility) * std::sqrt(h);
    _log_risk_free = static_cast<long double>(r) * h;
    // Scheme prescribed in the assignment: (r + sigma^2/2)h +/- sigma sqrt(h).
    const long double center = _log_risk_free + 0.5L * scale * scale;
    _log_up = center + scale;
    _log_down = center - scale;
    if (!std::isfinite(_log_up) || !std::isfinite(_log_down) ||
        !std::isfinite(_log_risk_free))
        throw std::overflow_error("Binomial parameters exceed the numerical range.");
    if (scale == 0.0L)
        return;
    if (!(_log_down < _log_risk_free && _log_risk_free < _log_up))
        throw std::invalid_argument("Increase depth: this approximation violates no-arbitrage.");
    const long double probability =
        std::exp(_log_risk_free - _log_up) *
        (-std::expm1(_log_down - _log_risk_free)) /
        (-std::expm1(_log_down - _log_up));
    _q = static_cast<double>(probability);
}

double CRRPricer::assetPrice(int n, int i) const
{
    const long double growth =
        static_cast<long double>(n - i) * _log_down +
        static_cast<long double>(i) * _log_up;
    if (growth == 0.0L)
        return _asset_price;
    return finance_detail::checkedResult(
        static_cast<long double>(_asset_price) * std::exp(growth));
}

void CRRPricer::compute()
{
    _computed = false;
    _prices.setDepth(_depth);
    const bool american = _option->isAmericanOption();
    if (american)
        _exercise.setDepth(_depth);

    for (int i = 0; ; ++i) {
        _prices.setNode(_depth, i, _option->payoff(assetPrice(_depth, i)));
        if (american)
            _exercise.setNode(_depth, i, true);
        if (i == _depth)
            break;
    }
    const long double discount = std::exp(-_log_risk_free);
    for (int n = _depth - 1; n >= 0; --n) {
        for (int i = 0; i <= n; ++i) {
            const long double upValue = _prices.getNode(n + 1, i + 1);
            const long double downValue = _prices.getNode(n + 1, i);
            const double continuation = finance_detail::checkedResult(
                (_q * upValue + (1.0L - _q) * downValue) * discount);
            double value = continuation;
            if (american) {
                const double intrinsic = _option->payoff(assetPrice(n, i));
                const bool exercise = intrinsic >= continuation;
                _exercise.setNode(n, i, exercise);
                value = exercise ? intrinsic : continuation;
            }
            _prices.setNode(n, i, value);
        }
    }
    _computed = true;
}

void CRRPricer::checkComputedNode(int n, int i) const
{
    if (!_computed)
        throw std::logic_error("Compute the tree before reading nodes.");
    if (n < 0 || n > _depth || i < 0 || i > n)
        throw std::out_of_range("Invalid tree node.");
}
double CRRPricer::get(int n, int i) const
{
    checkComputedNode(n, i);
    return _prices.getNode(n, i);
}
bool CRRPricer::getExercise(int n, int i) const
{
    checkComputedNode(n, i);
    return _option->isAmericanOption() && _exercise.getNode(n, i);
}

double CRRPricer::operator()(bool closed_form)
{
    if (!closed_form) {
        if (!_computed)
            compute();
        return _prices.getNode(0, 0);
    }
    if (_option->isAmericanOption())
        throw std::invalid_argument("The terminal binomial sum cannot price early exercise.");
    if (_depth == 0)
        return _option->payoff(_asset_price);
    if (_q == 0.0 || _q == 1.0) {
        const int upMoves = _q == 1.0 ? _depth : 0;
        const double payoff = _option->payoff(assetPrice(_depth, upMoves));
        if (payoff == 0.0)
            return 0.0;
        return finance_detail::checkedResult(std::exp(
            std::log(static_cast<long double>(payoff)) - _depth * _log_risk_free));
    }

    // Binomial probability recurrence uses O(1) extra memory and no factorials.
    long double logProbability = _depth * std::log1p(-static_cast<long double>(_q));
    const long double logOdds =
        std::log(static_cast<long double>(_q)) - std::log1p(-static_cast<long double>(_q));
    long double sum = 0.0L;
    long double compensation = 0.0L;
    for (int i = 0; ; ++i) {
        const double payoff = _option->payoff(assetPrice(_depth, i));
        if (payoff < 0.0 || !std::isfinite(payoff))
            throw std::domain_error("CRR expects a finite non-negative payoff.");
        if (payoff > 0.0) {
            const long double term = std::exp(
                logProbability - _depth * _log_risk_free +
                std::log(static_cast<long double>(payoff)));
            // Compensated summation reduces cancellation in accumulated rounding errors.
            const long double corrected = term - compensation;
            const long double next = sum + corrected;
            compensation = (next - sum) - corrected;
            sum = next;
        }
        if (i == _depth)
            break;
        logProbability += std::log(static_cast<long double>(_depth - i)) -
                          std::log(static_cast<long double>(i + 1)) + logOdds;
    }
    return finance_detail::checkedResult(sum);
}

