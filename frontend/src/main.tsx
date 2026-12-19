import { useEffect, useState } from "react";
import { createRoot } from "react-dom/client";
import {
  Activity,
  Layers,
  SlidersHorizontal,
  RotateCcw,
  ArrowRight,
  ChartSpline,
  Network,
  Shuffle,
  Scale,
  Calculator,
  ScanLine,
} from "lucide-react";
import {
  fmt,
  initial,
  models,
  units,
  request,
  type Market,
  type Result,
} from "./model";
import { Payoff, Greeks, Paths, Convergence, Tree } from "./Charts";
import "@fontsource-variable/inter";
import "./app.css";
const tabs = [
  "Pricing",
  "Greeks",
  "Model comparison",
  "Monte Carlo",
  "Binomial tree",
];
const icons = [Calculator, ChartSpline, Scale, Shuffle, Network];
function Settings({
  apply,
  busy,
  page,
}: {
  apply: (m: Market) => void;
  busy: boolean;
  page: number;
}) {
  const [m, set] = useState(initial);
  function field(
    key: Exclude<keyof Market, "kind" | "call">,
    label: string,
    min: number,
    max: number,
    suffix = "",
    step: number | "any" = "any",
  ) {
    return (
      <label>
        {label}
        <span className="input">
          <input
            type="number"
            aria-label={label}
            min={min}
            max={max}
            step={step}
            required
            value={Number.isNaN(m[key]) ? "" : m[key]}
            onChange={(e) => set({ ...m, [key]: e.target.valueAsNumber })}
          />
          {suffix}
        </span>
      </label>
    );
  }
  return (
    <form
      className="panel settings"
      onSubmit={(e) => {
        e.preventDefault();
        apply({ ...m });
      }}
    >
      <div className="row">
        <h3>
          <SlidersHorizontal />
          Parameters
        </h3>
        <button
          type="button"
          aria-label="Reset parameters"
          title="Reset parameters"
          onClick={() => {
            set(initial);
            apply({ ...initial });
          }}
        >
          <RotateCcw />
        </button>
      </div>
      <label>
        Option type
        <select
          value={m.kind}
          onChange={(e) => set({ ...m, kind: e.target.value })}
        >
          {["European", "Digital", "American", "Asian"].map((s) => (
            <option key={s}>{s}</option>
          ))}
        </select>
      </label>
      <div className="switch">
        {["Call", "Put"].map((s, i) => (
          <button
            type="button"
            key={s}
            aria-pressed={m.call === (i === 0)}
            onClick={() => set({ ...m, call: i === 0 })}
          >
            {s}
          </button>
        ))}
      </div>
      <div className="pair">
        {field("spot", "Spot price", 0.01, 100000, "$")}
        {field("strike", "Strike price", 0.01, 100000, "$")}
      </div>
      {field("expiry", "Time to expiry", 0.001, 10, "years")}
      <div className="pair">
        {field("vol", "Volatility", 1, 150, "%")}
        {field("rate", "Risk-free rate", -20, 50, "%")}
      </div>
      <hr />
      {m.kind !== "Asian" && field("steps", "CRR steps", 10, 1000, "", 1)}
      {m.kind !== "American" && (
        <div className="pair">
          {field("paths", "MC paths", 100, 200000, "", 1)}
          {field("seed", "Seed", 0, 2147483647, "", 1)}
        </div>
      )}
      {m.kind === "Asian" &&
        field("fixings", "Equally spaced fixings", 1, 60, "", 1)}
      {page === 4 &&
        m.kind !== "Asian" &&
        field("depth", "Display depth", 1, 8, "", 1)}
      <button className="primary" disabled={busy}>
        {busy ? "Calculating…" : "Calculate"}
        <ArrowRight />
      </button>
    </form>
  );
}
function Implied({ m }: { m: Market }) {
  const [answer, set] = useState("");
  return (
    <form
      className="panel iv"
      onSubmit={async (e) => {
        e.preventDefault();
        const price = new FormData(e.currentTarget).get("premium");
        try {
          const result = await request<{ vol: number }>(
            "implied?premium=" + price,
            m,
          );
          set(fmt(result.vol * 100, 3) + "%");
        } catch (error) {
          set((error as Error).message);
        }
      }}
    >
      <h3>
        <ScanLine />
        Implied volatility
      </h3>
      <input
        name="premium"
        aria-label="Market premium"
        required
        placeholder="Market price ($)"
        min="0"
        step="any"
        type="number"
        onChange={() => set("")}
      />
      <button>Solve</button>
      <output>{answer}</output>
    </form>
  );
}
function App() {
  const [page, go] = useState(0),
    [m, apply] = useState(initial),
    [greek, pick] = useState("Delta");
  const [r, setResult] = useState<Result>(),
    [error, fail] = useState("");
  useEffect(() => {
    const controller = new AbortController();
    request<Result>("price", m, controller.signal)
      .then(setResult)
      .catch((e) => {
        if (!controller.signal.aborted) fail(e.message);
      });
    return () => controller.abort();
  }, [m]);
  const busy = !r && !error;
  const v = r?.values;
  const available = v ? Object.entries(models).filter(([k]) => k in v) : [];
  const compatible = [
    true,
    m.kind === "European",
    true,
    m.kind !== "American",
    m.kind !== "Asian",
  ][page];
  const run = (next: Market) => {
    setResult(undefined);
    fail("");
    apply(next);
  };
  return (
    <>
      <header>
        <div className="wrap">
          <div className="brand">
            <Layers />
            Derivatives Pricing Engine
          </div>
          <nav>
            {tabs.map((name, i) => {
              const Icon = icons[i];
              return (
                <button
                  key={i}
                  onClick={() => go(i)}
                  aria-current={page === i ? "page" : undefined}
                >
                  <Icon />
                  {name}
                </button>
              );
            })}
          </nav>
          <small className="status">
            <Activity />
            {error ? "Check inputs" : busy ? "Computing" : "C++ engine online"}
          </small>
        </div>
      </header>
      <main className="wrap">
        <div className="heading">
          <h1>{page === 0 ? "Option pricing" : tabs[page]}</h1>
          <span>
            {m.kind} {m.call ? "call" : "put"} <em>/</em> K {m.strike}{" "}
            <em>/</em> {m.expiry}Y
          </span>
        </div>
        <div className="layout">
          <Settings apply={run} busy={busy} page={page} />
          <article>
            {error && <p role="alert">{error}</p>}
            {busy && <div className="loading">Calculating values…</div>}
            {r && v && (
              <>
                <div className="metrics">
                  {available.map(([k, name]) => (
                    <section className={"panel " + k} key={k}>
                      <small>
                        <i />
                        {name}
                      </small>
                      <strong>{"$" + fmt(v[k])}</strong>
                      <small>
                        {k === "bs"
                          ? "Closed form"
                          : k === "mc"
                            ? "95% CI  " +
                              fmt(v.low, 3) +
                              " – " +
                              fmt(v.high, 3)
                            : m.steps + " steps"}
                      </small>
                    </section>
                  ))}
                </div>
                {!compatible ? (
                  <section className="panel">
                    Choose{" "}
                    {page === 1
                      ? "European"
                      : page === 3
                        ? "European, Digital or Asian"
                        : "European, Digital or American"}{" "}
                    in Parameters and click Calculate to use this view.
                  </section>
                ) : (
                  <>
                    {page === 0 && <Payoff m={m} r={r} />}
                    {(page === 0 || page === 1) && r.greeks && (
                      <section className="panel strip">
                        {Object.entries(units).map(([name, label]) => (
                          <button
                            key={name}
                            className={
                              page === 1 && greek === name ? "active" : ""
                            }
                            onClick={() => {
                              pick(name);
                              go(1);
                            }}
                          >
                            <small>{name}</small>
                            <strong>{fmt(r.greeks![name])}</strong>
                            <small>{label}</small>
                          </button>
                        ))}
                      </section>
                    )}
                    {page === 0 && r.greeks && (
                      <Implied m={m} key={JSON.stringify(m)} />
                    )}
                    {page === 1 && <Greeks r={r} m={m} name={greek} />}
                    {page === 2 && (
                      <>
                        <section className="panel scroll">
                          <table>
                            <thead>
                              <tr>
                                {[
                                  "Model",
                                  "Absolute error",
                                  "Relative error",
                                  "Runtime",
                                ].map((s) => (
                                  <th key={s}>{s}</th>
                                ))}
                              </tr>
                            </thead>
                            <tbody>
                              {available.map(([k, name]) => {
                                const diff = Math.abs(v[k] - v.bs);
                                return (
                                  <tr key={k}>
                                    <td>{name}</td>
                                    <td>
                                      {k === "bs"
                                        ? "Reference"
                                        : Number.isFinite(diff)
                                          ? fmt(diff)
                                          : "—"}
                                    </td>
                                    <td>
                                      {v.bs && k !== "bs"
                                        ? fmt((diff / v.bs) * 100, 3) + "%"
                                        : "—"}
                                    </td>
                                    <td>{fmt(v[k + "Ms"])} ms</td>
                                  </tr>
                                );
                              })}
                            </tbody>
                          </table>
                          <small>
                            Single C++ run. Errors use the closed form where
                            available.
                          </small>
                        </section>
                        <Convergence r={r} />
                      </>
                    )}
                    {page === 3 && <Paths r={r} m={m} />}
                    {page === 4 && <Tree r={r} m={m} />}
                  </>
                )}
              </>
            )}
          </article>
        </div>
      </main>
    </>
  );
}
createRoot(document.getElementById("root")!).render(<App />);
