// PredictLib Main Application Orchestrator
import { getHealth } from './api.js';
import { initDatasetModule } from './dataset.js';
import { initTrainingModule, updateTrainingSelection } from './training.js';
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

// Initialize theme from localStorage with try/catch
function initTheme() {
  const toggleBtn = document.getElementById('theme-toggle-btn');
  let currentTheme = 'light';
  try {
    const saved = localStorage.getItem('predictlib_theme');
    if (saved === 'dark' || saved === 'light') {
      currentTheme = saved;
    }
  } catch (e) {
    // LocalStorage might be disabled
  }

  document.documentElement.setAttribute('data-theme', currentTheme);
  if (toggleBtn) {
    toggleBtn.textContent = currentTheme === 'dark' ? '☀️ Light' : '🌙 Dark';
    toggleBtn.addEventListener('click', () => {
      const active = document.documentElement.getAttribute('data-theme');
      const next = (active === 'dark') ? 'light' : 'dark';
      document.documentElement.setAttribute('data-theme', next);
      toggleBtn.textContent = next === 'dark' ? '☀️ Light' : '🌙 Dark';
      try {
        localStorage.setItem('predictlib_theme', next);
      } catch (e) {}
    });
  }
}

// Navigation between views
function initNavigation() {
  const navLinks = document.querySelectorAll('.nav-link');
  const sections = document.querySelectorAll('.view-section');

  navLinks.forEach((link) => {
    link.addEventListener('click', (e) => {
      e.preventDefault();
      const targetView = link.getAttribute('data-view');

      navLinks.forEach((l) => l.classList.remove('active'));
      link.classList.add('active');

      sections.forEach((sec) => {
        if (sec.id === `view-${targetView}`) {
          sec.classList.add('active');
        } else {
          sec.classList.remove('active');
        }
      });

      // If switching to analytics view, redraw charts so Chart.js sizes them accurately
      if (targetView === 'analytics' && latestTrainResult) {
        renderAnalyticsCharts(latestTrainResult);
      }
    });
  });
}

function updateOverview(result) {
  const emptyBox = document.getElementById('overview-empty');
  const contentBox = document.getElementById('overview-content');

  if (!result) {
    if (emptyBox) emptyBox.style.display = 'block';
    if (contentBox) contentBox.style.display = 'none';
    return;
  }

  if (emptyBox) emptyBox.style.display = 'none';
  if (contentBox) contentBox.style.display = 'block';

  // Metadata cards
  document.getElementById('ov-dataset-name').textContent = result.fileName || 'Loaded Model';
  document.getElementById('ov-row-col').textContent = `${result.rowsUsed} rows utilized`;
  document.getElementById('ov-model-type').textContent = result.modelName;
  document.getElementById('ov-features-count').textContent = `${result.features.length} feature(s)`;
  document.getElementById('ov-target-name').textContent = result.target;
  document.getElementById('ov-intercept').textContent = `Intercept: ${Number(result.intercept).toFixed(4)}`;
  document.getElementById('ov-split-info').textContent = `Train: ${result.trainRows} | Test: ${result.testRows}`;
  document.getElementById('ov-impute-info').textContent = `${result.rowsFilledMean} mean imputed | ${result.rowsDroppedMissingTarget} dropped`;

  // Metric cards helper
  const fmt = (v) => (v !== null && v !== undefined && !isNaN(v) ? Number(v).toFixed(4) : 'n/a');

  document.getElementById('metric-mae').textContent = fmt(result.testMetrics.mae);
  document.getElementById('metric-mae-train').textContent = `Train: ${fmt(result.trainMetrics.mae)}`;

  document.getElementById('metric-mse').textContent = fmt(result.testMetrics.mse);
  document.getElementById('metric-mse-train').textContent = `Train: ${fmt(result.trainMetrics.mse)}`;

  document.getElementById('metric-rmse').textContent = fmt(result.testMetrics.rmse);
  document.getElementById('metric-rmse-train').textContent = `Train: ${fmt(result.trainMetrics.rmse)}`;

  document.getElementById('metric-r2').textContent = fmt(result.testMetrics.r2);
  document.getElementById('metric-r2-train').textContent = `Train: ${fmt(result.trainMetrics.r2)}`;

  // Coefficients table
  const tbody = document.querySelector('#ov-coef-table tbody');
  if (tbody) {
    tbody.innerHTML = '';
    result.coefficients.forEach((c) => {
      const tr = document.createElement('tr');
      tr.innerHTML = `
        <td><strong>${c.name}</strong></td>
        <td>${Number(c.value).toFixed(6)}</td>
        <td>${Number(c.standardized).toFixed(6)}</td>
      `;
      tbody.appendChild(tr);
    });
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

  initDatasetModule((selection) => {
    currentSelectionData = selection;
    updateTrainingSelection(selection);
    updateCompareSelection(selection);
  });

  initTrainingModule((result) => {
    latestTrainResult = result;
    updateOverview(result);

    // Compute feature mean defaults for prediction inputs if available
    const defaultVals = {};
    if (currentSelectionData && currentSelectionData.columns) {
      currentSelectionData.columns.forEach((c) => {
        if (c.mean !== null) defaultVals[c.name] = Number(c.mean).toFixed(2);
      });
    }

    updatePredictionModel(result.features, result.target, defaultVals);
  });

  initPredictionModule();
  initCompareModule();

  initModelsModule((loadedData) => {
    // When a model is loaded from disk, enable prediction and update overview
    const mockResult = {
      model: loadedData.model,
      modelName: loadedData.model === 'simple' ? 'SimpleLinearRegressor' : 'MultipleLinearRegressor',
      fileName: 'Loaded from file',
      target: loadedData.target,
      features: loadedData.features,
      rowsUsed: loadedData.trainRows + loadedData.testRows,
      rowsDroppedMissingTarget: 0,
      rowsFilledMean: 0,
      trainRows: loadedData.trainRows,
      testRows: loadedData.testRows,
      intercept: loadedData.intercept,
      coefficients: loadedData.features.map((f, i) => ({
        name: f,
        value: loadedData.coefficients[i],
        standardized: 0
      })),
      testMetrics: loadedData.savedMetrics,
      trainMetrics: { mae: null, mse: null, rmse: null, r2: null },
      points: { actual: [], predicted: [], x: [] },
      residuals: [],
      histogram: { edges: [], counts: [] },
      pointsShown: 0,
      notes: []
    };

    latestTrainResult = mockResult;
    updateOverview(mockResult);
    updatePredictionModel(loadedData.features, loadedData.target);
  });

  // Initial health check
  try {
    await getHealth();
  } catch (e) {
    // Server might not be running yet
  }
});
