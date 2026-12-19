#include "Analytics.h"
#include "AmericanCallOption.h"
#include "AmericanPutOption.h"
#include "AsianCallOption.h"
#include "AsianPutOption.h"
#include "BlackScholesMCPricer.h"
#include "BlackScholesPricer.h"
#include "CRRPricer.h"
#include "CallOption.h"
#include "EuropeanDigitalCallOption.h"
#include "EuropeanDigitalPutOption.h"
#include "MT.h"
#include "PutOption.h"
#include <chrono>
#include <random>

namespace dpe
{
void Market::validate() const
{
    if (kind != "European" && kind != "Digital" && kind != "American" && kind != "Asian")
        throw std::invalid_argument("Unknown contract.");
    if (!(spot >= .01 && spot <= 100000 && strike >= .01 && strike <= 100000 && expiry >= .001 && expiry <= 10 &&
          rate >= -.2 && rate <= .5 && vol >= .01 && vol <= 1.5 && steps >= 10 && steps <= 1000 && paths >= 100 &&
          paths <= 200000 && seed >= 0 && fixings >= 1 && fixings <= 60))
        throw std::invalid_argument("Parameter outside supported range.");
}

template <class Call, class Put, class Dates>
static std::unique_ptr<Option> makeOption(const Market &m, const Dates &dates)
{
    if (m.call)
        return std::make_unique<Call>(dates, m.strike);
    return std::make_unique<Put>(dates, m.strike);
}

std::unique_ptr<Option> contract(const Market &m)
{
    m.validate();
    if (m.kind == "Digital")
        return makeOption<EuropeanDigitalCallOption, EuropeanDigitalPutOption>(m, m.expiry);
    if (m.kind == "American")
        return makeOption<AmericanCallOption, AmericanPutOption>(m, m.expiry);
    if (m.kind == "Asian")
    {
        std::vector<double> dates;
        for (int i = 1; i <= m.fixings; ++i)
            dates.push_back(m.expiry * i / m.fixings);
        return makeOption<AsianCallOption, AsianPutOption>(m, dates);
    }
    return makeOption<CallOption, PutOption>(m, m.expiry);
}

double analytic(const Market &m)
{
    if (m.kind == "Digital")
    {
        EuropeanDigitalCallOption call(m.expiry, m.strike);
        EuropeanDigitalPutOption put(m.expiry, m.strike);
        EuropeanDigitalOption *option = &call;
        if (!m.call)
            option = &put;
        return BlackScholesPricer(option, m.spot, m.rate, m.vol)();
    }
    if (m.kind != "European")
        throw std::invalid_argument("Closed form unavailable.");
    CallOption call(m.expiry, m.strike);
    PutOption put(m.expiry, m.strike);
    EuropeanVanillaOption *option = &call;
    if (!m.call)
        option = &put;
    return BlackScholesPricer(option, m.spot, m.rate, m.vol)();
}

Values greeks(const Market &m)
{
    if (m.kind != "European")
        throw std::invalid_argument("Vanilla Greeks only.");
    const double sign = m.call ? 1 : -1;
    const double root = std::sqrt(m.expiry);
    const double d1 = (std::log(m.spot / m.strike) + (m.rate + .5 * m.vol * m.vol) * m.expiry) / (m.vol * root);
    const double d2 = d1 - m.vol * root;
    const double density = std::exp(-.5 * d1 * d1) / std::sqrt(2 * std::acos(-1.));
    const auto cdf = [](double x) { return .5 * std::erfc(-x / std::sqrt(2.)); };
    const double bond = m.strike * std::exp(-m.rate * m.expiry) * cdf(sign * d2);
    return {{"Delta", sign * cdf(sign * d1)},
            {"Gamma", density / (m.spot * m.vol * root)},
            {"Vega", m.spot * density * root / 100},
            {"Theta", (-m.spot * density * m.vol / (2 * root) - sign * m.rate * bond) / 365},
            {"Rho", sign * m.expiry * bond / 100}};
}

double impliedVol(Market m, double premium)
{
    if (m.kind != "European")
        throw std::invalid_argument("Vanilla options only.");
    double low = 0, high = 5;
    m.vol = low;
    const double floor = analytic(m);
    m.vol = high;
    if (!(premium > floor && premium < analytic(m)))
        throw std::invalid_argument("Premium must lie strictly between prices at 0% and 500% volatility.");
    for (int i = 0; i < 60; ++i)
    {
        m.vol = (low + high) / 2;
        if (analytic(m) < premium)
            low = m.vol;
        else
            high = m.vol;
    }
    return (low + high) / 2;
}

Values prices(const Market &m, Matrix *convergence)
{
    auto option = contract(m);
    Values result;
    using Clock = std::chrono::steady_clock;
    auto measure = [&](std::string name, auto calculate) {
        const auto start = Clock::now();
        result[name] = calculate();
        result[name + "Ms"] = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
    };
    if (m.kind == "European" || m.kind == "Digital")
        measure("bs", [&] { return analytic(m); });
    if (m.kind != "Asian")
        measure("crr", [&] { return CRRPricer(option.get(), m.steps, m.spot, m.rate, m.vol)(); });
    if (m.kind != "American")
    {
        MT::seed(m.seed);
        measure("mc", [&] {
            BlackScholesMCPricer mc(option.get(), m.spot, m.rate, m.vol);
            for (int i = 1; i <= 10; ++i)
            {
                int target = i * m.paths / 10;
                mc.generate(target - static_cast<int>(mc.getNbPaths()));
                if (convergence)
                    convergence->push_back({double(target), mc()});
            }
            auto ci = mc.confidenceInterval();
            result["low"] = ci[0];
            result["high"] = ci[1];
            return mc();
        });
    }
    return result;
}

Matrix tree(const Market &m, int depth)
{
    if (depth < 1 || depth > 8)
        throw std::invalid_argument("Choose 1 to 8 steps.");
    auto option = contract(m);
    CRRPricer model(option.get(), depth, m.spot, m.rate, m.vol);
    model.compute();
    Matrix nodes;
    for (int n = 0; n <= depth; ++n)
        for (int i = 0; i <= n; ++i)
            nodes.push_back({double(n), double(i), model.getSpot(n, i), model.get(n, i),
                             double(n < depth && model.getExercise(n, i))});
    return nodes;
}

// Independent preview sample. The estimator above only stores running moments.
Matrix simulate(const Market &m, int count)
{
    auto option = contract(m);
    if (count < 1 || count > 2000 || option->isAmericanOption())
        throw std::invalid_argument("Invalid preview.");
    std::mt19937 engine(m.seed);
    std::normal_distribution<double> normal;
    int steps = option->isAsianOption() ? m.fixings : 60;
    const double dt = m.expiry / steps;
    Matrix paths;
    for (int i = 0; i < count; ++i)
    {
        std::vector<double> path;
        double spot = m.spot;
        for (int j = 0; j < steps; ++j)
        {
            spot *= std::exp((m.rate - .5 * m.vol * m.vol) * dt + m.vol * std::sqrt(dt) * normal(engine));
            path.push_back(spot);
        }
        const double payoff = option->payoffPath(path);
        path.insert(path.begin(), m.spot);
        path.push_back(payoff);
        paths.push_back(std::move(path));
    }
    return paths;
}
} // namespace dpe
