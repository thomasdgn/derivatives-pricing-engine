#include "Analytics.h"
#include "CRRPricer.h"
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

namespace py = pybind11;
using namespace dpe;

static py::dict analyze(Market m, int depth)
{
    py::dict output;
    Matrix mc, lattice, curve, grid;
    Values values;
    std::map<std::string, std::vector<Values>> sensitivities;
    Matrix nodes, paths;
    std::string treeError;
    {
        py::gil_scoped_release release;
        values = prices(m, &mc);
        auto option = contract(m);
        if (m.kind != "American")
            paths = simulate(m, std::min(m.paths, 1000));
        if (m.kind != "Asian")
        {
            try
            {
                nodes = tree(m, depth);
            }
            catch (const std::invalid_argument &error)
            {
                treeError = error.what();
            }
            for (int i = 1; i <= 10; ++i)
            {
                int n = i * m.steps / 10;
                if (m.vol * std::sqrt(m.expiry / n) >= 2)
                    continue;
                CRRPricer model(option.get(), n, m.spot, m.rate, m.vol);
                lattice.push_back({double(n), model(m.kind != "American")});
            }
        }
        for (int i = 0; i <= 80; ++i)
        {
            Market point = m;
            // Include the strike exactly, even for digital payoff jumps.
            const double lower = .6 * std::min(m.spot, m.strike);
            const double upper = 1.4 * std::max(m.spot, m.strike);
            point.spot = m.strike + (i - 40) * (i < 40 ? m.strike - lower : upper - m.strike) / 40;
            std::vector<double> row{point.spot, option->payoff(point.spot)};
            if (values.count("bs"))
                row.push_back(analytic(point));
            curve.push_back(row);
            if (m.kind == "European")
            {
                auto sample = [&](const std::string &axis, double coordinate) {
                    auto row = greeks(point);
                    row["x"] = coordinate;
                    sensitivities[axis].push_back(row);
                };
                sample("Spot ($)", point.spot);
                point = m;
                point.vol = m.vol * (.2 + i * .02);
                sample("Volatility (%)", point.vol * 100);
                point = m;
                point.expiry = m.expiry * (.02 + i * .0245);
                sample("Expiry (years)", point.expiry);
            }
        }
        if (m.kind == "European")
            for (int v = 5; v <= 15; ++v)
            {
                std::vector<double> row;
                for (int s = 7; s <= 13; ++s)
                {
                    Market point = m;
                    point.vol *= v / 10.;
                    point.spot *= s / 10.;
                    row.push_back(analytic(point));
                }
                grid.push_back(row);
            }
    }
    output["values"] = values;
    output["mc"] = mc;
    output["lattice"] = lattice;
    output["nodes"] = nodes;
    output["treeError"] = treeError;
    output["curve"] = curve;
    output["grid"] = grid;
    output["sensitivities"] = sensitivities;
    if (m.kind == "European")
        output["greeks"] = greeks(m);
    std::vector<double> terminal, payoff;
    for (auto &path : paths)
    {
        payoff.push_back(path.back());
        path.pop_back();
        terminal.push_back(path.back());
    }
    if (paths.size() > 25)
        paths.resize(25);
    output["paths"] = paths;
    output["terminal"] = terminal;
    output["payoff"] = payoff;
    return output;
}

PYBIND11_MODULE(native, module)
{
    py::class_<Market>(module, "Market")
        .def(py::init<>())
        .def_readwrite("kind", &Market::kind)
        .def_readwrite("call", &Market::call)
        .def_readwrite("spot", &Market::spot)
        .def_readwrite("strike", &Market::strike)
        .def_readwrite("expiry", &Market::expiry)
        .def_readwrite("rate", &Market::rate)
        .def_readwrite("vol", &Market::vol)
        .def_readwrite("steps", &Market::steps)
        .def_readwrite("paths", &Market::paths)
        .def_readwrite("seed", &Market::seed)
        .def_readwrite("fixings", &Market::fixings);
    module.def("analyze", &analyze);
    module.def("implied", &impliedVol);
}
