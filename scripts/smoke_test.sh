#!/usr/bin/env bash
# PredictLib Smoke Test Script
set -e
export PATH="/usr/bin:/bin:$PATH"

HOST="127.0.0.1"
PORT="${1:-8080}"
BASE_URL="http://${HOST}:${PORT}"

echo "=== 1. Health Check ==="
curl -s -f "${BASE_URL}/api/health" | grep -q '"status":"ok"'
echo "Health OK"

echo "=== 2. Upload Dataset ==="
UPLOAD_PAYLOAD='{"fileName":"salary.csv","content":"YearsExperience,Salary\n1.1,39343\n1.3,46205\n1.5,37731\n2.0,43525\n2.2,39891\n2.9,56642\n3.0,60150\n3.2,54445\n3.2,64445\n3.7,57189\n3.9,63218\n4.0,55794\n4.0,56957\n4.1,57081\n4.5,61111\n4.9,67938\n5.1,66029\n5.3,83088\n5.9,81363\n6.0,93940\n6.8,91738\n7.1,98273\n7.9,101302\n8.2,113812\n8.7,109431\n9.0,105582\n9.5,116969\n9.6,112635\n10.3,122391\n10.5,121872"}'
UPLOAD_RESP=$(curl -s -X POST -H "Content-Type: application/json" -d "${UPLOAD_PAYLOAD}" "${BASE_URL}/api/dataset/upload")
echo "${UPLOAD_RESP}" | grep -q '"rows":30'
echo "Upload OK"

echo "=== 3. Select Target and Feature ==="
SELECT_PAYLOAD='{"target":"Salary","features":["YearsExperience"]}'
SELECT_RESP=$(curl -s -X POST -H "Content-Type: application/json" -d "${SELECT_PAYLOAD}" "${BASE_URL}/api/dataset/select")
echo "${SELECT_RESP}" | grep -q '"rowsWithMissingTarget":0'
echo "Select OK"

echo "=== 4. Train Model ==="
TRAIN_PAYLOAD='{"model":"simple","feature":"YearsExperience","testRatio":0.2,"seed":42,"missingPolicy":"drop"}'
TRAIN_RESP=$(curl -s -X POST -H "Content-Type: application/json" -d "${TRAIN_PAYLOAD}" "${BASE_URL}/api/model/train")
echo "${TRAIN_RESP}" | grep -q '"model":"simple"'
echo "Train OK"

echo "=== 5. Predict Observation ==="
PREDICT_PAYLOAD='{"values":{"YearsExperience":5.0}}'
PREDICT_RESP=$(curl -s -X POST -H "Content-Type: application/json" -d "${PREDICT_PAYLOAD}" "${BASE_URL}/api/model/predict")
echo "${PREDICT_RESP}" | grep -q '"prediction":'
echo "Predict OK"

echo "=== ALL SMOKE TESTS PASSED SUCCESSFULLY! ==="
