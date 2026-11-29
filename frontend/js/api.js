// PredictLib API Client Module

const loadingIndicator = document.getElementById('loading-indicator');
const alertBox = document.getElementById('global-alert');

export function showAlert(message, type = 'error') {
  if (!alertBox) return;
  alertBox.className = `global-alert ${type}`;
  alertBox.textContent = message;
  alertBox.style.display = 'block';
  if (type === 'success') {
    setTimeout(() => {
      alertBox.style.display = 'none';
    }, 4000);
  }
}

export function hideAlert() {
  if (alertBox) alertBox.style.display = 'none';
}

function setLoading(active) {
  if (loadingIndicator) {
    loadingIndicator.style.display = active ? 'inline-block' : 'none';
  }
}

async function apiCall(endpoint, method = 'GET', data = null) {
  hideAlert();
  setLoading(true);

  try {
    const options = {
      method,
      headers: {
        'Accept': 'application/json'
      }
    };

    if (data !== null) {
      options.headers['Content-Type'] = 'application/json';
      options.body = JSON.stringify(data);
    }

    const response = await fetch(endpoint, options);
    const result = await response.json().catch(() => null);

    if (!response.ok) {
      const errMsg = (result && result.error && result.error.message)
        ? result.error.message
        : `Request failed with HTTP status ${response.status}`;
      throw new Error(errMsg);
    }

    return result;
  } catch (err) {
    showAlert(err.message, 'error');
    throw err;
  } finally {
    setLoading(false);
  }
}

export async function getHealth() {
  return apiCall('/api/health');
}

export async function uploadDataset(fileName, content) {
  return apiCall('/api/dataset/upload', 'POST', { fileName, content });
}

export async function getPreview(limit = 20) {
  return apiCall(`/api/dataset/preview?limit=${limit}`);
}

export async function getColumns() {
  return apiCall('/api/dataset/columns');
}

export async function selectColumns(target, features) {
  return apiCall('/api/dataset/select', 'POST', { target, features });
}

export async function trainModel(params) {
  return apiCall('/api/model/train', 'POST', params);
}

export async function getModelResults() {
  return apiCall('/api/model/results');
}

export async function predictObservation(values) {
  return apiCall('/api/model/predict', 'POST', { values });
}

export async function compareModels(params) {
  return apiCall('/api/model/compare', 'POST', params);
}

export async function listModels() {
  return apiCall('/api/model/list');
}

export async function saveModel(name) {
  return apiCall('/api/model/save', 'POST', { name });
}

export async function loadModel(name) {
  return apiCall('/api/model/load', 'POST', { name });
}
