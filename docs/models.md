# Numerical conventions

## Closed form

With continuous compounding and no dividends,

$$d_1=\frac{\ln(S/K)+(r+\sigma^2/2)T}{\sigma\sqrt T},\qquad d_2=d_1-\sigma\sqrt T.$$

For a call take $a=1$, for a put $a=-1$. With $\Phi$ the standard normal CDF the vanilla price is

$$V=a[S\Phi(ad_1)-Ke^{-rT}\Phi(ad_2)].$$

A cash digital pays one unit on the specified side of the strike. Both directions include equality. Its price is $e^{-rT}\Phi(ad_2)$ for positive volatility and time. Equality matters on a discrete lattice.

The dashboard reports European vanilla Delta and Gamma per dollar of spot, Vega and Rho per percentage point and calendar Theta per day (365 days). The implementation differentiates the formula analytically. Tests independently bump the inputs. The IV solver brackets the premium between prices at 0% and 500% volatility, rejecting endpoints. It bisects 60 times. Close to intrinsic value, low Vega can make the inversion poorly conditioned.

## Binomial lattice

For $h=T/N$ the academic tree uses $u,d=\exp((r+\sigma^2/2)h\pm\sigma\sqrt h)$ and $q=(e^{rh}-d)/(u-d)$. This CRR-style variant shifts both factors. The direct constructor also accepts explicit per-step returns. The implementation checks the no-arbitrage condition. A coarse display tree may require more steps at high volatility.

$$H_{n,i}=e^{-rh}[qH_{n+1,i+1}+(1-q)H_{n+1,i}].$$

American contracts take the larger of that continuation and the intrinsic value. Gold includes ties, even when both values are zero. The display tree is recalculated at its own depth. Its root can differ from the main quote. Backward induction retains $O(N^2)$ nodes for inspection. European convergence samples use the equivalent terminal binomial sum in log space with $O(N)$ work. The headline timing measures the full tree.

## Sampling

Each increment uses a fresh standard normal $Z$.

$$S_{t+h}=S_t\exp((r-\sigma^2/2)h+\sigma\sqrt h Z).$$

Vanilla and digital simulations sample maturity directly. Asian contracts use the arithmetic mean of equally spaced observations through maturity, excluding the initial spot. Welford updates the mean and variance of discounted payoffs in one pass. The displayed approximate 95% interval is $\bar X\pm 1.96s/\sqrt n$. Rare events can give a misleadingly narrow interval when very few paths contribute. Sampling error typically falls as $1/\sqrt n$.

The Monte Carlo convergence plot uses ten cumulative checkpoints. The separate preview restarts the same seed and simulates up to 1,000 paths for the histograms, rendering 25 trajectories. Its intermediate grid and draws can differ from those of the price estimator. The normal distribution implementation can vary between standard libraries.

Timings are individual wall-clock observations in C++ and include model construction. They exclude HTTP, plotting and separate preview generation. For serious performance comparisons repeat measurements on a fixed machine.
