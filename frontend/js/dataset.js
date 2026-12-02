// PredictLib Dataset Explorer Module
import { uploadDataset, selectColumns } from './api.js';

let currentDataset = null;
let sharedState = null;
let onDatasetReadyCallback = null;
let onDatasetUploadedCallback = null;

export function initDatasetModule(onReady, onUploaded = null, stateRef = null) {
  onDatasetReadyCallback = onReady;
  onDatasetUploadedCallback = onUploaded;
  sharedState = stateRef;

  const fileInput = document.getElementById('file-input');
  if (fileInput) {
    fileInput.addEventListener('change', (e) => {
      if (e.target.files && e.target.files.length > 0) {
        handleFile(e.target.files[0]);
        e.target.value = '';
      }
    });
  }

  document.addEventListener('click', (e) => {
    const tab = e.target.closest('[data-tab]');
    if (tab) {
      document.querySelectorAll('[data-tab]').forEach((b) => {
        b.setAttribute('aria-selected', b === tab ? 'true' : 'false');
      });
      const tabCols = document.getElementById('tab-cols');
      const tabPv = document.getElementById('tab-pv');
      if (tabCols) tabCols.hidden = tab.dataset.tab !== 'cols';
      if (tabPv) tabPv.hidden = tab.dataset.tab !== 'pv';
    }

    if (e.target.closest('#toTraining')) {
      handleConfirmAndContinue();
    }
  });
}

export async function uploadCsvContent(fileName, content) {
  try {
    const data = await uploadDataset(fileName, content);
    // Normalize header field for preview table
    data.header = (data.columns || []).map((c) => c.name);
    currentDataset = data;
    await renderUploadResult(data);
    if (window.PL && window.PL.ui) {
      window.PL.ui.toast(`Loaded ${data.fileName}. ${Number(data.rows).toLocaleString()} rows.`);
    }
    return data;
  } catch (err) {
    return null;
  }
}

function handleFile(file) {
  const reader = new FileReader();
  reader.onload = async (e) => {
    await uploadCsvContent(file.name, e.target.result);
  };
  reader.readAsText(file);
}

async function renderUploadResult(data) {
  if (onDatasetUploadedCallback) {
    onDatasetUploadedCallback(data);
  }

  // Default target to last numeric column and all other numeric columns as features
  const numericCols = (data.columns || []).filter((c) => c.type === 'numeric').map((c) => c.name);
  const defaultTarget = numericCols.length >= 2 ? numericCols[numericCols.length - 1] : (numericCols[0] || null);
  const defaultFeatures = numericCols.filter((n) => n !== defaultTarget);

  if (sharedState) {
    sharedState.dataset = data;
    sharedState.selection = { target: defaultTarget, features: defaultFeatures };
    sharedState.form.feature = defaultFeatures[0] || null;
  }

  renderDatasetView();

  if (defaultTarget && defaultFeatures.length > 0) {
    await commitSelection(defaultTarget, defaultFeatures, false);
  }
}

export function renderDatasetView() {
  if (!window.PL || !window.PL.ui || !sharedState) return;
  window.PL.ui.renderDataset(sharedState, handleSelectionChange);
}

async function handleSelectionChange(ev) {
  if (!sharedState || !currentDataset) return;
  if (ev.target) {
    sharedState.selection.target = ev.target;
    sharedState.selection.features = sharedState.selection.features.filter((f) => f !== ev.target);
  } else if (ev.toggle) {
    const set = new Set(sharedState.selection.features);
    if (ev.on) set.add(ev.toggle);
    else set.delete(ev.toggle);
    sharedState.selection.features = (currentDataset.columns || []).map((c) => c.name).filter((n) => set.has(n));
  }

  if (!sharedState.selection.features.includes(sharedState.form.feature)) {
    sharedState.form.feature = sharedState.selection.features[0] || null;
  }

  renderDatasetView();
  window.PL.ui.renderRail(sharedState, 'dataset');

  const { target, features } = sharedState.selection;
  if (target && features.length > 0) {
    await commitSelection(target, features, false);
  } else {
    const fb = document.getElementById('selection-feedback');
    if (fb) {
      fb.hidden = true;
      fb.textContent = '';
    }
    if (onDatasetReadyCallback) {
      onDatasetReadyCallback({ target, features, columns: currentDataset.columns || [] });
    }
  }
}

async function commitSelection(target, features, navigateAfter) {
  try {
    const res = await selectColumns(target, features);
    const fb = document.getElementById('selection-feedback');
    if (fb) {
      const notes = [];
      if (res.warnings && res.warnings.length > 0) {
        notes.push(res.warnings.join(' '));
      }
      if (res.rowsWithMissingTarget > 0 || res.rowsWithMissingFeatures > 0) {
        notes.push(`Missing values: ${res.rowsWithMissingTarget} rows missing ${target}, ${res.rowsWithMissingFeatures} rows missing input columns.`);
      }
      if (notes.length > 0) {
        fb.hidden = false;
        fb.textContent = notes.join(' ');
      } else {
        fb.hidden = true;
        fb.textContent = '';
      }
    }

    if (onDatasetReadyCallback) {
      onDatasetReadyCallback({ target, features, columns: (currentDataset && currentDataset.columns) || [] });
    }

    if (navigateAfter) {
      location.hash = '#training';
    }
    return true;
  } catch (err) {
    return false;
  }
}

async function handleConfirmAndContinue() {
  if (!sharedState) return;
  const { target, features } = sharedState.selection;
  if (!target || features.length === 0) {
    if (window.PL && window.PL.ui) {
      window.PL.ui.toast('Pick one target column and at least one input column.', 'error');
    }
    return;
  }
  await commitSelection(target, features, true);
}
