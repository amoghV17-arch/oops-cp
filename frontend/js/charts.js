/* charts.js: Chart.js configs for the Analytics page.
   Signature element: ERROR WHISKERS. Every test point is joined to the fit by a hairline
   whose length is that point's error. The picture of "how wrong" is the model's result.

   Input is the training-result object from POST /api/model/train. Nothing is computed here
   except pixel positions; every number comes from the backend. */
(function () {
  const PL = (window.PL = window.PL || {});
  const live = []; // charts to destroy on re-render

  const compact = new Intl.NumberFormat("en-US", { notation: "compact", maximumFractionDigits: 1 });
  const full = new Intl.NumberFormat("en-US", { maximumFractionDigits: 2 });

  function destroyAll() { while (live.length) { const c = live.pop(); if (c._stop) c._stop(); c.destroy(); } }

  function baseOptions(t, xTitle, yTitle) {
    Chart.defaults.font.family = t.font;
    Chart.defaults.color = t.ink3;
    return {
      responsive: true,
      maintainAspectRatio: false,
      animation: false, // we drive the entrance ourselves
      layout: { padding: { top: 8, right: 14 } },
      interaction: { mode: "nearest", intersect: false },
      scales: {
        x: {
          title: { display: !!xTitle, text: xTitle, color: t.ink2, font: { size: 12.5, weight: "500" }, align: "end" },
          grid: { color: t.line2, drawTicks: false }, border: { color: t.line },
          ticks: { color: t.ink3, padding: 8, maxTicksLimit: 7, callback: (v) => compact.format(v) },
        },
        y: {
          title: { display: !!yTitle, text: yTitle, color: t.ink2, font: { size: 12.5, weight: "500" }, align: "end" },
          grid: { color: t.line2, drawTicks: false }, border: { display: false },
          ticks: { color: t.ink3, padding: 10, maxTicksLimit: 6, callback: (v) => compact.format(v) },
        },
      },
      plugins: { legend: { display: false } },
    };
  }

  function tooltip(t, lines) {
    return {
      enabled: true, displayColors: false, padding: 12, cornerRadius: 8,
      backgroundColor: t.paper, borderColor: t.line, borderWidth: 1,
      titleColor: t.ink, bodyColor: t.ink2, bodySpacing: 4,
      titleFont: { family: t.font, size: 13, weight: "600" }, bodyFont: { family: t.font, size: 12.5 },
      callbacks: { title: () => "", label: (c) => lines(c.dataIndex) },
    };
  }

  /* ---------- the whisker + fit-line plugin ---------- */
  const fitPlugin = {
    id: "fitplugin",
    beforeDatasetsDraw(chart) {
      const m = chart.$model; if (!m) return;
      const { ctx, scales: { x, y } } = chart;
      const t = chart.$t ?? 1;          // 0..1 entrance progress
      const w = chart.$w ?? 1;          // 0..1 whisker visibility (toggle)
      const hv = chart.$hover;
      ctx.save();
      ctx.beginPath(); ctx.rect(chart.chartArea.left, chart.chartArea.top - 6, chart.chartArea.width, chart.chartArea.height + 12); ctx.clip();

      // 1) reference/fit line, sweeping left to right
      if (m.line && m.line.x && m.line.x.length >= 2) {
        const last = m.line.x.length - 1;
        const lineP = Math.min(1, t / 0.55);
        const x0 = x.getPixelForValue(m.line.x[0]), y0 = y.getPixelForValue(m.line.y[0]);
        const x1 = x.getPixelForValue(m.line.x[last]), y1 = y.getPixelForValue(m.line.y[last]);
        ctx.lineCap = "round"; ctx.lineWidth = 2.4;
        ctx.strokeStyle = m.kind === "simple" ? m.colors.fit : m.colors.ink3;
        if (m.kind === "multiple") ctx.setLineDash([6, 6]);
        ctx.beginPath(); ctx.moveTo(x0, y0); ctx.lineTo(x0 + (x1 - x0) * lineP, y0 + (y1 - y0) * lineP); ctx.stroke();
        ctx.setLineDash([]);
      }

      // 2) whiskers, each one grows from the line to its point (staggered across x)
      if (w > 0.001) {
        const n = m.px.length;
        const step = n > 3000 ? Math.ceil(n / 1500) : 1;
        const phase = Math.max(0, (t - 0.35) / 0.65);
        ctx.lineWidth = 1;
        for (let i = 0; i < n; i += step) {
          const delay = (i / n) * 0.45;
          const p = Math.min(1, Math.max(0, (phase - delay) / 0.55)) * w;
          if (p <= 0) continue;
          const px = x.getPixelForValue(m.px[i]);
          const ya = y.getPixelForValue(m.py[i]);   // the point
          const yb = y.getPixelForValue(m.ry[i]);   // where the model says it should be
          ctx.strokeStyle = m.colors.errA;
          ctx.beginPath(); ctx.moveTo(px, yb); ctx.lineTo(px, yb + (ya - yb) * p); ctx.stroke();
        }
        if (hv != null && hv >= 0) {
          const px = x.getPixelForValue(m.px[hv]);
          ctx.strokeStyle = m.colors.err; ctx.lineWidth = 2.6;
          ctx.beginPath(); ctx.moveTo(px, y.getPixelForValue(m.ry[hv])); ctx.lineTo(px, y.getPixelForValue(m.py[hv])); ctx.stroke();
        }
      }
      ctx.restore();
      ctx.save();
      ctx.globalAlpha = Math.min(1, t * 2.4); // points fade in first
    },
    afterDatasetsDraw(chart) {
      chart.ctx.restore();
      const m = chart.$model, hv = chart.$hover;
      if (!m || hv == null || hv < 0) return;
      const { ctx, scales: { x, y } } = chart;
      const px = x.getPixelForValue(m.px[hv]);
      ctx.save();
      ctx.fillStyle = m.colors.paper; ctx.strokeStyle = m.colors.ink; ctx.lineWidth = 2;
      ctx.beginPath(); ctx.arc(px, y.getPixelForValue(m.py[hv]), 5.5, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
      ctx.fillStyle = m.colors.fit; ctx.strokeStyle = m.colors.paper; ctx.lineWidth = 1.5;
      ctx.beginPath(); ctx.arc(px, y.getPixelForValue(m.ry[hv]), 4, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
      ctx.restore();
    },
  };

  /** Hero chart. Simple model: feature vs target with the fitted line.
      Multiple model: actual vs predicted with the perfect-prediction diagonal. */
  function drawFit(canvas, res) {
    const t = PL.theme.tokens();
    const simple = res.model === "simple" && res.points.x && res.line;
    const actual = res.points.actual, pred = res.points.predicted;
    const n = actual.length;
    let px, py, ry, line, xTitle, yTitle;
    if (simple) {
      px = res.points.x; py = actual; ry = pred; line = res.line;
      xTitle = res.features[0]; yTitle = res.target;
    } else {
      px = actual; py = pred; ry = actual; // whisker runs from the point to the y = x diagonal
      const lo = Math.min(...actual, ...pred), hi = Math.max(...actual, ...pred);
      line = { x: [lo, hi], y: [lo, hi] };
      xTitle = "Actual " + res.target; yTitle = "Predicted " + res.target;
    }
    const errA = hexA(t.err, 0.26);
    const data = px.map((v, i) => ({ x: v, y: py[i] }));
    const opts = baseOptions(t, xTitle, yTitle);
    opts.plugins.tooltip = tooltip(t, (i) => [
      "Actual   " + full.format(actual[i]),
      "Predicted   " + full.format(pred[i]),
      "Off by   " + (pred[i] - actual[i] >= 0 ? "+" : "−") + full.format(Math.abs(pred[i] - actual[i])),
    ]);
    opts.onHover = (e, els, chart) => {
      const idx = els.length ? els[0].index : -1;
      if (idx !== chart.$hover) { chart.$hover = idx; chart.draw(); }
    };
    const chart = new Chart(canvas, {
      type: "scatter",
      data: { datasets: [{ data, pointRadius: n > 600 ? 2.6 : 3.6, pointHoverRadius: 0, backgroundColor: hexA(t.pt, 0.62), borderWidth: 0 }] },
      options: opts,
      plugins: [fitPlugin],
    });
    chart.$model = { kind: simple ? "simple" : "multiple", px, py, ry, line, colors: { fit: t.fit, err: t.err, errA, ink: t.ink, ink3: t.ink3, paper: t.paper } };
    chart.$t = 0; chart.$w = 1; chart.$hover = -1;
    chart._stop = PL.motion.tween(1500, (p) => { chart.$t = p; chart.draw(); }, PL.motion.easeInOutCubic);
    live.push(chart);
    return chart;
  }

  /** Show/hide whiskers with a short animated fade. */
  function setWhiskers(chart, on) {
    if (!chart) return;
    const from = chart.$w ?? 1, to = on ? 1 : 0;
    PL.motion.tween(380, (p) => { chart.$w = from + (to - from) * p; chart.draw(); });
  }

  /** Residuals vs predicted with a zero line and a "typical miss" band from the backend RMSE. */
  function drawResiduals(canvas, res) {
    const t = PL.theme.tokens();
    const data = res.points.predicted.map((p, i) => ({ x: p, y: res.residuals[i] }));
    const rmse = res.metrics && res.metrics.test ? res.metrics.test.rmse : null;
    const opts = baseOptions(t, "Predicted " + res.target, "Actual − predicted");
    opts.plugins.tooltip = tooltip(t, (i) => ["Predicted   " + full.format(res.points.predicted[i]), "Residual   " + full.format(res.residuals[i])]);
    const bandPlugin = {
      id: "band",
      beforeDatasetsDraw(chart) {
        const { ctx, chartArea: a, scales: { y } } = chart;
        const yz = y.getPixelForValue(0);
        ctx.save();
        if (rmse != null && isFinite(rmse) && rmse > 0) {
          const yt = y.getPixelForValue(rmse), yb = y.getPixelForValue(-rmse);
          ctx.fillStyle = hexA(t.err, 0.07); ctx.fillRect(a.left, yt, a.width, yb - yt);
          ctx.fillStyle = t.ink3; ctx.font = "12px " + t.font; ctx.textAlign = "left";
          ctx.fillText("typical miss (±RMSE)", a.left + 8, yt - 6);
        }
        ctx.strokeStyle = t.ink3; ctx.lineWidth = 1.5; ctx.beginPath(); ctx.moveTo(a.left, yz); ctx.lineTo(a.right, yz); ctx.stroke();
        ctx.restore();
      },
    };
    const chart = new Chart(canvas, {
      type: "scatter",
      data: { datasets: [{ data, pointRadius: data.length > 600 ? 2.4 : 3.4, pointHoverRadius: 4, backgroundColor: hexA(t.pt, 0.55), borderWidth: 0 }] },
      options: opts, plugins: [bandPlugin],
    });
    live.push(chart); return chart;
  }

  /** Histogram of residuals from backend-computed bins. */
  function drawHistogram(canvas, res) {
    const t = PL.theme.tokens();
    const { edges, counts } = res.histogram;
    const mids = counts.map((_, i) => (edges[i] + edges[i + 1]) / 2);
    const opts = baseOptions(t, "Residual (actual − predicted)", "Rows");
    opts.scales.x.ticks.callback = function (v) { return compact.format(mids[v]); };
    opts.scales.x.grid.display = false;
    opts.animation = { duration: PL.motion.reduced() ? 0 : 900, easing: "easeOutCubic" };
    opts.plugins.tooltip = tooltip(t, (i) => [full.format(edges[i]) + " to " + full.format(edges[i + 1]), counts[i] + " rows"]);
    const chart = new Chart(canvas, {
      type: "bar",
      data: { labels: mids, datasets: [{ data: counts, backgroundColor: hexA(t.pt, 0.78), hoverBackgroundColor: t.ink, borderRadius: { topLeft: 3, topRight: 3 }, borderSkipped: "bottom", categoryPercentage: 1, barPercentage: 0.9 }] },
      options: opts,
    });
    live.push(chart); return chart;
  }

  function hexA(color, a) {
    const c = color.trim();
    if (c[0] === "#") {
      const n = parseInt(c.slice(1), 16);
      return `rgba(${(n >> 16) & 255},${(n >> 8) & 255},${n & 255},${a})`;
    }
    return c;
  }

  PL.charts = { drawFit, drawResiduals, drawHistogram, setWhiskers, destroyAll };
})();
