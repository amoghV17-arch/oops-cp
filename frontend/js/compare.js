// PredictLib Model Comparison Module
import { compareModels, showAlert } from './api.js';
import { renderComparisonBarChart } from './charts.js';

export function initCompareModule() {
  const btnRun = document.getElementById('btn-run-compare');
  if (btnRun) {
    btnRun.addEventListener('click', handleCompare);
  }
}

export function updateCompareSelection(selection) {
  const emptyCard = document.getElementById('compare-empty');
  const contentCard = document.getElementById('compare-content');
  const selectSimpleFeat = document.getElementById('compare-simple-feat');

  if (selection && selection.features && selection.features.length > 0) {
    if (emptyCard) emptyCard.style.display = 'none';
    if (contentCard) contentCard.style.display = 'block';

    if (selectSimpleFeat) {
      selectSimpleFeat.innerHTML = '';
      selection.features.forEach((f) => {
        const opt = document.createElement('option');
        opt.value = f;
        opt.textContent = f;
        selectSimpleFeat.appendChild(opt);
      });
    }
  } else {
    if (emptyCard) emptyCard.style.display = 'block';
    if (contentCard) contentCard.style.display = 'none';
  }
}

async function handleCompare() {
  const simpleFeature = document.getElementById('compare-simple-feat').value;
  const metric = document.getElementById('compare-metric').value;

  try {
    const comp = await compareModels({ simpleFeature, metric });

    const resultsCard = document.getElementById('compare-results-card');
    const winnerBox = document.getElementById('compare-winner-announcement');
    const tbody = document.querySelector('#compare-table tbody');

    if (resultsCard) resultsCard.style.display = 'block';

    if (winnerBox) {
      const winnerName = (comp.winner.model === 'simple')
        ? 'Simple Linear Regression'
        : 'Multiple Linear Regression';
      const marginFormatted = Number(comp.winner.margin).toLocaleString(undefined, { maximumFractionDigits: 4 });
      winnerBox.textContent = `★ Winner: ${winnerName} won on metric ${comp.winner.metric.toUpperCase()} with an error margin of ${marginFormatted}.`;
    }

    if (tbody) {
      tbody.innerHTML = '';
      comp.models.forEach((m) => {
        const tr = document.createElement('tr');
        const formatMetric = (val) => (val !== null ? Number(val).toFixed(4) : 'n/a');
        tr.innerHTML = `
          <td><strong>${m.model.toUpperCase()}</strong></td>
          <td>${m.features.join(', ')}</td>
          <td>${formatMetric(m.metrics.mae)}</td>
          <td>${formatMetric(m.metrics.mse)}</td>
          <td>${formatMetric(m.metrics.rmse)}</td>
          <td>${formatMetric(m.metrics.r2)}</td>
        `;
        tbody.appendChild(tr);
      });
    }

    renderComparisonBarChart('chart-compare-bars', comp.models, comp.winner.metric);
    showAlert('Model comparison completed', 'success');
  } catch (err) {
    // Handled by api.js
  }
}
