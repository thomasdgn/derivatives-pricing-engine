import Plotly from "plotly.js-dist-min";
import type { Data, Layout } from "plotly.js";
import { useEffect, useRef, useState } from "react";
import { fmt, type Market, type Result } from "./model";
import { ChartNoAxesCombined, Expand, Minimize2 } from "lucide-react";
const mint = "#41dfba",
  blue = "#78a6ff",
  purple = "#b29aff";
const axis = {
  gridcolor: "#252d39",
  zeroline: false,
  automargin: true,
  nticks: 7,
  tickfont: { size: 11 },
};
function Chart({
  title,
  data,
  x = "",
  y = "Value ($)",
  height = 280,
  extra = {},
}: {
  title: string;
  data: Data[];
  x?: string;
  y?: string;
  height?: number;
  extra?: Partial<Layout>;
}) {
  const ref = useRef<HTMLDivElement>(null);
  const [large, expand] = useState(false);
  useEffect(() => {
    const node = ref.current!;
    Plotly.react(
      node,
      data,
      {
        autosize: true,
        height: large ? window.innerHeight * 0.76 : height,
        margin: { l: 55, r: 22, t: 40, b: 48 },
        paper_bgcolor: "transparent",
        plot_bgcolor: "transparent",
        font: {
          family: "Inter Variable, sans-serif",
          color: "#9aa9bd",
          size: 12,
        },
        legend: { orientation: "h", y: 1.04, yanchor: "bottom", x: 0 },
        hovermode: "x unified",
        hoverlabel: { bgcolor: "#171f2b", font: { color: "#e4eeff" } },
        xaxis: { ...axis, title: { text: x, font: { size: 12 } } },
        yaxis: { ...axis, title: { text: y, font: { size: 12 } } },
        ...extra,
      },
      { displayModeBar: false, scrollZoom: false },
    );
    const observer = new ResizeObserver(() => {
      if (node.clientWidth) Plotly.Plots.resize(node);
    });
    observer.observe(node);
    const escape = (e: KeyboardEvent) => {
      if (e.key === "Escape") expand(false);
    };
    window.addEventListener("keydown", escape);
    return () => {
      window.removeEventListener("keydown", escape);
      observer.disconnect();
      Plotly.purge(node);
    };
  }, [data, large]);
  return (
    <section className={"panel chart " + (large ? "large" : "")}>
      <div className="row">
        <h3>
          <ChartNoAxesCombined />
          {title}
        </h3>
        <button
          aria-label={large ? "Close chart" : "Expand " + title}
          onClick={() => expand(!large)}
        >
          {large ? <Minimize2 /> : <Expand />}
        </button>
      </div>
      <div className="plot" ref={ref} />
    </section>
  );
}
function line(
  rows: number[][],
  index: number,
  name: string,
  color = mint,
): Data {
  return {
    type: "scatter",
    mode: "lines",
    name,
    x: rows.map((r) => r[0]),
    y: rows.map((r) => r[index]),
    line: { color, width: 2.6 },
    hovertemplate: "%{y:.4f}",
  };
}
type Props = { m: Market; r: Result };
export function Payoff({ m, r }: Props) {
  const data: Data[] = [];
  if (r.values.bs !== undefined)
    data.push({
      ...line(r.curve, 2, "Option value"),
      fill: "tozeroy",
      fillcolor: "rgba(64,222,186,.09)",
    });
  data.push({
    ...line(
      r.curve,
      1,
      m.kind === "American" ? "Intrinsic value" : "Expiry payoff",
    ),
    line: {
      color: blue,
      dash: "dash",
      width: 2,
      shape: m.kind === "Digital" ? (m.call ? "hv" : "vh") : "linear",
    },
  });
  return (
    <Chart
      title={data.length === 2 ? "Option value & payoff" : "Payoff profile"}
      data={data}
      height={319}
      x={
        m.kind === "Asian" ? "Average fixing price ($)" : "Underlying price ($)"
      }
      extra={{
        showlegend: true,
        shapes: [
          {
            type: "line",
            x0: m.strike,
            x1: m.strike,
            y0: 0,
            y1: 1,
            yref: "paper",
            line: { color: "#77879e", dash: "dot", width: 1 },
          },
        ],
        annotations: [
          {
            x: m.strike,
            y: 0.94,
            yref: "paper",
            text: "Strike $" + m.strike,
            showarrow: false,
            bgcolor: "#263142",
            borderpad: 5,
            font: { color: "#cdd8ea", size: 11 },
          },
        ],
      }}
    />
  );
}
export function Greeks({ m, r, name }: Props & { name: string }) {
  const [axis, setAxis] = useState("Spot ($)");
  const x = r.grid[0].map((_, i) => (m.spot * (7 + i)) / 10);
  const y = r.grid.map((_, i) => (m.vol * (5 + i)) / 10);
  return (
    <>
      <div className="axis">
        {Object.keys(r.sensitivities).map((k) => (
          <button
            key={k}
            className={axis === k ? "active" : ""}
            onClick={() => setAxis(k)}
          >
            {k}
          </button>
        ))}
      </div>
      <Chart
        title={name + " sensitivity"}
        x={axis}
        y={name}
        data={[
          line(
            r.sensitivities[axis].map((row) => [row.x, row[name]]),
            1,
            name,
          ),
        ]}
      />
      <Chart
        title="Option value by spot and volatility"
        x="Spot ($)"
        y="Volatility (%)"
        height={360}
        data={[
          {
            type: "heatmap",
            x,
            y,
            z: r.grid,
            colorscale: [
              [0, "#1a2243"],
              [0.5, "#196c80"],
              [1, mint],
            ],
            hovertemplate:
              "Spot $%{x:.2f}<br>Vol %{y:.1f}%<br>$%{z:.4f}<extra></extra>",
          },
        ]}
      />
    </>
  );
}
export function Paths({ r, m }: Props) {
  const series: Data[] = r.paths.map((path, i) => ({
    x: path.map((_, j) => (m.expiry * j) / (path.length - 1)),
    y: path,
    type: "scatter",
    mode: "lines",
    showlegend: false,
    line: { width: 1.3, color: [blue, purple, mint][i % 3] },
    opacity: 0.7,
    name: "Path " + (i + 1),
  }));
  if (m.kind === "Asian") {
    const path = r.paths[0];
    series.push({
      x: path.slice(1).map((_, i) => (m.expiry * (i + 1)) / (path.length - 1)),
      y: path
        .slice(1)
        .map(
          (_, i) => path.slice(1, i + 2).reduce((a, b) => a + b, 0) / (i + 1),
        ),
      name: "Path 1 · running mean",
      line: { color: "#ffbb66", width: 3 },
    });
  }
  return (
    <>
      <Chart
        title="Simulated paths"
        x="Time (years)"
        y="Spot ($)"
        data={series}
        extra={{ hovermode: "closest" }}
      />
      <div className="pair">
        {[r.terminal, r.payoff].map((sample, i) => (
          <Chart
            key={i}
            title={i ? "Payoff distribution" : "Terminal distribution"}
            x={i ? "Payoff ($)" : "Spot ($)"}
            y="Count"
            data={[
              {
                type: "histogram",
                x: sample,
                marker: { color: i ? purple : blue },
              },
            ]}
          />
        ))}
      </div>
      <small>
        Preview of 25 paths and {r.terminal.length} distribution samples. The
        estimate uses {m.paths.toLocaleString("en-US")} paths.
      </small>
    </>
  );
}
export function Convergence({ r }: { r: Result }) {
  return (
    <>
      {[r.lattice, r.mc].map((rows, i) => {
        if (!rows.length) return null;
        const data = [
          line(rows, 1, i ? "Monte Carlo" : "CRR", i ? purple : blue),
        ];
        if (r.values.bs !== undefined)
          data.push(
            line(
              rows.map(([n]) => [n, r.values.bs]),
              1,
              "Black–Scholes",
            ),
          );
        return (
          <Chart
            key={i}
            title={(i ? "Monte Carlo" : "CRR") + " convergence"}
            data={data}
            x={i ? "Paths" : "Steps"}
          />
        );
      })}
    </>
  );
}
export function Tree({ r, m }: Props) {
  const [id, setId] = useState(0);
  const node = r.nodes[id] ?? r.nodes[0];
  if (!node) return <div className="panel">{r.treeError}</div>;
  const pos = (n: number, i: number) => [
    64 + 136 * n,
    52 + (m.depth + n - 2 * i) * 54,
  ];
  return (
    <section className="panel">
      <h3>CRR lattice · {m.depth} steps</h3>
      <p>
        Select a node to inspect it.{" "}
        {m.kind === "American"
          ? "Gold marks early exercise, including ties."
          : ""}
      </p>
      <div className="scroll">
        <div
          className="tree"
          style={{ width: 128 + 136 * m.depth, height: 104 + 108 * m.depth }}
        >
          {r.nodes.map(([n, i, spot, value, exercise], j) => {
            const [x, y] = pos(n, i);
            return (
              <div key={j}>
                {n < m.depth &&
                  [-1, 1].map((side) => (
                    <i
                      key={side}
                      style={{
                        left: x,
                        top: y,
                        transform: "rotate(" + side * 21.66 + "deg)",
                      }}
                    />
                  ))}
                <button
                  style={{ left: x, top: y }}
                  className={
                    (exercise ? "exercise " : "") +
                    (node === r.nodes[j] ? "active" : "")
                  }
                  onClick={() => setId(j)}
                >
                  <small>S {fmt(spot, 2)}</small>
                  <b>{"$" + fmt(value, 3)}</b>
                </button>
              </div>
            );
          })}
        </div>
      </div>
      <p>
        Step {node[0]} · {node[1]} up moves · Spot {"$" + fmt(node[2])} · Value{" "}
        {"$" + fmt(node[3])} ·{" "}
        {node[0] === m.depth ? "Expiry" : node[4] ? "Exercise" : "Continue"}
      </p>
    </section>
  );
}
