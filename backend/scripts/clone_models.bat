@echo off
REM Clone the two model repositories into backend/models
mkdir "%~dp0..\models" 2>nul
cd "%~dp0..\models"

if exist "Elderly-Fall-Detection-using-AI-SisFall-Dataset-" (
  echo SisFall repo already present
) else (
  git clone https://github.com/Sibonile7/Elderly-Fall-Detection-using-AI-SisFall-Dataset-.git
)

if exist "Final-Project-using-Microcontroller" (
  echo Microcontroller repo already present
) else (
  git clone https://github.com/rizalnoviandy2195/Final-Project-using-Microcontroller.git
)

echo Done. You may need to adapt model import paths in backend/app/models/model_wrapper.py
