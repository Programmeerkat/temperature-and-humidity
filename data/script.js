const READING_INTERVAL_MS = 5000;
const HISTORY_INTERVAL_MS = 60000;

function formatValue(value, unit, decimals) {
  return value === null || value === undefined ? "--" + unit : value.toFixed(decimals) + unit;
}

function updateReadout() {
  fetch("/api")
    .then((res) => res.json())
    .then((data) => {
      document.getElementById("temp-value").textContent = formatValue(data.temperature, "\u00b0C", 1);
      document.getElementById("humidity-value").textContent = formatValue(data.humidity, "%", 1);
    })
    .catch((err) => console.error("Failed to fetch /api", err));
}

// Draws a simple auto-scaled line chart; null entries mean "no data yet" and are skipped.
function drawChart(canvas, values, unit) {
  const ctx = canvas.getContext("2d");
  const width = canvas.width;
  const height = canvas.height;
  const paddingLeft = 40;
  const paddingRight = 10;
  const paddingTop = 15;
  const paddingBottom = 10;

  ctx.clearRect(0, 0, width, height);

  const points = values.filter((v) => v !== null);
  if (points.length < 2) {
    ctx.fillStyle = "#888";
    ctx.font = "14px Arial";
    ctx.fillText("Not enough data yet", paddingLeft, height / 2);
    return;
  }

  const min = Math.min(...points);
  const max = Math.max(...points);
  const range = max - min || 1;
  const usableWidth = width - paddingLeft - paddingRight;
  const usableHeight = height - paddingTop - paddingBottom;

  ctx.strokeStyle = "#ccc";
  ctx.lineWidth = 1;
  ctx.strokeRect(paddingLeft, paddingTop, usableWidth, usableHeight);

  ctx.beginPath();
  ctx.strokeStyle = "#2b7de9";
  ctx.lineWidth = 2;
  let started = false;

  values.forEach((v, i) => {
    if (v === null) return;
    const x = paddingLeft + (i / (values.length - 1)) * usableWidth;
    const y = paddingTop + usableHeight - ((v - min) / range) * usableHeight;
    if (!started) {
      ctx.moveTo(x, y);
      started = true;
    } else {
      ctx.lineTo(x, y);
    }
  });
  ctx.stroke();

  ctx.fillStyle = "#333";
  ctx.font = "12px Arial";
  ctx.fillText(max.toFixed(1) + unit, 2, paddingTop + 10);
  ctx.fillText(min.toFixed(1) + unit, 2, height - paddingBottom);
}

function updateHistory() {
  fetch("/api/history")
    .then((res) => res.json())
    .then((data) => {
      drawChart(document.getElementById("tempChart"), data.temperature, "\u00b0C");
      drawChart(document.getElementById("humidityChart"), data.humidity, "%");
    })
    .catch((err) => console.error("Failed to fetch /api/history", err));
}

updateReadout();
updateHistory();
setInterval(updateReadout, READING_INTERVAL_MS);
setInterval(updateHistory, HISTORY_INTERVAL_MS);
