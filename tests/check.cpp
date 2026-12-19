#include "Analytics.h"
#include "CRRPricer.h"
#include <iostream>
using namespace dpe;

void near(double value, double expected, double tolerance = 1e-6)
{
    if (!(std::abs(value - expected) < tolerance))
        throw std::runtime_error(std::to_string(value) + " vs " + std::to_string(expected));
}

int main()
{
    Market m;
    near(analytic(m), 10.45058357);
    for (bool call : {true, false})
    {
        m.call = call;
        auto g = greeks(m);
        near(impliedVol(m, analytic(m)), m.vol);
        auto slope = [&](double Market::*field, double h) {
            Market a = m, b = m;
            a.*field += h;
            b.*field -= h;
            return (analytic(a) - analytic(b)) / (2 * h);
        };
        near(g["Delta"], slope(&Market::spot, .001));
        near(g["Theta"], -slope(&Market::expiry, .0001) / 365);
        near(g["Rho"], slope(&Market::rate, .00001) / 100);
        near(g["Vega"], slope(&Market::vol, .00001) / 100);
        Market a = m, b = m;
        a.spot += .01;
        b.spot -= .01;
        near(g["Gamma"], (analytic(a) + analytic(b) - 2 * analytic(m)) / .0001);
        auto option = contract(m);
        CRRPricer model(option.get(), m.steps, m.spot, m.rate, m.vol);
        near(model(), model(true));
        near(model(), analytic(m), .03);
        auto result = prices(m);
        near(result.at("mc"), prices(m).at("mc"));
        near(result.at("mc"), analytic(m), .5);
    }
    m.kind = "American";
    m.strike = 101;
    m.expiry = 5;
    auto american = contract(m);
    CRRPricer put(american.get(), 5, 100, .05, -.045, .01);
    near(put(), 3.10145577822);
    if (!put.getExercise(4, 0))
        return 1;
    m.kind = "Asian";
    m.fixings = 3;
    near(contract(m)->payoffPath({80, 100, 120}), 1);
    m.kind = "Digital";
    near(contract(m)->payoff(101), 1);
    std::cout << "Analytics OK\n";
}
