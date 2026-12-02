// PredictLib Prediction Studio Module
import { predictObservation } from './api.js';

let sharedState = null;

export function initPredictionModule(stateRef = null) {
  sharedState = stateRef;

  document.addEventListener('submit', (e) => {
    if (e.target && e.target.id === 'predForm') {
      e.preventDefault();
      handlePredict();
    }
  });
}

export function updatePredictionModel() {
  renderPredictionView();
}

export function renderPredictionView() {
  if (!sharedState || !window.PL || !window.PL.ui) return;
  window.PL.ui.renderPrediction(sharedState);
}

async function handlePredict() {
  if (!sharedState || !sharedState.trained) return;
  const inputs = Array.from(document.querySelectorAll('#fields input'));
  const values = {};
  let ok = true;

  inputs.forEach((input) => {
    const feat = input.getAttribute('data-name');
    const err = input.parentElement.querySelector('.e');
    const raw = input.value.trim().replace(/,/g, '');
    const num = Number(raw);

    input.classList.remove('bad');
    if (err) err.textContent = '';

    if (raw === '' || !isFinite(num)) {
      ok = false;
      input.classList.add('bad');
      if (err) err.textContent = raw === '' ? 'Enter a number.' : 'Numbers only.';
    } else {
      values[feat] = num;
    }
  });

  if (!ok) return;

  try {
    const res = await predictObservation(values);
    const val = Number(res.prediction);
    const nf = window.PL.ui.nf;
    sharedState.predictions.push({
      value: val,
      inputs: Object.values(values).map((v) => nf(v, 2)).join(', '),
    });

    const rmse = sharedState.trained?.metrics?.test?.rmse;
    window.PL.ui.showAnswer(sharedState, val, rmse);
    window.PL.ui.renderPredHistory(sharedState);
    window.PL.ui.renderRail(sharedState, 'prediction');
  } catch (err) {
    // Error handled by api.js
  }
}
