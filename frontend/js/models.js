// PredictLib Models Persistence Module
import { listModels, saveModel, loadModel, showAlert } from './api.js';

let onModelLoadedCallback = null;

export function initModelsModule(onModelLoaded) {
  onModelLoadedCallback = onModelLoaded;

  const btnSave = document.getElementById('btn-save-model');
  if (btnSave) {
    btnSave.addEventListener('click', handleSave);
  }

  refreshModelsList();
}

export async function refreshModelsList() {
  const tbody = document.querySelector('#models-list-table tbody');
  if (!tbody) return;

  try {
    const res = await listModels();
    tbody.innerHTML = '';

    if (!res.models || res.models.length === 0) {
      tbody.innerHTML = '<tr><td colspan="2" style="text-align:center; color:var(--text-secondary);">(No saved models found in models/)</td></tr>';
      return;
    }

    res.models.forEach((name) => {
      const tr = document.createElement('tr');
      tr.innerHTML = `
        <td><strong>${name}</strong></td>
        <td><button class="btn btn-secondary btn-load-model" data-name="${name}">Load Model</button></td>
      `;
      tbody.appendChild(tr);
    });

    const loadBtns = tbody.querySelectorAll('.btn-load-model');
    loadBtns.forEach((btn) => {
      btn.addEventListener('click', () => {
        const name = btn.getAttribute('data-name');
        handleLoad(name);
      });
    });
  } catch (err) {
    // Handled by api.js
  }
}

async function handleSave() {
  const input = document.getElementById('save-model-name');
  const name = input ? input.value.trim() : '';

  if (!name) {
    showAlert('Please enter a model name', 'warning');
    return;
  }

  try {
    const res = await saveModel(name);
    showAlert(`Model successfully saved as ${res.file}`, 'success');
    if (input) input.value = '';
    refreshModelsList();
  } catch (err) {
    // Handled by api.js
  }
}

async function handleLoad(name) {
  try {
    const data = await loadModel(name);
    showAlert(`Loaded model '${name}' successfully`, 'success');

    // Update loaded model card
    const card = document.getElementById('loaded-model-card');
    const details = document.getElementById('loaded-model-details');
    if (card && details) {
      card.style.display = 'block';
      details.innerHTML = `
        <p><strong>Model Type:</strong> ${data.model}</p>
        <p><strong>Target:</strong> ${data.target}</p>
        <p><strong>Features:</strong> ${data.features.join(', ')}</p>
        <p><strong>Intercept:</strong> ${Number(data.intercept).toFixed(4)}</p>
        <p><strong>Saved Test RMSE:</strong> ${Number(data.savedMetrics.rmse).toFixed(4)}</p>
      `;
    }

    // Update topbar chip
    const chipModel = document.getElementById('chip-model');
    if (chipModel) {
      chipModel.textContent = `Model: ${name} (${data.model})`;
      chipModel.className = 'chip chip-green';
    }

    if (onModelLoadedCallback) {
      onModelLoadedCallback(data);
    }
  } catch (err) {
    // Handled by api.js
  }
}
