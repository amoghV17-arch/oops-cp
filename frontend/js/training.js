// PredictLib Training Module
import { trainModel } from './api.js';

let onModelTrainedCallback = null;
let sharedState = null;

export function initTrainingModule(onTrained, stateRef = null) {
  onModelTrainedCallback = onTrained;
  sharedState = stateRef;
}

export function updateTrainingSelection(selection) {
  if (!sharedState) return;
  const hasSelection = !!(selection && selection.target && selection.features && selection.features.length > 0);
  if (hasSelection) {
    if (!sharedState.form.feature || !selection.features.includes(sharedState.form.feature)) {
      sharedState.form.feature = selection.features[0];
    }
  }
  renderTrainingView();
}

export function renderTrainingView() {
  if (!sharedState || !window.PL || !window.PL.ui) return;
  const noDs = document.getElementById('training-no-dataset');
  const formHost = document.getElementById('trainForm');
  const hasSelection = !!(sharedState.selection.target && sharedState.selection.features.length > 0);

  if (noDs) noDs.hidden = hasSelection;
  if (formHost) formHost.hidden = !hasSelection;

  if (hasSelection) {
    sharedState._wireFit = wireFitButton;
    window.PL.ui.renderTraining(sharedState);
    wireFitButton();
  }
}

function wireFitButton() {
  const btn = document.getElementById('fitBtn');
  if (!btn) return;
  btn.addEventListener('click', handleTrain);
}

async function handleTrain() {
  if (!sharedState) return;
  const btn = document.getElementById('fitBtn');
  const st = document.getElementById('fitStatus');

  const modelType = document.getElementById('fAlgo')?.value || sharedState.form.algo;
  const singleFeature = document.getElementById('fFeature')?.value || sharedState.form.feature;
  const testPct = parseFloat(document.getElementById('fTest')?.value) || sharedState.form.test || 20;
  const seed = parseInt(document.getElementById('fSeed')?.value, 10) || sharedState.form.seed || 42;
  const missingPolicy = document.getElementById('fMiss')?.value || sharedState.form.miss || 'drop';

  sharedState.form = {
    algo: modelType,
    feature: singleFeature,
    test: testPct,
    seed,
    miss: missingPolicy,
  };

  if (modelType === 'simple' && !singleFeature) {
    if (st) {
      st.textContent = 'Pick a column first.';
      st.className = 'status err';
    }
    return;
  }

  const testRatio = Math.min(0.5, Math.max(0.1, testPct / 100));
  const params = {
    model: modelType,
    feature: modelType === 'simple' ? singleFeature : undefined,
    testRatio,
    seed,
    missingPolicy,
  };

  if (btn) {
    btn.disabled = true;
    btn.classList.add('busy');
  }
  if (st) {
    st.className = 'status';
    st.textContent = 'Fitting';
  }

  try {
    const result = await trainModel(params);
    if (st) st.textContent = '';
    if (window.PL && window.PL.ui) {
      window.PL.ui.toast(`Fitted ${result.modelName}.`);
    }
    if (onModelTrainedCallback) {
      onModelTrainedCallback(result);
    }
    location.hash = '#analytics';
  } catch (err) {
    if (st) {
      st.className = 'status err';
      st.textContent = err.message || 'Could not fit model.';
    }
  } finally {
    if (btn) {
      btn.disabled = false;
      btn.classList.remove('busy');
    }
  }
}
