// PredictLib Dataset Explorer Module
import { uploadDataset, selectColumns, showAlert } from './api.js';

let currentColumns = [];
let onDatasetReadyCallback = null;
let onDatasetUploadedCallback = null;

export function initDatasetModule(onReady, onUploaded = null) {
  onDatasetReadyCallback = onReady;
  onDatasetUploadedCallback = onUploaded;

  const dropzone = document.getElementById('dropzone');
  const fileInput = document.getElementById('file-input');
  const btnSelect = document.getElementById('btn-select-columns');
  const selectTarget = document.getElementById('select-target');

  if (dropzone && fileInput) {
    dropzone.addEventListener('click', () => fileInput.click());

    dropzone.addEventListener('dragover', (e) => {
      e.preventDefault();
      dropzone.classList.add('dragover');
    });

    dropzone.addEventListener('dragleave', () => {
      dropzone.classList.remove('dragover');
    });

    dropzone.addEventListener('drop', (e) => {
      e.preventDefault();
      dropzone.classList.remove('dragover');
      if (e.dataTransfer.files && e.dataTransfer.files.length > 0) {
        handleFile(e.dataTransfer.files[0]);
      }
    });

    fileInput.addEventListener('change', (e) => {
      if (e.target.files && e.target.files.length > 0) {
        handleFile(e.target.files[0]);
      }
    });
  }

  if (selectTarget) {
    selectTarget.addEventListener('change', () => {
      renderFeatureChecklist(currentColumns, selectTarget.value);
    });
  }

  if (btnSelect) {
    btnSelect.addEventListener('click', handleSelectColumns);
  }
}

export async function uploadCsvContent(fileName, content) {
  try {
    const data = await uploadDataset(fileName, content);
    renderUploadResult(data);
    showAlert(`Uploaded ${fileName} successfully`, 'success');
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

function renderUploadResult(data) {
  currentColumns = data.columns || [];
  if (onDatasetUploadedCallback) {
    onDatasetUploadedCallback(data);
  }

  // Metadata summary
  const metaBox = document.getElementById('dataset-meta');
  const metaText = document.getElementById('dataset-meta-text');
  if (metaBox && metaText) {
    metaBox.style.display = 'block';
    metaText.textContent = `File: ${data.fileName} | Delimiter: "${data.delimiter}" | Dimensions: ${data.rows} rows × ${data.cols} columns`;
  }

  // Update topbar chip
  const chipDataset = document.getElementById('chip-dataset');
  if (chipDataset) {
    chipDataset.textContent = `Dataset: ${data.fileName}`;
    chipDataset.className = 'chip chip-blue';
  }

  // Display details card
  const detailsSec = document.getElementById('dataset-details');
  if (detailsSec) detailsSec.style.display = 'block';

  // Render columns schema table
  renderColumnsTable(data.columns);

  // Render Target selector and Feature checklist
  renderTargetDropdown(data.columns);

  // Render preview table
  renderPreviewTable(data.columns, data.preview);
}

function renderColumnsTable(columns) {
  const tbody = document.querySelector('#columns-table tbody');
  if (!tbody) return;
  tbody.innerHTML = '';

  columns.forEach((col) => {
    const tr = document.createElement('tr');

    const badgeClass = `badge badge-${col.type}`;
    const minStr = (col.min !== null) ? Number(col.min).toLocaleString(undefined, { maximumFractionDigits: 4 }) : '-';
    const maxStr = (col.max !== null) ? Number(col.max).toLocaleString(undefined, { maximumFractionDigits: 4 }) : '-';
    const meanStr = (col.mean !== null) ? Number(col.mean).toLocaleString(undefined, { maximumFractionDigits: 4 }) : '-';

    tr.innerHTML = `
      <td>${col.index}</td>
      <td><strong>${col.name}</strong></td>
      <td><span class="${badgeClass}">${col.type}</span></td>
      <td>${col.missing}</td>
      <td>${minStr}</td>
      <td>${maxStr}</td>
      <td>${meanStr}</td>
    `;
    tbody.appendChild(tr);
  });
}

function renderTargetDropdown(columns) {
  const select = document.getElementById('select-target');
  if (!select) return;
  select.innerHTML = '';

  const numericCols = columns.filter((c) => c.type === 'numeric');
  numericCols.forEach((c) => {
    const opt = document.createElement('option');
    opt.value = c.name;
    opt.textContent = `${c.name} (numeric)`;
    select.appendChild(opt);
  });

  const selectedTarget = select.value;
  renderFeatureChecklist(columns, selectedTarget);
}

function renderFeatureChecklist(columns, selectedTarget) {
  const list = document.getElementById('features-checklist');
  if (!list) return;
  list.innerHTML = '';

  columns.forEach((c) => {
    const div = document.createElement('div');
    const isTarget = (c.name === selectedTarget);
    const isNumeric = (c.type === 'numeric');
    const isConstant = (c.type === 'constant');
    const isText = (c.type === 'text');
    const isEmpty = (c.type === 'empty');

    let canSelect = isNumeric && !isTarget;
    let reason = '';
    if (isTarget) reason = 'target variable';
    else if (isConstant) reason = 'constant column';
    else if (isText) reason = 'text column';
    else if (isEmpty) reason = 'empty column';

    div.className = `feature-item ${canSelect ? '' : 'disabled'}`;
    div.innerHTML = `
      <label style="display:flex; align-items:center; gap:8px; cursor:${canSelect ? 'pointer' : 'not-allowed'};">
        <input type="checkbox" class="feature-checkbox" value="${c.name}" ${canSelect ? 'checked' : 'disabled'}>
        <span>${c.name}</span>
      </label>
      ${reason ? `<span class="feature-reason">(${reason})</span>` : ''}
    `;
    list.appendChild(div);
  });
}

function renderPreviewTable(columns, previewRows) {
  const thead = document.querySelector('#preview-table thead');
  const tbody = document.querySelector('#preview-table tbody');
  if (!thead || !tbody) return;

  thead.innerHTML = '';
  tbody.innerHTML = '';

  const trHead = document.createElement('tr');
  columns.forEach((c) => {
    const th = document.createElement('th');
    th.textContent = c.name;
    trHead.appendChild(th);
  });
  thead.appendChild(trHead);

  (previewRows || []).forEach((row) => {
    const tr = document.createElement('tr');
    row.forEach((cell) => {
      const td = document.createElement('td');
      td.textContent = cell;
      tr.appendChild(td);
    });
    tbody.appendChild(tr);
  });
}

async function handleSelectColumns() {
  const targetSelect = document.getElementById('select-target');
  const target = targetSelect ? targetSelect.value : '';
  const checkboxes = document.querySelectorAll('.feature-checkbox:checked');
  const features = Array.from(checkboxes).map((cb) => cb.value);

  if (!target) {
    showAlert('Please select a target column', 'warning');
    return;
  }

  if (features.length === 0) {
    showAlert('Please select at least one numeric feature column', 'warning');
    return;
  }

  try {
    const res = await selectColumns(target, features);
    const feedback = document.getElementById('selection-feedback');
    if (feedback) {
      let html = `<p style="color:var(--success); font-weight:600;">✓ Selected target: "${target}" and ${features.length} feature(s).</p>`;
      if (res.warnings && res.warnings.length > 0) {
        html += `<p style="color:var(--warning); margin-top:4px;">Warnings: ${res.warnings.join(', ')}</p>`;
      }
      if (res.rowsWithMissingTarget > 0 || res.rowsWithMissingFeatures > 0) {
        html += `<p style="color:var(--text-secondary); margin-top:4px;">Missing: ${res.rowsWithMissingTarget} rows missing target, ${res.rowsWithMissingFeatures} rows missing features.</p>`;
      }
      feedback.innerHTML = html;
    }

    showAlert('Variables selected successfully', 'success');

    if (onDatasetReadyCallback) {
      onDatasetReadyCallback({ target, features, columns: currentColumns });
    }
  } catch (err) {
    // Handled by api.js
  }
}
