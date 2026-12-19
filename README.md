# Derivatives Pricing Engine

[![Check](https://github.com/thomasdgn/derivatives-pricing-engine/actions/workflows/check.yml/badge.svg)](https://github.com/thomasdgn/derivatives-pricing-engine/actions/workflows/check.yml)
[![Open in GitHub Codespaces](https://github.com/codespaces/badge.svg)](https://codespaces.new/thomasdgn/derivatives-pricing-engine)

**How much does a numerical option price depend on the method, the time grid and the number of paths?** This C++17 project lets you price the same contract three ways and inspect where the numbers come from.

I started with an academic C++ for Finance project implementing option contracts, Black–Scholes, binomial pricing and Monte Carlo. I then extended it into a portfolio project with a CLI, risk analytics, a Python API and an interactive dashboard. I used AI assistance for the extensions, including the frontend, integration, tests and documentation.

![European call with a price comparison, payoff curve and Greeks](docs/pricing.png)

## A first experiment

Start with a one-year European call, spot and strike both $100, a 5% continuously compounded rate and 20% volatility. Black–Scholes gives **$10.4506**. The 200-step tree gives **$10.4592**. In the run above, Monte Carlo gave **$10.4735** with 20,000 paths.

1. In **Model comparison**, increase the tree depth. Observe how the signed pricing difference can change direction as the lattice moves relative to the strike.
2. In **Pricing**, enter `10.45058` as the market premium. Bisection recovers 20% implied volatility.
3. In **Greeks**, select Gamma and shorten expiry. Inspect how sensitivity concentrates near the strike.
4. Switch to an **American put** and open **Binomial tree**. Pick a gold node to compare immediate exercise with holding the option. The display has its own depth so every node remains readable.
5. For an **Asian call**, change the fixing count. **Monte Carlo** shows the first path’s running average and the distribution of terminal prices and payoffs.

| Contract · calls and puts | Closed form | Binomial | Monte Carlo |
| --- | :---: | :---: | :---: |
| European vanilla | ✓ | ✓ | ✓ |
| European cash digital | ✓ | ✓ | ✓ |
| American | — | ✓ | — |
| Arithmetic Asian | — | — | ✓ |

<details>
<summary>Explore Gamma and the spot / volatility heatmap</summary>

![Gamma and valuation surface](docs/greeks.png)
</details>

## Run the C++ engine

All commands start at the repository root. The CLI needs CMake 3.18+ and a C++17 compiler. These commands target Linux, including Ubuntu on WSL.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j 2
ctest --test-dir build --output-on-failure
./build/dpe --demo
./build/dpe
```

The demo prices eight contracts. The interactive menu accepts Enter for defaults. Enter rates and volatility as decimals in the CLI and API, percentages in the dashboard.

## Run the dashboard

[Open a Codespace](https://codespaces.new/thomasdgn/derivatives-pricing-engine) and open forwarded port **8765** once setup finishes. For a local installation use Python 3.12 with development headers and venv support, Node 24, npm and the C++ tools above.

```bash
bash setup.sh
bash serve.sh
```

Open [the dashboard](http://127.0.0.1:8765) or [the API explorer](http://127.0.0.1:8765/docs). After editing the UI, rebuild with `npm --prefix frontend run build` or run `npm --prefix frontend run dev` for hot reload alongside the API.

```bash
curl -X POST http://127.0.0.1:8765/api/price \
  -H 'Content-Type: application/json' \
  -d '{"kind":"European","spot":100,"strike":100,"vol":0.2,"rate":0.05,"expiry":1}'
```

## Inside the engine

| Layer | Where to start |
| --- | --- |
| Contracts and pricing | [Option](engine/Option.h), [Black–Scholes](engine/BlackScholesPricer.cpp), [CRR](engine/CRRPricer.cpp), [Monte Carlo](engine/BlackScholesMCPricer.cpp) |
| Scenario, Greeks and IV | [Analytics.cpp](engine/Analytics.cpp) |
| Terminal | [Interactive main](cli/main.cpp) |
| Web | [pybind11](backend/bindings.cpp) → [FastAPI](backend/app.py) → [React and Plotly](frontend/src/Charts.tsx) |
| Verification | [C++ numerical checks](tests/check.cpp), [API tests](tests/test_api.py), [browser workflow](frontend/tests.spec.ts) |

The underlying follows geometric Brownian motion with constant volatility, a flat rate and zero dividends. Scenarios use manual inputs. [Model notes](docs/models.md) cover the tree convention, error estimates, risk units and numerical limits.

The workflow builds the native module and UI, exercises the CLI, checks analytic Greeks against finite differences and runs a browser scenario. To repeat the browser test with the dashboard running, use `cd frontend`, `npx playwright install chromium`, then `APP_URL=http://127.0.0.1:8765/ npm test`.
