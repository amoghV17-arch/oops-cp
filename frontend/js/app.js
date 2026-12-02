// PredictLib Main Application Orchestrator
import { getHealth } from './api.js';
import { initDatasetModule, uploadCsvContent, renderDatasetView } from './dataset.js';
import { initTrainingModule, updateTrainingSelection, renderTrainingView } from './training.js';
import {
  renderScatterChart,
  renderRegressionLineChart,
  renderResidualsChart,
  renderHistogramChart,
  renderCoefficientsBarChart
} from './charts.js';
import { initPredictionModule, updatePredictionModel } from './prediction.js';
import { initCompareModule, updateCompareSelection } from './compare.js';
import { initModelsModule, refreshModelsList } from './models.js';

let latestTrainResult = null;
let currentSelectionData = null;

export const S = {
  dataset: null,
  selection: { target: null, features: [] },
  form: { algo: 'multiple', feature: null, test: 20, seed: 42, miss: 'drop' },
  trained: null,
  compare: null,
  predictions: [],
  saved: [],
  _lastAnswer: null,
  _railInit: false,
  _fresh: false,
};

const PAGES = ['overview', 'dataset', 'training', 'analytics', 'prediction', 'compare', 'models'];
let activePage = 'overview';

// Wire theme button to PL.theme.toggle
function initTheme() {
  const toggleBtn = document.getElementById('themeBtn');
  if (toggleBtn && window.PL && window.PL.theme) {
    toggleBtn.addEventListener('click', window.PL.theme.toggle);
  }
}

function layoutThread() {
  const thread = document.getElementById('thread');
  if (!thread) return;
  const steps = Array.from(thread.querySelectorAll('.step'));
  if (steps.length < 2) return;
  const center = (s) => {
    const node = s.querySelector('.node');
    return s.offsetTop + node.offsetTop + node.offsetHeight / 2;
  };
  const top = center(steps[0]);
  const bottom = center(steps[steps.length - 1]);
  let lastDone = -1;
  steps.forEach((s, i) => {
    if (s.classList.contains('done')) lastDone = i;
  });
  thread.style.setProperty('--top', top + 'px');
  thread.style.setProperty('--len', (bottom - top) + 'px');
  thread.style.setProperty('--h', (lastDone < 0 ? 0 : center(steps[lastDone]) - top) + 'px');
}

export function navigateTo(targetView) {
  if (!PAGES.includes(targetView)) targetView = 'overview';
  activePage = targetView;

  const navLinks = document.querySelectorAll('.nav-link');
  const sections = document.querySelectorAll('.view-section');

  navLinks.forEach((l) => {
    const isMatch = l.getAttribute('data-view') === targetView;
    l.classList.toggle('active', isMatch);
    if (isMatch) l.setAttribute('aria-current', 'page');
    else l.removeAttribute('aria-current');
  });

  sections.forEach((sec) => {
    const isMatch = sec.id === `view-${targetView}`;
    sec.classList.toggle('active', isMatch);
    sec.hidden = !isMatch;
    if (isMatch) {
      sec.style.animation = 'none';
      void sec.offsetWidth;
      sec.style.animation = '';
    }
  });

  if (targetView === 'overview' && window.PL && window.PL.ui) {
    const fresh = S._fresh;
    window.PL.ui.renderOverview(S, fresh);
    S._fresh = false;
  }
  if (targetView === 'dataset') {
    renderDatasetView();
  }
  if (targetView === 'training') {
    renderTrainingView();
  }
  if (targetView === 'analytics' && latestTrainResult) {
    renderAnalyticsCharts(latestTrainResult);
  }
  if (window.PL && window.PL.ui) {
    window.PL.ui.renderRail(S, activePage);
  } else {
    layoutThread();
  }
  window.scrollTo({ top: 0 });
}

// Navigation between views (supports clicks and URL hashes)
function initNavigation() {
  const navLinks = document.querySelectorAll('.nav-link, .brand');

  navLinks.forEach((link) => {
    link.addEventListener('click', (e) => {
      e.preventDefault();
      const targetView = link.getAttribute('data-view') || 'overview';
      if (location.hash !== `#${targetView}`) {
        location.hash = `#${targetView}`;
      } else {
        navigateTo(targetView);
      }
    });
  });

  window.addEventListener('hashchange', () => {
    const hashPage = (location.hash || '#overview').slice(1);
    navigateTo(hashPage);
  });

  window.addEventListener('resize', layoutThread);
  if (document.fonts && document.fonts.ready) {
    document.fonts.ready.then(layoutThread);
  }

  const initial = (location.hash || '#overview').slice(1);
  navigateTo(initial);
}

function updateOverview(result, fresh = false) {
  S.trained = result;
  if (fresh) S._fresh = true;
  if (window.PL && window.PL.ui) {
    if (activePage === 'overview') {
      window.PL.ui.renderOverview(S, fresh);
      S._fresh = false;
    }
    window.PL.ui.renderRail(S, activePage);
  }
}

function renderAnalyticsCharts(result) {
  const emptyBox = document.getElementById('analytics-empty');
  const contentBox = document.getElementById('analytics-content');

  if (!result || !result.points || !result.points.actual || result.points.actual.length === 0) {
    if (emptyBox) emptyBox.style.display = 'block';
    if (contentBox) contentBox.style.display = 'none';
    return;
  }

  if (emptyBox) emptyBox.style.display = 'none';
  if (contentBox) contentBox.style.display = 'block';

  // 1. Actual vs Predicted
  renderScatterChart('chart-actual-vs-predicted', 'Actual vs. Predicted Target Values', result.points, 'Actual Test Values', 'Predicted Values');

  // Subtext for sampling cap
  const subtext = document.getElementById('chart-subtext-pts');
  if (subtext) {
    if (result.pointsShown < result.testRows) {
      subtext.textContent = `Note: Displaying ${result.pointsShown} evenly sampled points out of ${result.testRows} test points for performance.`;
    } else {
      subtext.textContent = `Showing all ${result.testRows} test points.`;
    }
  }

  // 2. Simple Linear Regression Line (only if simple model)
  const cardSimple = document.getElementById('card-simple-line');
  if (result.model === 'simple' && result.line && result.line.x && result.line.x.length > 0) {
    if (cardSimple) cardSimple.style.display = 'block';
    renderRegressionLineChart('chart-regression-line', result.line, result.points, result.features[0], result.target);
  } else {
    if (cardSimple) cardSimple.style.display = 'none';
  }

  // 3. Residuals plot
  if (result.residuals && result.points && result.points.predicted) {
    renderResidualsChart('chart-residuals', result.points.predicted, result.residuals);
  }

  // 4. Histogram
  if (result.histogram && result.histogram.counts) {
    renderHistogramChart('chart-histogram', result.histogram);
  }

  // 5. Standardized Coefficients (Multiple model only)
  const cardCoefBar = document.getElementById('card-coef-bar');
  if (result.model === 'multiple' && result.coefficients && result.coefficients.length > 0) {
    if (cardCoefBar) cardCoefBar.style.display = 'block';
    renderCoefficientsBarChart('chart-coefficients', result.coefficients);
  } else {
    if (cardCoefBar) cardCoefBar.style.display = 'none';
  }
}

// Main Bootstrapping
window.addEventListener('DOMContentLoaded', async () => {
  initTheme();
  initNavigation();

  initDatasetModule(
    (selection) => {
      currentSelectionData = selection;
      S.selection = { target: selection.target, features: selection.features || [] };
      updateTrainingSelection(selection);
      updateCompareSelection(selection);
      if (window.PL && window.PL.ui) window.PL.ui.renderRail(S, activePage);
    },
    (dataset) => {
      S.dataset = dataset;
      S.selection = { target: null, features: [] };
      S.trained = null;
      S.compare = null;
      S.predictions = [];
      S._lastAnswer = null;
      latestTrainResult = null;
      if (window.PL && window.PL.ui) {
        if (activePage === 'overview') window.PL.ui.renderOverview(S, false);
        window.PL.ui.renderRail(S, activePage);
      }
    },
    S
  );

  // Global choose CSV, sample data, and drag-and-drop triggers for Overview & Dataset
  document.addEventListener('click', async (e) => {
    const act = e.target.closest('[data-act]');
    if (act) {
      if (act.dataset.act === 'choose') {
        const fi = document.getElementById('file-input');
        if (fi) fi.click();
      } else if (act.dataset.act === 'sample') {
        try {
          const resp = await fetch('sample_housing.csv');
          if (!resp.ok) throw new Error('Could not load sample housing CSV');
          const csvText = await resp.text();
          const data = await uploadCsvContent('california_housing.csv', csvText);
          if (data) location.hash = '#dataset';
        } catch (err) {
          if (window.PL && window.PL.ui) window.PL.ui.toast(err.message, 'error');
        }
      }
      return;
    }
    const navTrigger = e.target.closest('a[data-view]');
    if (navTrigger && !navTrigger.classList.contains('nav-link') && !navTrigger.classList.contains('brand')) {
      e.preventDefault();
      location.hash = `#${navTrigger.getAttribute('data-view')}`;
    }
  });

  ['dragenter', 'dragover'].forEach((t) => {
    window.addEventListener(t, (e) => {
      e.preventDefault();
      document.body.classList.add('drag-over');
    });
  });
  ['dragleave', 'drop'].forEach((t) => {
    window.addEventListener(t, async (e) => {
      e.preventDefault();
      if (t === 'drop' || e.target === document.documentElement) {
        document.body.classList.remove('drag-over');
      }
      if (t === 'drop' && e.dataTransfer && e.dataTransfer.files && e.dataTransfer.files.length > 0) {
        const file = e.dataTransfer.files[0];
        const reader = new FileReader();
        reader.onload = async (ev) => {
          const data = await uploadCsvContent(file.name, ev.target.result);
          if (data) location.hash = '#dataset';
        };
        reader.readAsText(file);
      }
    });
  });

  initTrainingModule((result) => {
    latestTrainResult = result;
    updateOverview(result, true);

    // Compute feature mean defaults for prediction inputs if available
    const defaultVals = {};
    if (currentSelectionData && currentSelectionData.columns) {
      currentSelectionData.columns.forEach((c) => {
        if (c.mean !== null) defaultVals[c.name] = Number(c.mean).toFixed(2);
      });
    }

    updatePredictionModel(result.features, result.target, defaultVals);
  }, S);

  initPredictionModule();
  initCompareModule();

  initModelsModule((loadedData) => {
    // When a model is loaded from disk, enable prediction and update overview
    const mockResult = {
      model: loadedData.model,
      modelName: loadedData.model === 'simple' ? 'SimpleLinearRegressor' : 'MultipleLinearRegressor',
      fileName: 'Saved model',
      target: loadedData.target,
      features: loadedData.features,
      rowsUsed: null,
      rowsDroppedMissingTarget: 0,
      rowsFilledMean: 0,
      trainRows: null,
      testRows: null,
      intercept: loadedData.intercept,
      coefficients: loadedData.features.map((f, i) => ({
        name: f,
        value: loadedData.coefficients[i] ? loadedData.coefficients[i].value : 0,
        standardized: 0
      })),
      metrics: {
        test: loadedData.savedMetrics,
        train: { mae: null, mse: null, rmse: null, r2: null }
      },
      points: { actual: [], predicted: [], x: [] },
      residuals: [],
      histogram: { edges: [], counts: [] },
      pointsShown: 0,
      notes: []
    };

    latestTrainResult = mockResult;
    updateOverview(mockResult, true);
    updatePredictionModel(loadedData.features, loadedData.target);
  });

  // Initial health check
  try {
    await getHealth();
  } catch (e) {
    // Server might not be running yet
  }
});
