/* ui.js: render functions. Each takes data shaped like an API response and writes DOM.
   They contain NO regression maths; only layout scaling (bar widths, tick positions). */
(function () {
  const PL = (window.PL = window.PL || {});
  const $ = (s, r = document) => r.querySelector(s);
  const $$ = (s, r = document) => Array.from(r.querySelectorAll(s));
  const esc = (s) => String(s).replace(/[&<>"']/g, (c) => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" }[c]));
  const nf = (n, d = 2) => (n == null || !isFinite(n) ? "n/a" : new Intl.NumberFormat("en-US", { maximumFractionDigits: d, minimumFractionDigits: 0 }).format(n));
  const nfx = (n, d) => (n == null || !isFinite(n) ? "n/a" : new Intl.NumberFormat("en-US", { maximumFractionDigits: d, minimumFractionDigits: d }).format(n));
  const clamp01 = (v) => Math.max(0, Math.min(1, v));
  const M = () => PL.motion;

  const rmseDecimals = (v) => {
    if (v == null || !isFinite(v)) return 0;
    const a = Math.abs(v);
    if (a >= 100) return 0;
    if (a >= 10) return 1;
    return 2;
  };

  /* ---------- toast ---------- */
  let toastTimer;
  function toast(msg, kind) {
    const el = $("#toast") || $("#global-alert");
    if (!el) return;
    el.textContent = msg;
    el.className = "toast show" + (kind === "error" || kind === "warning" ? " error" : "");
    clearTimeout(toastTimer);
    toastTimer = setTimeout(() => el.classList.remove("show"), 3600);
  }

  /* ---------- rail: thread of steps ---------- */
  function layoutThread() {
    const thread = $("#thread"); if (!thread) return;
    const steps = $$(".step", thread); if (steps.length < 2) return;
    const center = (s) => s.offsetTop + $(".node", s).offsetTop + $(".node", s).offsetHeight / 2;
    const top = center(steps[0]), bottom = center(steps[steps.length - 1]);
    let lastDone = -1; steps.forEach((s, i) => { if (s.classList.contains("done")) lastDone = i; });
    thread.style.setProperty("--top", top + "px");
    thread.style.setProperty("--len", bottom - top + "px");
    thread.style.setProperty("--h", (lastDone < 0 ? 0 : center(steps[lastDone]) - top) + "px");
  }

  function renderRail(S, page) {
    const done = {
      dataset: !!S.dataset && !!S.selection.target && S.selection.features.length > 0,
      training: !!S.trained,
      analytics: !!S.trained && !!(S.trained.points && S.trained.points.actual && S.trained.points.actual.length > 0),
      prediction: S.predictions.length > 0,
    };
    $$(".step").forEach((el) => {
      const id = el.dataset.page, was = el.classList.contains("done");
      el.classList.toggle("done", !!done[id]);
      if (done[id] && !was && !S._railInit) { el.classList.add("just-done"); setTimeout(() => el.classList.remove("just-done"), 800); }
    });
    $$("[data-page]").forEach((a) => (a.dataset.page === page ? a.setAttribute("aria-current", "page") : a.removeAttribute("aria-current")));
    const r2 = S.trained && S.trained.metrics && S.trained.metrics.test ? S.trained.metrics.test.r2 : null;
    const meta = {
      dataset: S.dataset ? S.dataset.fileName : "Upload a CSV",
      training: S.trained ? S.trained.modelName + (S.trained.features.length > 1 ? " · " + S.trained.features.length + " columns" : "") : "Not fitted yet",
      analytics: S.trained ? (r2 != null ? "R² " + nfx(r2, 2) : "Model loaded") : "Waiting for a fit",
      prediction: S.predictions.length ? S.predictions.length + (S.predictions.length === 1 ? " prediction" : " predictions") : "Try a value",
    };
    $$("[data-meta]").forEach((m) => (m.textContent = meta[m.dataset.meta]));
    const ctxLeft = $("#ctxLeft");
    if (ctxLeft) {
      ctxLeft.innerHTML = S.dataset
        ? `<b>${esc(S.dataset.fileName)}</b><span class="sep">/</span>${nf(S.dataset.rows, 0)} rows`
        : "No dataset yet";
    }
    const chip = $("#ctxChip");
    if (chip) chip.classList.toggle("on", !!S.trained);
    const chipText = $("#ctxChipText");
    if (chipText) chipText.textContent = S.trained ? S.trained.modelName : "No model";
    S._railInit = true;
    layoutThread();
  }

  /* ---------- hero (empty state) ---------- */
  function buildHero() {
    const svg = $("#heroSvg"); if (!svg || svg.dataset.built) return; svg.dataset.built = "1";
    const NS = "http://www.w3.org/2000/svg", mk = (n, a) => { const e = document.createElementNS(NS, n); for (const k in a) e.setAttribute(k, a[k]); return e; };
    const x0 = 40, y0 = 350, x1 = 500, y1 = 70;
    const jitter = [-34, 22, -10, 38, -26, 14, -40, 30, 8, -18, 36, -30, 20, -8, 28, -36, 12, -22];
    const line = mk("line", { class: "h-line", x1: x0, y1: y0, x2: x1, y2: y1, pathLength: 1 });
    svg.appendChild(line);
    jitter.forEach((j, i) => {
      const t = (i + 0.6) / jitter.length, x = x0 + (x1 - x0) * t, ly = y0 + (y1 - y0) * t, y = ly + j;
      const w = mk("line", { class: "h-whisker", x1: x, y1: ly, x2: x, y2: y, pathLength: 1 }); w.style.setProperty("--i", i); svg.appendChild(w);
      const c = mk("circle", { class: "h-dot", cx: x, cy: y, r: 5.5 }); c.style.setProperty("--i", i); svg.appendChild(c);
    });
    svg.classList.add("play");
  }

  /* ---------- overview ---------- */
  const LEDGER = [
    { k: "mae", name: "MAE", gloss: "Average miss, in the units of the target.", c: "var(--err)" },
    { k: "mse", name: "MSE", gloss: "Average squared miss. Punishes big misses.", c: "var(--err)" },
    { k: "rmse", name: "RMSE", gloss: "Typical miss, in the units of the target.", c: "var(--err)" },
    { k: "r2", name: "R²", gloss: "Share of the variation the model explains.", c: "var(--fit)" },
  ];

  function renderOverview(S, fresh) {
    const has = !!S.trained;
    $("#ov-empty").hidden = has || !!S.dataset;
    $("#ov-dataset-only").hidden = has || !S.dataset;
    $("#ov-results").hidden = !has;
    if (!S.dataset && !has) { buildHero(); return; }
    if (S.dataset && !has) {
      $("#ovDsLine").textContent = `${S.dataset.fileName} is loaded: ${nf(S.dataset.rows, 0)} rows, ${S.dataset.cols} columns.`;
      return;
    }
    const r = S.trained;
    const t = (r.metrics && r.metrics.test) || {};
    const tr = (r.metrics && r.metrics.train) || {};
    const splitFact = (r.trainRows != null && r.testRows != null)
      ? `<li>Trained on <b>${nf(r.trainRows, 0)}</b>, tested on <b>${nf(r.testRows, 0)}</b></li>`
      : "";
    const gapsFact = (r.rowsFilledMean || r.rowsDroppedMissingTarget)
      ? `<li><b>${nf(r.rowsFilledMean || 0, 0)}</b> gaps filled, <b>${nf(r.rowsDroppedMissingTarget || 0, 0)}</b> rows dropped</li>`
      : "";
    $("#ovFacts").innerHTML = [
      `<li>Dataset <b>${esc(r.fileName || "Saved model")}</b></li>`,
      `<li>Model <b>${esc(r.modelName)}</b></li>`,
      `<li>Predicting <b>${esc(r.target)}</b></li>`,
      `<li>From <b>${r.features.length}</b> ${r.features.length === 1 ? "column" : "columns"}</li>`,
      splitFact,
      gapsFact,
    ].join("");

    const dpRmse = rmseDecimals(t.rmse);
    const r2txt = t.r2 == null
      ? `<span>R² is undefined because ${esc(r.target)} never changes</span>`
      : `explains <span class="n f" id="roR2"></span> of the variation in ${esc(r.target)}`;
    const rowScope = r.testRows != null ? `On the ${nf(r.testRows, 0)} rows it never saw` : "On the saved test split";
    $("#readout").innerHTML = `${rowScope}, the model is typically off by <span class="n e" id="roRmse"></span> and ${r2txt}.`;
    const rm = $("#roRmse"), r2 = $("#roR2");
    if (fresh) {
      M().countUp(rm, t.rmse, { decimals: dpRmse, ms: 1100 });
      if (r2) M().countUp(r2, t.r2 * 100, { decimals: 0, ms: 1100, suffix: "%" });
    } else {
      rm.textContent = nf(t.rmse, dpRmse);
      if (r2) r2.textContent = nf(t.r2 * 100, 0) + "%";
    }

    const warn = $("#weakFit");
    if (t.r2 == null) {
      warn.hidden = false;
      warn.textContent = `R² is undefined for ${r.target}. Try a different target column.`;
    } else if (t.r2 < 0.1) {
      warn.hidden = false;
      warn.textContent = r.features.length === 1
        ? `This column barely predicts ${r.target} (R² ${nfx(t.r2, 2)}). A flat line is the right answer here. Try a different column.`
        : `These columns barely predict ${r.target} (R² ${nfx(t.r2, 2)}). A flat fit is the right answer here. Try different columns.`;
    } else {
      warn.hidden = true;
    }

    const rows = LEDGER.map((L, i) => {
      const a = t[L.k], b = tr[L.k];
      let w, tick = null;
      if (L.k === "r2") {
        w = clamp01(a ?? 0);
        if (b != null) tick = clamp01(b);
      } else {
        const mx = Math.max(a ?? 0, b ?? 0) || 1;
        w = a == null ? 0 : a / mx;
        if (b != null) tick = b / mx;
      }
      const dp = L.k === "r2" ? 3 : L.k === "mse" ? 0 : (a != null && Math.abs(a) < 10 ? 2 : 1);
      const tickHtml = tick != null ? `<i class="tick" style="--w:${tick}"></i>` : "";
      return `<tr><td class="name">${L.name}</td><td class="gloss">${L.gloss}</td>
        <td class="scale"><div class="track" style="--w:${w}"><i class="fill" style="--c:${L.c};--d:${i * 90}ms"></i>${tickHtml}</div></td>
        <td class="val r num">${a == null ? "n/a" : nfx(a, dp)}</td><td class="tr r num">${b == null ? "n/a" : nfx(b, dp)}</td></tr>`;
    }).join("");
    $("#ledger").innerHTML = `<thead><tr><th>Metric</th><th class="gl">What it means</th><th>Test (solid) against train (tick)</th><th class="r">Test</th><th class="r">Train</th></tr></thead><tbody>${rows}</tbody>`;
    renderCoefs(r, $("#coefsOverview"), fresh);
    if (fresh) M().reveal($("#ov-results"));
    else $$("#ov-results .fill, #ov-results .tick, #ov-results .bar").forEach((n) => n.classList.add("in"));
  }

  /* ---------- coefficients (diverging bars from a zero line) ---------- */
  function renderCoefs(r, host, fresh) {
    const list = (r.coefficients || []).slice().sort((a, b) => Math.abs(b.standardized || 0) - Math.abs(a.standardized || 0));
    const mx = Math.max(...list.map((c) => Math.abs(c.standardized || 0))) || 1;
    const rows = list.map((c, i) => {
      const stdVal = c.standardized || 0;
      const half = (Math.abs(stdVal) / mx) * 50, pos = stdVal >= 0;
      return `<div class="coef"><span class="cn">${esc(c.name)}</span>
        <div class="zero" title="Standardized weight ${nfx(stdVal, 3)}"><i class="bar ${pos ? "pos" : "neg"}" style="width:${half}%;--d:${i * 70}ms"></i></div>
        <span class="cv num">${nf(c.value, 4)}</span></div>`;
    }).join("");
    host.innerHTML = rows + `<div class="coef intercept"><span class="cn">Intercept</span><span></span><span class="cv num">${nf(r.intercept, 2)}</span></div>`;
    if (!fresh) $$(".bar", host).forEach((n) => n.classList.add("in"));
  }

  /* ---------- dataset ---------- */
  function renderDataset(S, onChange) {
    const ds = S.dataset, has = !!ds;
    $("#ds-empty").hidden = has; $("#ds-body").hidden = !has;
    if (!has) return;
    $("#fileline").innerHTML = `<b>${esc(ds.fileName)}</b><span>${nf(ds.rows, 0)} rows by ${ds.cols} columns</span><span>${ds.delimiter === "," ? "Comma" : ds.delimiter === ";" ? "Semicolon" : "Tab"} separated</span>`;
    const body = ds.columns.map((c) => {
      const numeric = c.type === "numeric";
      const reason = c.type === "text" ? "Text. Can't be used." : c.type === "constant" ? "Every value is the same." : c.type === "empty" ? "Column is empty." : "";
      const isT = S.selection.target === c.name, isF = S.selection.features.includes(c.name);
      const pctMiss = ds.rows > 0 ? c.missing / ds.rows : 0;
      const mean01 = numeric && c.max !== c.min ? clamp01((c.mean - c.min) / (c.max - c.min)) : 0.5;
      return `<tr class="${numeric ? "" : "disabled"}">
        <td><span class="cname">${esc(c.name)}</span>${reason ? `<span class="cwhy">${reason}</span>` : ""}</td>
        <td class="ctype hide-s">${c.type === "numeric" ? "Number" : c.type === "text" ? "Text" : c.type}</td>
        <td class="hide-s">${c.missing ? `<span class="miss"><span class="mb" style="--p:${pctMiss}"><i></i></span>${nf(c.missing, 0)}</span>` : `<span class="muted">none</span>`}</td>
        <td>${numeric ? `<div class="range"><span class="num">${nf(c.min, 2)}</span><span class="rt"><i style="--m:${mean01}" title="Mean ${nf(c.mean, 2)}"></i></span><span class="num">${nf(c.max, 2)}</span></div>` : `<span class="muted">n/a</span>`}</td>
        <td class="pickcell"><input class="pick radio" type="radio" name="target" value="${esc(c.name)}" aria-label="Predict ${esc(c.name)}" ${numeric ? "" : "disabled"} ${isT ? "checked" : ""}></td>
        <td class="pickcell"><input class="pick box" type="checkbox" value="${esc(c.name)}" aria-label="Use ${esc(c.name)} as input" ${numeric && !isT ? "" : "disabled"} ${isF ? "checked" : ""}></td></tr>`;
    }).join("");
    $("#cols").innerHTML = `<thead><tr><th>Column</th><th class="hide-s">Type</th><th class="hide-s">Missing</th><th>Range, with the mean marked</th><th class="pickcell">Predict</th><th class="pickcell">Use</th></tr></thead><tbody>${body}</tbody>`;
    $$("#cols input[type=radio]").forEach((i) => i.addEventListener("change", () => onChange({ target: i.value })));
    $$("#cols input[type=checkbox]").forEach((i) => i.addEventListener("change", () => onChange({ toggle: i.value, on: i.checked })));
    const header = ds.header || ds.columns.map((c) => c.name);
    $("#pv").innerHTML = `<thead><tr>${header.map((h) => `<th>${esc(h)}</th>`).join("")}</tr></thead><tbody>${(ds.preview || []).map((row) => `<tr>${row.map((v) => `<td>${esc(typeof v === "number" ? nf(v, 2) : v)}</td>`).join("")}</tr>`).join("")}</tbody>`;
    const n = S.selection.features.length;
    $("#selSummary").textContent = S.selection.target
      ? `Predicting ${S.selection.target} from ${n} ${n === 1 ? "column" : "columns"}.`
      : "Pick one column to predict.";
    $("#toTraining").disabled = !S.selection.target || n < 1;
  }

  /* ---------- training form (written as sentences) ---------- */
  function renderTraining(S) {
    const f = S.selection.features, multi = S.form.algo === "multiple";
    const optsF = f.map((n) => `<option ${n === S.form.feature ? "selected" : ""}>${esc(n)}</option>`).join("");
    $("#trainForm").innerHTML = `
      <p class="sentence">Fit a
        <select class="slot" id="fAlgo" aria-label="Model"><option value="simple" ${!multi ? "selected" : ""}>simple linear</option><option value="multiple" ${multi ? "selected" : ""}>multiple linear</option></select>
        model that predicts <b>${esc(S.selection.target || "…")}</b>
        ${multi ? `from all ${f.length} chosen ${f.length === 1 ? "column" : "columns"}.` : `from <select class="slot" id="fFeature" aria-label="Column to use">${optsF}</select>.`}</p>
      <p class="sentence">Keep <input class="slot" id="fTest" type="number" min="10" max="50" step="5" value="${S.form.test}" aria-label="Test percent"> % of the rows aside for testing, shuffled with seed <input class="slot wide" id="fSeed" type="number" min="1" value="${S.form.seed}" aria-label="Seed">.</p>
      <p class="sentence">Fill missing values with <select class="slot" id="fMiss" aria-label="Missing value policy"><option value="mean" ${S.form.miss === "mean" ? "selected" : ""}>the column average</option><option value="drop" ${S.form.miss === "drop" ? "selected" : ""}>nothing, and drop those rows</option></select>.</p>
      <div class="row"><button class="btn" id="fitBtn" type="button">Fit model<i class="bar"></i></button><span class="status" id="fitStatus" role="status"></span></div>
      <p class="help">${multi ? "Multiple linear regression uses every chosen column at once." : "Simple linear regression uses one column and draws a straight line through the data."}</p>`;
    $("#fAlgo").addEventListener("change", (e) => { S.form.algo = e.target.value; renderTraining(S); if (S._wireFit) S._wireFit(); });
    const ff = $("#fFeature"); if (ff) ff.addEventListener("change", (e) => (S.form.feature = e.target.value));
    $("#fTest").addEventListener("change", (e) => (S.form.test = +e.target.value));
    $("#fSeed").addEventListener("change", (e) => (S.form.seed = +e.target.value));
    $("#fMiss").addEventListener("change", (e) => (S.form.miss = e.target.value));
  }

  /* ---------- analytics ---------- */
  function renderAnalytics(S, fresh) {
    const r = S.trained;
    const has = !!(r && r.points && r.points.actual && r.points.actual.length > 0);
    $("#an-empty").hidden = has; $("#an-body").hidden = !has;
    if (PL.charts) PL.charts.destroyAll();
    if (!has) return;
    const simple = r.model === "simple" && r.line && r.line.x && r.line.x.length > 0;
    $("#anLede").textContent = simple
      ? `Each dot is a row the model never saw. The teal line is what it predicts. Each coral hairline is the miss for one row.`
      : `Each dot is a row the model never saw: actual ${r.target} across, predicted up. Dots on the dashed diagonal are perfect. Coral hairlines run to the diagonal, and longer means a bigger miss.`;
    $("#keyFit").innerHTML = `<span class="sw line" style="${simple ? "" : "background:var(--ink-3)"}"></span>${simple ? "Fitted line" : "Perfect prediction"}`;
    const chart = PL.charts.drawFit($("#cvFit"), r);
    S._fitChart = chart;
    $("#keyErr").setAttribute("aria-pressed", "true");
    $("#cvFitNote").textContent = r.pointsShown < r.testRows
      ? `Showing ${nf(r.pointsShown, 0)} of ${nf(r.testRows, 0)} test rows. Metrics use all of them.`
      : `Showing all ${nf(r.pointsShown, 0)} test rows.`;
    PL.charts.drawResiduals($("#cvRes"), r);
    PL.charts.drawHistogram($("#cvHist"), r);
    renderCoefs(r, $("#coefsAnalytics"), fresh);
    if (fresh) M().reveal($("#an-body"), ".bar");
  }

  /* ---------- prediction ---------- */
  function renderPrediction(S) {
    const has = !!S.trained;
    $("#pr-empty").hidden = has; $("#pr-body").hidden = !has;
    if (!has) return;
    const r = S.trained;
    const byName = S.dataset && S.dataset.columns
      ? Object.fromEntries(S.dataset.columns.map((c) => [c.name, c]))
      : {};
    $("#fields").innerHTML = r.features.map((n, i) => `<div class="field"><label for="pf${i}">${esc(n)}</label>
      <input id="pf${i}" data-name="${esc(n)}" inputmode="decimal" autocomplete="off" placeholder="${byName[n] && byName[n].mean != null ? nf(byName[n].mean, 2) : ""}"><div class="e"></div></div>`).join("");
    $("#prTarget").textContent = r.target;
    const tcol = byName[r.target];
    $("#railLo").textContent = tcol && tcol.min != null ? nf(tcol.min, 0) : "";
    $("#railHi").textContent = tcol && tcol.max != null ? nf(tcol.max, 0) : "";
    const big = $("#answerBig");
    if (big && S._lastAnswer == null) { big.textContent = "0"; big.classList.add("empty"); }
    const rl = $("#rangeLine");
    if (rl && S._lastAnswer == null) rl.hidden = true;
    renderPredHistory(S);
  }

  function renderPredHistory(S) {
    const h = $("#prHist"); const list = S.predictions.slice().reverse();
    h.innerHTML = list.length
      ? `<thead><tr><th>Inputs</th><th>Prediction</th></tr></thead><tbody>${list.map((p) => `<tr><td>${esc(p.inputs)}</td><td class="num"><b>${nf(p.value, 2)}</b></td></tr>`).join("")}</tbody>`
      : "";
  }

  function showAnswer(S, value, rmse) {
    const big = $("#answerBig"); big.classList.remove("empty");
    const dp = rmseDecimals(value);
    M().countUp(big, value, { decimals: dp, ms: 700, from: S._lastAnswer ?? value * 0.9 }); S._lastAnswer = value;
    const col = S.dataset && S.dataset.columns ? S.dataset.columns.find((c) => c.name === S.trained.target) : null;
    const rl = $("#rangeLine");
    if (rmse != null && isFinite(rmse)) {
      const loVal = (col && col.min != null) ? Math.min(col.min, value - rmse) : value - rmse * 2;
      const hiVal = (col && col.max != null) ? Math.max(col.max, value + rmse) : value + rmse * 2;
      if (hiVal > loVal) {
        const pos = (v) => clamp01((v - loVal) / (hiVal - loVal));
        $("#railLo").textContent = nf(loVal, rmseDecimals(loVal));
        $("#railHi").textContent = nf(hiVal, rmseDecimals(hiVal));
        rl.style.setProperty("--x", pos(value) * 100 + "%");
        rl.style.setProperty("--l", pos(value - rmse) * 100 + "%");
        rl.style.setProperty("--w", (pos(value + rmse) - pos(value - rmse)) * 100 + "%");
        $("#rangeCap").textContent = `typical miss ±${nf(rmse, rmseDecimals(rmse))}`;
        rl.hidden = false;
        return;
      }
    }
    if (rl) rl.hidden = true;
  }

  /* ---------- compare ---------- */
  function renderCompare(S, cmp) {
    const hasDs = !!(S.selection && S.selection.target && S.selection.features && S.selection.features.length > 0);
    const has = !!cmp;
    const noDs = $("#compare-no-dataset");
    if (noDs) noDs.hidden = hasDs;
    $("#cp-empty").hidden = !hasDs;
    $("#cp-body").hidden = !hasDs || !has;
    if (!hasDs || !has) return;
    const [a, b] = cmp.models, w = cmp.winner;
    const nameOf = (m) => (m.model === "multiple" ? "Multiple linear" : "Simple linear");
    const winnerObj = cmp.models.find((m) => m.model === w.model);
    const metricLabel = w.metric === "r2" ? "R²" : w.metric.toUpperCase();
    const marginText = w.metric === "r2"
      ? `by ${nfx(w.margin, 3)}`
      : `with ${nf(w.margin, rmseDecimals(w.margin))} less error on ${nf(cmp.testRows, 0)} test rows`;
    $("#verdict").innerHTML = `<b>${nameOf(winnerObj)}</b> wins on ${metricLabel}, ${marginText}.`;
    const rows = LEDGER.map((L, i) => {
      const va = a.metrics[L.k], vb = b.metrics[L.k];
      const better = (va == null || vb == null) ? -1 : (L.k === "r2" ? (va >= vb ? 0 : 1) : (va <= vb ? 0 : 1));
      const wd = (v) => (v == null ? 0 : (L.k === "r2" ? clamp01(v) : v / (Math.max(va ?? 0, vb ?? 0) || 1)));
      const dp = L.k === "r2" ? 3 : L.k === "mse" ? 0 : (va != null && Math.abs(va) < 10 ? 2 : 1);
      const cell = (v, k) => `<div class="c"><div class="v"><span class="num">${nfx(v, dp)}</span>${better === k ? `<i class="w" title="Better"></i>` : ""}</div><div class="track" style="--w:${wd(v)}"><i class="fill" style="--c:${L.c};--d:${i * 90}ms"></i></div></div>`;
      return `<div class="m">${L.name}</div>${cell(va, 0)}${cell(vb, 1)}`;
    }).join("");
    $("#duel").innerHTML = `<div></div><div class="h">${nameOf(a)}<small>${esc(a.features.join(", "))}</small></div><div class="h">${nameOf(b)}<small>${b.features.length} columns</small></div>${rows}`;
    M().reveal($("#cp-body"), ".fill");
  }

  /* ---------- models ---------- */
  function renderModels(S, onLoad) {
    const list = S.saved || [];
    $("#models").innerHTML = list.length
      ? `<thead><tr><th>Name</th><th></th></tr></thead><tbody>${list.map((name) => `<tr><td>${esc(name)}</td><td><button class="link-btn btn-load-model" data-name="${esc(name)}" data-load="${esc(name)}">Load</button></td></tr>`).join("")}</tbody>`
      : `<tbody><tr><td class="muted" style="font-weight:450;font-size:.95rem">No saved models yet. Fit a model, then name and save it.</td></tr></tbody>`;
    $$("[data-load]").forEach((b) => b.addEventListener("click", () => onLoad(b.dataset.load)));
    $("#saveBtn").disabled = !S.trained;
  }

  PL.ui = { $, $$, esc, nf, toast, renderRail, layoutThread, renderOverview, renderDataset, renderTraining, renderAnalytics, renderPrediction, renderPredHistory, showAnswer, renderCompare, renderModels, buildHero };
})();
