# Homework 9 + Homework 10 — Flask Server and Embedded Project

## Project overview
A Flask backend serving five pages:
- `/` — home page with four destination buttons
- `/game` — Homework 6 game
- `/portfolio` — Homework 8 portfolio
- `/api` — Screen Universe, a live-data discovery page using the free TVmaze API
- `/embedded` — Homework 10 I2C Smart Room Monitor project information and Wokwi launch link

## Run locally
```bash
python -m venv .venv
# Windows: .venv\\Scripts\\activate
# macOS/Linux: source .venv/bin/activate
pip install -r requirements.txt
python app.py
```
Open http://127.0.0.1:5000.

## Deploy on Vercel
The Vercel project root is `CS_CRP/Homework_9`. The GitHub main branch is connected for automatic redeployment. No API key or environment variable is required for the TVmaze API.

## Homework 10 — I2C Smart Room Monitor
The embedded project files are in `embedded/`:
- `plan.txt`: project plan, parts, pin table and milestones
- `diagram.json`: ESP32 and four shared I2C devices
- `sketch.ino`: I2C scanner, address-clash solution, MPU6050 tilt reader, OLED graph, DS1307 clock and Serial Monitor diagnostics
- `libraries.txt`: Arduino libraries for Wokwi
- `index.html`: website page at `/embedded/`

I2C address map:
- LCD1602: 0x27
- SSD1306 OLED: 0x3C
- DS1307 RTC: 0x68
- MPU6050: 0x69 (AD0 connected to 3.3V)

All devices share GPIO 21 (SDA) and GPIO 22 (SCL). The Wokwi project must still be saved in the student's Wokwi account, tested from a fresh page load, and shared publicly. Add the resulting share URL and a genuine screenshot of the running simulation to the embedded page before final submission.

## Homework 9 API idea
The API page uses TVmaze's public show-search endpoint:
`https://api.tvmaze.com/search/shows?q=adventure`.
It is free, requires no API key, and returns show data that the page displays as a poster-style discovery wall.
