// PredictLib Training Module
import { trainModel, showAlert } from './api.js';

let onModelTrainedCallback = null;
let currentSelection = null;

export function initTrainingModule(onTrained) {
  onModelTrainedCallback = onTrained;

  const modelTypeSelect = document.getElementById('train-model-type');
  const singleFeatGroup = document.getElementById('train-single-feat-group');
  const btnTrain = document.getElementById('btn-train-model');

  if (modelTypeSelect && singleFeatGroup) {
    modelTypeSelect.addEventListener('change', () => {
      if (modelTypeSelect.value === 'simple') {
        singleFeatGroup.style.display = 'block';
      } else {
        singleFeatGroup.style.display = 'none';
      }
    });
  }

  if (btnTrain) {
    btnTrain.addEventListener('click', handleTrain);
  }
}

export function updateTrainingSelection(selection) {
  currentSelection = selection;
  const noDs = document.getElementById('training-no-dataset');
  const formCard = document.getElementById('training-form-card');
  const singleFeatSelect = document.getElementById('train-single-feature');

  if (selection && selection.features && selection.features.length > 0) {
    if (noDs) noDs.style.display = 'none';
    if (formCard) formCard.style.display = 'block';

    if (singleFeatSelect) {
      singleFeatSelect.innerHTML = '';
      selection.features.forEach((f) => {
        const opt = document.createElement('option');
        opt.value = f;
        opt.textContent = f;
        singleFeatSelect.appendChild(opt);
      });
    }
  } else {
    if (noDs) noDs.style.display = 'block';
    if (formCard) formCard.style.display = 'none';
  }
}

async function handleTrain() {
  const modelType = document.getElementById('train-model-type').value;
  const singleFeature = document.getElementById('train-single-feature').value;
  const testRatio = parseFloat(document.getElementById('train-test-ratio').value) || 0.2;
  const seed = parseInt(document.getElementById('train-seed').value, 10) || 42;
  const missingPolicy = document.getElementById('train-missing-policy').value;

  const params = {
    model: modelType,
    feature: (modelType === 'simple') ? singleFeature : undefined,
    testRatio,
    seed,
    missingPolicy
  };

  try {
    const result = await trainModel(params);
    showAlert(`Trained ${result.modelName} successfully!`, 'success');

    // Update model status chip
    const chipModel = document.getElementById('chip-model');
    if (chipModel) {
      chipModel.textContent = `Model: ${result.modelName} (${result.model})`;
      chipModel.className = 'chip chip-green';
    }

    if (onModelTrainedCallback) {
      onModelTrainedCallback(result);
    }
  } catch (err) {
    // Handled by api.js
  }
}
