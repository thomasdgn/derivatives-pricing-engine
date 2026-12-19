#include "Analytics.h"
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <sstream>

using namespace dpe;

template <class T> T ask(const char *label, T current)
{
    for (;;)
    {
        std::cout << label << " [" << current << "] > ";
        std::string line;
        if (!std::getline(std::cin, line))
            std::exit(0);
        if (line.empty())
            return current;
        std::istringstream input(line);
        T value;
        if (input >> value && (input >> std::ws).eof())
            return value;
        std::cout << "Enter a valid value.\n";
    }
}

void quote(const Market &m)
{
    Matrix sequence;
    auto values = prices(m, &sequence);
    std::cout << "\n"
              << m.kind << (m.call ? " call" : " put") << "   S=" << m.spot << " K=" << m.strike << " T=" << m.expiry
              << " r=" << m.rate << " vol=" << m.vol << "\n";
    for (std::string key : {"bs", "crr", "mc"})
    {
        if (!values.count(key))
            continue;
        std::cout << std::setw(15)
                  << (key == "bs"   ? "Black-Scholes"
                      : key == "mc" ? "Monte Carlo"
                                    : "CRR")
                  << "  " << values[key] << "  (" << values[key + "Ms"] << " ms)\n";
    }
    if (values.count("mc"))
        std::cout << "95% CI [" << values["low"] << ", " << values["high"] << "]\n";
    if (m.kind == "European")
        for (auto [key, value] : greeks(m))
            std::cout << key << " " << value << "  ";
    std::cout << "\n";
}

int main(int argc, char **argv)
{
    std::cout << "DERIVATIVES PRICING ENGINE   /   C++17\n" << std::setprecision(7);
    Market m;
    if (argc == 2 && std::string(argv[1]) == "--demo")
    {
        for (auto kind : {"European", "Digital", "Asian", "American"})
            for (bool call : {true, false})
            {
                m.kind = kind;
                m.call = call;
                quote(m);
            }
        return 0;
    }
    for (;;)
    {
        std::cout << "\n1 Configure & price   2 Benchmark current market   3 Implied volatility\n"
                     "4 Tree   5 Sample path   6 MC convergence   0 Exit\n";
        int choice = ask("Choice", 2);
        try
        {
            if (choice == 0)
                break;
            if (choice == 1)
            {
                Market next = m;
                next.kind = ask("European / Asian / American / Digital", m.kind);
                next.call = ask("Call 1 / Put 0", m.call);
                next.spot = ask("Spot", m.spot);
                next.strike = ask("Strike", m.strike);
                next.expiry = ask("Years", m.expiry);
                next.rate = ask("Rate (decimal)", m.rate);
                next.vol = ask("Volatility (decimal)", m.vol);
                if (next.kind != "Asian")
                    next.steps = ask("CRR steps", m.steps);
                if (next.kind != "American")
                {
                    next.paths = ask("MC paths", m.paths);
                    next.seed = ask("Seed", m.seed);
                }
                if (next.kind == "Asian")
                    next.fixings = ask("Fixings", m.fixings);
                quote(next);
                m = next;
            }
            else if (choice == 2)
                quote(m);
            else if (choice == 3)
            {
                double vol = impliedVol(m, ask("Premium", 10.45));
                std::cout << vol * 100 << "%\n";
            }
            else if (choice == 4)
            {
                std::cout << "Step  Up  Spot  Value  Exercise\n";
                for (auto row : tree(m, ask("Depth", 3)))
                {
                    for (auto x : row)
                        std::cout << x << "  ";
                    std::cout << "\n";
                }
            }
            else if (choice == 5)
            {
                auto preview = simulate(m, 1);
                std::cout << "Path (last entry is payoff): ";
                for (auto x : preview.front())
                    std::cout << x << " ";
            }
            else if (choice == 6)
            {
                Matrix convergence;
                prices(m, &convergence);
                if (convergence.empty())
                    std::cout << "No MC for American options.\n";
                for (auto row : convergence)
                    std::cout << row[0] << " paths  " << row[1] << "\n";
            }
            else
                std::cout << "Choose 0 to 6.\n";
        }
        catch (const std::exception &e)
        {
            std::cout << e.what() << "\n";
        }
    }
}
