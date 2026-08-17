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

function timeLabels(values) {
  const now = Date.now();
  return values.map((_value, index) => {
    const stamp = new Date(now - (values.length - 1 - index) * 60000);
    return String(stamp.getHours()).padStart(2, "0") + ":" + String(stamp.getMinutes()).padStart(2, "0");
  });
}

// Chart instances by canvas id; a canvas can only ever host one chart.
const charts = {};

function drawChart(canvas, values, unit, minSpan) {
  const existing = charts[canvas.id];
  if (existing) {
    existing.data.labels = timeLabels(values);
    existing.data.datasets[0].data = values;
    existing.update();
    return;
  }

  charts[canvas.id] = new Chart(
    canvas,
    {
      type: 'line',
      data: {
        labels: timeLabels(values),
        datasets: [{
          data: values,
          borderColor: 'red',
          pointRadius: 0
        }]
      },
      options: {
        plugins: {
          legend: {
            display: false
          },
          tooltip: {
            callbacks: {
              label: (item) => item.formattedValue + unit
            }
          }
        },
        interaction: {
          mode: 'index',
          intersect: false
        },
        scales: {
          x: {
            afterBuildTicks: (axis) => {
              axis.ticks = axis.ticks.filter((tick) => {
                const label = axis.chart.data.labels[tick.value];
                return label && label.endsWith(":00") && Number(label.slice(0, 2)) % 2 === 0;
              });
            },
            ticks: {
              autoSkip: false,
              maxRotation: 0
            }
          },
          y: {
            afterDataLimits: (axis) => {
              const padding = (minSpan - (axis.max - axis.min)) / 2;
              if (padding > 0) {
                axis.min -= padding;
                axis.max += padding;
              }
              axis.min = Math.floor(axis.min);
              axis.max = Math.ceil(axis.max);
            },
            afterBuildTicks: (axis) => {
              axis.ticks = axis.ticks.filter((tick) => Number.isInteger(tick.value));
            },
            ticks: {
              callback: (value) => value + unit
            }
          }
        }
      }
    }
  );
}

function updateHistory() {
  fetch("/api/history")
    .then((res) => res.json())
    .then((data) => {
      drawChart(document.getElementById("tempChart"), data.temperature, "\u00b0C", 5);
      drawChart(document.getElementById("humidityChart"), data.humidity, "%", 5);
    })
    .catch((err) => console.error("Failed to fetch /api/history", err));
}

updateReadout();
updateHistory();
setInterval(updateReadout, READING_INTERVAL_MS);
setInterval(updateHistory, HISTORY_INTERVAL_MS);
