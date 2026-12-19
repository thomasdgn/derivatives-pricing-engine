export const initial = {
  kind: "European",
  call: true,
  spot: 100,
  strike: 100,
  expiry: 1,
  rate: 5,
  vol: 20,
  steps: 200,
  paths: 20000,
  seed: 42,
  fixings: 12,
  depth: 4,
};
export type Market = typeof initial;
type Values = Record<string, number>;
export type Result = {
  values: Values;
  curve: number[][];
  greeks?: Values;
  sensitivities: Record<string, Values[]>;
  grid: number[][];
  nodes: number[][];
  treeError: string;
  paths: number[][];
  payoff: number[];
  terminal: number[];
  mc: number[][];
  lattice: number[][];
};
export const models = {
  bs: "Black–Scholes",
  crr: "Binomial CRR",
  mc: "Monte Carlo",
};
export const units = {
  Delta: "Per $1 spot",
  Gamma: "Delta per $1",
  Vega: "Per vol point",
  Theta: "Per day",
  Rho: "Per rate point",
};
export const fmt = (v: number, d = 4) =>
  v.toLocaleString("en-US", {
    maximumFractionDigits: d,
    minimumFractionDigits: d,
  });
export async function request<T>(
  route: string,
  m: Market,
  signal?: AbortSignal,
): Promise<T> {
  const response = await fetch("/api/" + route, {
    method: "POST",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify({ ...m, rate: m.rate / 100, vol: m.vol / 100 }),
    signal,
  });
  const data = await response.json();
  if (!response.ok)
    throw Error(
      typeof data.detail === "string"
        ? data.detail
        : "Check the parameter ranges.",
    );
  return data;
}
