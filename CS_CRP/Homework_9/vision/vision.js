const labels = ["cardboard", "glass", "metal", "paper", "plastic", "trash"];
const descriptions = {
  cardboard: "Looks like cardboard. Keep it dry and check whether your local collection accepts it.",
  glass: "Looks like glass. Handle carefully and follow local guidance for broken glass.",
  metal: "Looks like metal. Check whether your local service accepts this type of metal packaging.",
  paper: "Looks like paper. Clean, dry paper is generally easier to recycle.",
  plastic: "Looks like plastic. Different plastic types are treated differently by local services.",
  trash: "The model places this in its general trash category. Check local disposal guidance."
};
const input = document.getElementById("imageInput");
const preview = document.getElementById("preview");
const previewWrap = document.getElementById("previewWrap");
const predictBtn = document.getElementById("predictBtn");
const statusEl = document.getElementById("status");
const result = document.getElementById("result");
const metricsEl = document.getElementById("metrics");
let session = null;
let selectedFile = null;

async function loadModel() {
  try {
    if (!window.ort) throw new Error("ONNX Runtime could not load. Check your internet connection and refresh.");
    ort.env.wasm.wasmPaths = "https://cdn.jsdelivr.net/npm/onnxruntime-web@1.20.1/dist/";
    session = await ort.InferenceSession.create("/vision/model/waste-classifier.onnx", {
      executionProviders: ["wasm"],
      graphOptimizationLevel: "all"
    });
    statusEl.textContent = "Model ready. Choose a photo to begin.";
    predictBtn.disabled = !selectedFile;
    try {
      const response = await fetch("/vision/model/metrics.json");
      if (response.ok) {
        const m = await response.json();
        const size = (m.model_size_bytes / 1048576).toFixed(2);
        metricsEl.textContent = `Held-out test accuracy: ${(m.test_accuracy * 100).toFixed(1)}% · Model size: ${size} MB · Test images: ${m.test_images}`;
      }
    } catch (_) {}
  } catch (error) {
    statusEl.textContent = "The trained model is not available yet: " + error.message;
    metricsEl.textContent = "The training workflow must finish and publish the ONNX model before predictions can run.";
  }
}

input.addEventListener("change", () => {
  selectedFile = input.files && input.files[0] ? input.files[0] : null;
  result.hidden = true;
  if (!selectedFile) {
    previewWrap.hidden = true;
    predictBtn.disabled = true;
    return;
  }
  if (!selectedFile.type.startsWith("image/")) {
    statusEl.textContent = "Please choose a JPG, PNG or WEBP image.";
    selectedFile = null;
    input.value = "";
    return;
  }
  preview.src = URL.createObjectURL(selectedFile);
  previewWrap.hidden = false;
  predictBtn.disabled = !session;
  if (session) statusEl.textContent = "Image selected. Ready to analyze.";
});

document.getElementById("clearBtn").addEventListener("click", () => {
  selectedFile = null;
  input.value = "";
  preview.removeAttribute("src");
  previewWrap.hidden = true;
  result.hidden = true;
  predictBtn.disabled = true;
  statusEl.textContent = session ? "Choose another image." : "Waiting for the model…";
});

function softmax(values) {
  const max = Math.max(...values);
  const exps = values.map(v => Math.exp(v - max));
  const total = exps.reduce((a, b) => a + b, 0);
  return exps.map(v => v / total);
}

async function makeTensor(file) {
  const bitmap = await createImageBitmap(file);
  const scale = 180 / Math.min(bitmap.width, bitmap.height);
  const resizedWidth = bitmap.width * scale;
  const resizedHeight = bitmap.height * scale;
  const cropX = (resizedWidth - 160) / 2;
  const cropY = (resizedHeight - 160) / 2;
  const sourceX = cropX / scale;
  const sourceY = cropY / scale;
  const sourceWidth = 160 / scale;
  const sourceHeight = 160 / scale;
  const canvas = document.createElement("canvas");
  canvas.width = 160;
  canvas.height = 160;
  const ctx = canvas.getContext("2d", { willReadFrequently: true });
  ctx.drawImage(bitmap, sourceX, sourceY, sourceWidth, sourceHeight, 0, 0, 160, 160);
  bitmap.close();
  const pixels = ctx.getImageData(0, 0, 160, 160).data;
  const data = new Float32Array(3 * 160 * 160);
  const mean = [0.485, 0.456, 0.406];
  const std = [0.229, 0.224, 0.225];
  for (let i = 0; i < 160 * 160; i++) {
    data[i] = ((pixels[i * 4] / 255) - mean[0]) / std[0];
    data[160 * 160 + i] = ((pixels[i * 4 + 1] / 255) - mean[1]) / std[1];
    data[2 * 160 * 160 + i] = ((pixels[i * 4 + 2] / 255) - mean[2]) / std[2];
  }
  return new ort.Tensor("float32", data, [1, 3, 160, 160]);
}

predictBtn.addEventListener("click", async () => {
  if (!session || !selectedFile) return;
  predictBtn.disabled = true;
  result.hidden = true;
  statusEl.textContent = "Analyzing locally in your browser…";
  try {
    const tensor = await makeTensor(selectedFile);
    const feeds = { [session.inputNames[0]]: tensor };
    const output = await session.run(feeds);
    const scores = softmax(Array.from(output[session.outputNames[0]].data));
    const ranked = labels.map((label, i) => ({ label, score: scores[i] })).sort((a, b) => b.score - a.score);
    const best = ranked[0];
    document.getElementById("prediction").textContent = best.label[0].toUpperCase() + best.label.slice(1);
    document.getElementById("confidence").textContent = `Model confidence: ${(best.score * 100).toFixed(1)}% (not a guarantee of correctness)`;
    document.getElementById("guidance").textContent = descriptions[best.label];
    const bars = document.getElementById("bars");
    bars.replaceChildren();
    ranked.forEach(item => {
      const row = document.createElement("div");
      row.className = "bar-row";
      const name = document.createElement("span");
      name.textContent = item.label;
      const track = document.createElement("div");
      track.className = "bar-track";
      const fill = document.createElement("div");
      fill.className = "bar-fill";
      fill.style.width = `${item.score * 100}%`;
      track.append(fill);
      const value = document.createElement("span");
      value.className = "bar-value";
      value.textContent = `${(item.score * 100).toFixed(1)}%`;
      row.append(name, track, value);
      bars.append(row);
    });
    result.hidden = false;
    statusEl.textContent = "Done. The image was analyzed on this device.";
  } catch (error) {
    statusEl.textContent = "Could not analyze this image: " + error.message;
  } finally {
    predictBtn.disabled = !session || !selectedFile;
  }
});

loadModel();