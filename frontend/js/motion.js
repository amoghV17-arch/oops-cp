/* motion.js: the only places the UI moves on its own.
   Rule: motion shows that something changed (new result, step finished, mode toggled).
   Nothing animates just because it scrolled into view. */
(function () {
  const PL = (window.PL = window.PL || {});

  const reduced = () => window.matchMedia("(prefers-reduced-motion: reduce)").matches;
  const easeOutCubic = (t) => 1 - Math.pow(1 - t, 3);
  const easeInOutCubic = (t) => (t < 0.5 ? 4 * t * t * t : 1 - Math.pow(-2 * t + 2, 3) / 2);

  /** Run fn(progress 0..1) every frame for `ms`. Returns a cancel function. */
  function tween(ms, fn, ease = easeOutCubic) {
    if (reduced() || ms <= 0) { fn(1); return () => {}; }
    let raf = 0, start = 0, dead = false;
    const step = (now) => {
      if (dead) return;
      if (!start) start = now;
      const t = Math.min(1, (now - start) / ms);
      fn(ease(t));
      if (t < 1) raf = requestAnimationFrame(step);
    };
    raf = requestAnimationFrame(step);
    return () => { dead = true; cancelAnimationFrame(raf); };
  }

  /** Count a number up from 0 (or `from`) to `to`. Keeps the final text exact. */
  function countUp(el, to, opts = {}) {
    const { decimals = 0, ms = 900, from = 0, prefix = "", suffix = "" } = opts;
    const fmt = (v) =>
      prefix + new Intl.NumberFormat("en-US", { minimumFractionDigits: decimals, maximumFractionDigits: decimals }).format(v) + suffix;
    if (!isFinite(to)) { el.textContent = "n/a"; return; }
    if (el._cancel) el._cancel();
    el._cancel = tween(ms, (p) => { el.textContent = fmt(from + (to - from) * p); });
  }

  /** Reveal bars that use the .in class (CSS transitions do the work). */
  function reveal(root, selector = ".fill, .tick, .bar") {
    requestAnimationFrame(() => requestAnimationFrame(() => {
      root.querySelectorAll(selector).forEach((n) => n.classList.add("in"));
    }));
  }

  PL.motion = { reduced, tween, countUp, reveal, easeOutCubic, easeInOutCubic };
})();
