#!/usr/bin/env bash
set -e
mkdir -p "$(dirname "$0")/../models"
cd "$(dirname "$0")/../models"

if [ ! -d "Elderly-Fall-Detection-using-AI-SisFall-Dataset-" ]; then
  git clone https://github.com/Sibonile7/Elderly-Fall-Detection-using-AI-SisFall-Dataset-.git
else
  echo "SisFall repo already present"
fi

if [ ! -d "Final-Project-using-Microcontroller" ]; then
  git clone https://github.com/rizalnoviandy2195/Final-Project-using-Microcontroller.git
else
  echo "Microcontroller repo already present"
fi

echo "Done. Adapt import paths in backend/app/models/model_wrapper.py if needed."
