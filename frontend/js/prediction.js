// PredictLib Prediction Studio Module
import { predictObservation, showAlert } from './api.js';

let activeModelFeatures = [];
let predictionCounter = 1;

export function initPredictionModule() {
  const btnPredict = document.getElementById('btn-predict');
  if (btnPredict) {
    btnPredict.addEventListener('click', handlePredict);
  }
}

export function updatePredictionModel(features, targetName, defaultValues = {}) {
  activeModelFeatures = features || [];

  const emptyCard = document.getElementById('prediction-empty');
  const contentCard = document.getElementById('prediction-content');
  const inputsContainer = document.getElementById('prediction-inputs');

  if (activeModelFeatures.length > 0) {
    if (emptyCard) emptyCard.style.display = 'none';
    if (contentCard) contentCard.style.display = 'block';

    if (inputsContainer) {
      inputsContainer.innerHTML = '';
      activeModelFeatures.forEach((feat) => {
        const div = document.createElement('div');
        div.className = 'form-group';
        const defaultVal = (defaultValues && defaultValues[feat] !== undefined)
          ? defaultValues[feat]
          : 0;
        div.innerHTML = `
          <label for="pred-input-${feat}">${feat}:</label>
          <input type="number" step="any" id="pred-input-${feat}" class="form-control pred-feature-input" data-feature="${feat}" placeholder="e.g. ${defaultVal}">
        `;
        inputsContainer.appendChild(div);
      });
    }
  } else {
    if (emptyCard) emptyCard.style.display = 'block';
    if (contentCard) contentCard.style.display = 'none';
  }
}

async function handlePredict() {
  const inputs = document.querySelectorAll('.pred-feature-input');
  const values = {};

  for (let i = 0; i < inputs.length; ++i) {
    const input = inputs[i];
    const feat = input.getAttribute('data-feature');
    const valStr = input.value.trim();

    if (valStr === '') {
      showAlert(`Please enter a valid numeric value for '${feat}'`, 'warning');
      return;
    }

    const num = parseFloat(valStr);
    if (isNaN(num)) {
      showAlert(`Value for '${feat}' must be a number`, 'warning');
      return;
    }

    values[feat] = num;
  }

  try {
    const res = await predictObservation(values);

    // Show result
    const resCard = document.getElementById('prediction-result-card');
    const resVal = document.getElementById('prediction-result-val');
    if (resCard && resVal) {
      resCard.style.display = 'block';
      resVal.textContent = Number(res.prediction).toLocaleString(undefined, { maximumFractionDigits: 4 });
    }

    // Add to session history
    const tbody = document.querySelector('#prediction-history-table tbody');
    if (tbody) {
      const tr = document.createElement('tr');
      const inputSummary = Object.entries(values).map(([k, v]) => `${k}=${v}`).join(', ');
      tr.innerHTML = `
        <td>${predictionCounter++}</td>
        <td><code>${inputSummary}</code></td>
        <td><strong>${Number(res.prediction).toLocaleString(undefined, { maximumFractionDigits: 4 })}</strong></td>
      `;
      tbody.insertBefore(tr, tbody.firstChild);
    }
  } catch (err) {
    // Handled by api.js
  }
}
