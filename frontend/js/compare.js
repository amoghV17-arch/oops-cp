// PredictLib Model Comparison Module
import { compareModels } from './api.js';

let sharedState = null;

export function initCompareModule(stateRef = null) {
  sharedState = stateRef;

  const btnRun = document.getElementById('runCompare');
  if (btnRun) {
    btnRun.addEventListener('click', handleCompare);
  }
}

export function updateCompareSelection(selection) {
  const selectSimpleFeat = document.getElementById('compare-simple-feat');
  if (selectSimpleFeat && selection && selection.features) {
    const prev = selectSimpleFeat.value;
    selectSimpleFeat.innerHTML = '';
    selection.features.forEach((f) => {
      const opt = document.createElement('option');
      opt.value = f;
      opt.textContent = f;
      if (f === prev) opt.selected = true;
      selectSimpleFeat.appendChild(opt);
    });
  }
  renderCompareView();
}

export function renderCompareView() {
  if (!sharedState || !window.PL || !window.PL.ui) return;
  window.PL.ui.renderCompare(sharedState, sharedState.compare);
}

async function handleCompare() {
  if (!sharedState) return;
  const btn = document.getElementById('runCompare');
  const st = document.getElementById('cmpStatus');
  const simpleFeature = document.getElementById('compare-simple-feat')?.value || sharedState.selection.features[0];
  const metric = document.getElementById('compare-metric')?.value || 'rmse';

  const testRatio = Math.min(0.5, Math.max(0.1, (sharedState.form.test || 20) / 100));
  const seed = sharedState.form.seed || 42;
  const missingPolicy = sharedState.form.miss || 'drop';

  if (btn) {
    btn.disabled = true;
    btn.classList.add('busy');
  }
  if (st) {
    st.className = 'status';
    st.textContent = 'Comparing';
  }

  try {
    const comp = await compareModels({ simpleFeature, metric, testRatio, seed, missingPolicy });
    sharedState.compare = comp;
    if (st) st.textContent = '';
    renderCompareView();
    if (window.PL && window.PL.ui) {
      window.PL.ui.toast('Model comparison complete.');
    }
  } catch (err) {
    if (st) {
      st.className = 'status err';
      st.textContent = err.message || 'Comparison failed.';
    }
  } finally {
    if (btn) {
      btn.disabled = false;
      btn.classList.remove('busy');
    }
  }
}
