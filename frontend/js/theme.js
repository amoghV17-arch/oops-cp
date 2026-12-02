/* theme.js: light/dark toggle + a helper that lets canvas charts read the CSS tokens,
   so there is exactly one source of truth for color (css/style.css). */
(function () {
  const PL = (window.PL = window.PL || {});
  const KEY = "pl-theme";

  function current() { return document.documentElement.dataset.theme === "dark" ? "dark" : "light"; }

  function set(theme) {
    document.documentElement.dataset.theme = theme;
    try { localStorage.setItem(KEY, theme); } catch (e) { /* storage can be blocked, that is fine */ }
    document.dispatchEvent(new CustomEvent("themechange", { detail: theme }));
  }

  function toggle() { set(current() === "dark" ? "light" : "dark"); }

  /** Read the tokens charts need. Call again after a themechange. */
  function tokens() {
    const css = getComputedStyle(document.documentElement);
    const g = (n) => css.getPropertyValue(n).trim();
    return {
      paper: g("--paper"), ink: g("--ink"), ink2: g("--ink-2"), ink3: g("--ink-3"),
      line: g("--line"), line2: g("--line-2"), fit: g("--fit"), err: g("--err"), pt: g("--pt"),
      font: g("--font"),
    };
  }

  PL.theme = { current, set, toggle, tokens };
})();
