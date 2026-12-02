// PredictLib Models Persistence Module
import { listModels, saveModel, loadModel } from './api.js';

let onModelLoadedCallback = null;
let sharedState = null;

export function initModelsModule(onModelLoaded, stateRef = null) {
  onModelLoadedCallback = onModelLoaded;
  sharedState = stateRef;

  const btnSave = document.getElementById('saveBtn');
  if (btnSave) {
    btnSave.addEventListener('click', handleSave);
  }

  refreshModelsList();
}

export function renderModelsView() {
  if (!sharedState || !window.PL || !window.PL.ui) return;
  window.PL.ui.renderModels(sharedState, handleLoad);
}

export async function refreshModelsList() {
  try {
    const res = await listModels();
    if (sharedState) {
      sharedState.saved = res.models || [];
      renderModelsView();
    }
  } catch (err) {
    // Handled by api.js
  }
}

async function handleSave() {
  const input = document.getElementById('saveName');
  const name = input ? input.value.trim() : '';

  if (!/^[A-Za-z0-9_-]+$/.test(name)) {
    if (window.PL && window.PL.ui) {
      window.PL.ui.toast('Use letters, numbers, dashes and underscores only.', 'error');
    }
    return;
  }

  try {
    await saveModel(name);
    if (window.PL && window.PL.ui) {
      window.PL.ui.toast(`Saved ${name}.`);
    }
    if (input) input.value = '';
    await refreshModelsList();
  } catch (err) {
    // Error toast/alert handled by api.js
  }
}

async function handleLoad(name) {
  try {
    const data = await loadModel(name);
    if (window.PL && window.PL.ui) {
      window.PL.ui.toast(`Loaded ${name}.`);
    }
    if (onModelLoadedCallback) {
      onModelLoadedCallback(data, name);
    }
    location.hash = '#prediction';
  } catch (err) {
    // Handled by api.js
  }
}
