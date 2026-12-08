# Homework 9 + 10 + 11 — Flask, Embedded Systems and Computer Vision

## Project overview
A Flask website with five destinations:
- `/` — home page
- `/game/` — Homework 6 game
- `/portfolio/` — Homework 8 portfolio
- `/api` — TVmaze-powered Screen Universe page
- `/embedded/` — Homework 10 ESP32 I2C Smart Room Monitor
- `/vision/` — Homework 11 Smart Waste Sorter, with client-side image classification

## Homework 11 — Smart Waste Sorter
The project classifies a photo into one of six TrashNet material categories: cardboard, glass, metal, paper, plastic, or trash. It is intended as a recycling-awareness helper, not a guarantee of local recycling acceptance.

### Data and training
- Dataset: [TrashNet by Gary Thung and Mindy Yang](https://github.com/garythung/trashnet), 2,527 labeled images across six classes.
- Training: a MobileNetV3-Small ImageNet-pretrained backbone with a newly trained classification head; deterministic 80/20 train/test split.
- Training script: `vision/train.py`.
- Automation: `.github/workflows/train-vision-model.yml` downloads the dataset, trains the classifier, exports ONNX, checks that the model is below 50 MB, records test accuracy, and commits the model artifact.
- Model file: `vision/model/waste-classifier.onnx`; test metrics: `vision/model/metrics.json`.
- Browser inference: ONNX Runtime Web. The image is processed locally in the browser; the prediction page does not upload the selected image to the Flask server or call a cloud prediction API.
- The model is trained on TrashNet's mostly clean-background object photos. Real-world lighting, clutter, mixed materials, and different local waste practices can reduce accuracy. Always check local recycling guidance.

### Model size and results
A completed six-epoch training run on the stratified 20% held-out test split measured **81.42% test accuracy** (2,527-image TrashNet dataset) and exported a **5.82 MB ONNX model**, below the 50 MB limit. These are held-out test results, not training accuracy. The workflow also writes the full confusion matrix and measured model size to `vision/model/metrics.json`.

### AI and tools
OpenAI ChatGPT assisted with project planning, code, documentation, and integration. GitHub Actions runs the repeatable training/export pipeline. PyTorch/Torchvision train the model, and ONNX Runtime Web runs it in the browser.

### Run locally
```bash
python -m venv .venv
# Windows: .venv\\Scripts\\activate
# macOS/Linux: source .venv/bin/activate
pip install -r requirements.txt
python app.py
```
Open http://127.0.0.1:5000.

## Homework 10 — I2C Smart Room Monitor
Files are in `embedded/`: `plan.txt`, `diagram.json`, `sketch.ino`, `libraries.txt`, and `index.html`.
The ESP32 shares GPIO 21 (SDA) and GPIO 22 (SCL). LCD1602 is 0x27, OLED is 0x3C, DS1307 is 0x68, and MPU6050 is configured as 0x69 (AD0 connected to 3.3V).

## Homework 9 API
The API page uses the free public TVmaze show-search endpoint:
`https://api.tvmaze.com/search/shows?q=adventure`.
