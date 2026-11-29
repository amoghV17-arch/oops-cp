// PredictLib Charts Module (Chart.js wrappers)

let chartInstances = {};

export function destroyChart(canvasId) {
  if (chartInstances[canvasId]) {
    chartInstances[canvasId].destroy();
    delete chartInstances[canvasId];
  }
}

export function destroyAllCharts() {
  Object.keys(chartInstances).forEach((id) => destroyChart(id));
}

export function renderScatterChart(canvasId, title, points, xLabel = 'Actual', yLabel = 'Predicted') {
  destroyChart(canvasId);
  const canvas = document.getElementById(canvasId);
  if (!canvas || typeof Chart === 'undefined') return;

  const dataPoints = points.actual.map((act, i) => ({
    x: act,
    y: points.predicted[i]
  }));

  // y = x dashed line
  const minVal = Math.min(...points.actual, ...points.predicted);
  const maxVal = Math.max(...points.actual, ...points.predicted);
  const linePoints = [
    { x: minVal, y: minVal },
    { x: maxVal, y: maxVal }
  ];

  chartInstances[canvasId] = new Chart(canvas, {
    type: 'scatter',
    data: {
      datasets: [
        {
          label: 'Observations',
          data: dataPoints,
          backgroundColor: 'rgba(37, 99, 235, 0.65)',
          borderColor: '#2563eb'
        },
        {
          label: 'y = x Reference',
          data: linePoints,
          type: 'line',
          borderColor: 'rgba(220, 38, 38, 0.7)',
          borderDash: [5, 5],
          fill: false,
          pointRadius: 0
        }
      ]
    },
    options: {
      responsive: true,
      maintainAspectRatio: false,
      plugins: {
        title: { display: true, text: title }
      },
      scales: {
        x: { title: { display: true, text: xLabel } },
        y: { title: { display: true, text: yLabel } }
      }
    }
  });
}

export function renderRegressionLineChart(canvasId, line, points, featName, targetName) {
  destroyChart(canvasId);
  const canvas = document.getElementById(canvasId);
  if (!canvas || typeof Chart === 'undefined') return;

  const scatterPts = (points.x || []).map((xVal, i) => ({
    x: xVal,
    y: points.actual[i]
  }));

  const linePts = (line.x || []).map((lx, i) => ({
    x: lx,
    y: line.y[i]
  }));

  chartInstances[canvasId] = new Chart(canvas, {
    type: 'scatter',
    data: {
      datasets: [
        {
          label: 'Actual Points',
          data: scatterPts,
          backgroundColor: 'rgba(37, 99, 235, 0.6)',
          borderColor: '#2563eb'
        },
        {
          label: 'Fitted Regression Line',
          data: linePts,
          type: 'line',
          borderColor: '#16a34a',
          fill: false,
          pointRadius: 3
        }
      ]
    },
    options: {
      responsive: true,
      maintainAspectRatio: false,
      plugins: {
        title: { display: true, text: `${targetName} vs. ${featName}` }
      },
      scales: {
        x: { title: { display: true, text: featName } },
        y: { title: { display: true, text: targetName } }
      }
    }
  });
}

export function renderResidualsChart(canvasId, predicted, residuals) {
  destroyChart(canvasId);
  const canvas = document.getElementById(canvasId);
  if (!canvas || typeof Chart === 'undefined') return;

  const pts = predicted.map((p, i) => ({
    x: p,
    y: residuals[i]
  }));

  const minP = Math.min(...predicted);
  const maxP = Math.max(...predicted);

  chartInstances[canvasId] = new Chart(canvas, {
    type: 'scatter',
    data: {
      datasets: [
        {
          label: 'Residuals',
          data: pts,
          backgroundColor: 'rgba(217, 119, 6, 0.6)',
          borderColor: '#d97706'
        },
        {
          label: 'Zero Line',
          data: [{ x: minP, y: 0 }, { x: maxP, y: 0 }],
          type: 'line',
          borderColor: '#64748b',
          borderDash: [4, 4],
          fill: false,
          pointRadius: 0
        }
      ]
    },
    options: {
      responsive: true,
      maintainAspectRatio: false,
      plugins: {
        title: { display: true, text: 'Residuals vs. Predicted' }
      },
      scales: {
        x: { title: { display: true, text: 'Predicted' } },
        y: { title: { display: true, text: 'Residual (Actual - Predicted)' } }
      }
    }
  });
}

export function renderHistogramChart(canvasId, histogram) {
  destroyChart(canvasId);
  const canvas = document.getElementById(canvasId);
  if (!canvas || typeof Chart === 'undefined') return;

  const labels = [];
  for (let i = 0; i < histogram.counts.length; ++i) {
    const e0 = Number(histogram.edges[i]).toFixed(2);
    const e1 = Number(histogram.edges[i + 1]).toFixed(2);
    labels.push(`[${e0}, ${e1}]`);
  }

  chartInstances[canvasId] = new Chart(canvas, {
    type: 'bar',
    data: {
      labels,
      datasets: [
        {
          label: 'Residual Frequency',
          data: histogram.counts,
          backgroundColor: 'rgba(37, 99, 235, 0.7)'
        }
      ]
    },
    options: {
      responsive: true,
      maintainAspectRatio: false,
      plugins: {
        title: { display: true, text: 'Residual Distribution' }
      },
      scales: {
        x: { title: { display: true, text: 'Residual Range' } },
        y: { title: { display: true, text: 'Count' }, beginAtZero: true }
      }
    }
  });
}

export function renderCoefficientsBarChart(canvasId, coefficients) {
  destroyChart(canvasId);
  const canvas = document.getElementById(canvasId);
  if (!canvas || typeof Chart === 'undefined') return;

  const labels = coefficients.map((c) => c.name);
  const values = coefficients.map((c) => c.standardized);

  chartInstances[canvasId] = new Chart(canvas, {
    type: 'bar',
    data: {
      labels,
      datasets: [
        {
          label: 'Standardized Coefficient (Beta*)',
          data: values,
          backgroundColor: values.map((v) => (v >= 0 ? 'rgba(22, 163, 74, 0.7)' : 'rgba(220, 38, 38, 0.7)'))
        }
      ]
    },
    options: {
      indexAxis: 'y',
      responsive: true,
      maintainAspectRatio: false,
      plugins: {
        title: { display: true, text: 'Feature Relative Importances' }
      },
      scales: {
        x: { title: { display: true, text: 'Standardized Weight' } }
      }
    }
  });
}

export function renderComparisonBarChart(canvasId, models, metric) {
  destroyChart(canvasId);
  const canvas = document.getElementById(canvasId);
  if (!canvas || typeof Chart === 'undefined') return;

  const labels = ['MAE', 'MSE', 'RMSE', 'R²'];
  const datasets = models.map((m, idx) => ({
    label: `${m.model.toUpperCase()} (${m.features.join(', ')})`,
    data: [
      m.metrics.mae,
      m.metrics.mse,
      m.metrics.rmse,
      m.metrics.r2
    ],
    backgroundColor: idx === 0 ? 'rgba(37, 99, 235, 0.7)' : 'rgba(16, 185, 129, 0.7)'
  }));

  chartInstances[canvasId] = new Chart(canvas, {
    type: 'bar',
    data: {
      labels,
      datasets
    },
    options: {
      responsive: true,
      maintainAspectRatio: false,
      plugins: {
        title: { display: true, text: `Head-to-Head Model Performance Comparison (Evaluated on ${metric.toUpperCase()})` }
      },
      scales: {
        y: { beginAtZero: true }
      }
    }
  });
}
