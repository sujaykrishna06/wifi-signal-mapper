#include "mapserver.h"
#include "mapstorage.h"
#include "mapscan.h"

WebServerManager webServerMgr;

static const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>WiFi Signal Mapper</title>
<style>
  :root {
    --bg: #0b0f19;
    --card: #151d30;
    --card-border: rgba(255, 255, 255, 0.08);
    --text-main: #f8fafc;
    --text-muted: #94a3b8;
    --accent: #6366f1;
    --accent-hover: #4f46e5;
    --green: #10b981;
    --amber: #f59e0b;
    --red: #ef4444;
    --font: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, Helvetica, Arial, sans-serif;
  }
  * { box-sizing: border-box; margin: 0; padding: 0; font-family: var(--font); }
  body {
    background-color: var(--bg);
    color: var(--text-main);
    min-height: 100vh;
    padding: 1rem;
  }
  .container { max-width: 900px; margin: 0 auto; }
  header {
    display: flex;
    justify-content: space-between;
    align-items: center;
    flex-wrap: wrap;
    gap: 1rem;
    padding: 1rem 0 1.5rem;
    border-bottom: 1px solid var(--card-border);
    margin-bottom: 1.5rem;
  }
  .brand { display: flex; align-items: center; gap: 0.75rem; }
  .brand-icon {
    width: 40px; height: 40px;
    background: linear-gradient(135deg, #6366f1, #06b6d4);
    border-radius: 10px;
    display: flex;
    align-items: center;
    justify-content: center;
  }
  .brand h1 { font-size: 1.35rem; font-weight: 700; letter-spacing: -0.5px; }
  .brand p { font-size: 0.8rem; color: var(--text-muted); }
  .actions { display: flex; gap: 0.5rem; align-items: center; }
  button {
    background: var(--card);
    color: var(--text-main);
    border: 1px solid var(--card-border);
    padding: 0.55rem 0.95rem;
    border-radius: 8px;
    font-size: 0.85rem;
    font-weight: 600;
    cursor: pointer;
    display: inline-flex;
    align-items: center;
    gap: 0.4rem;
    transition: all 0.2s ease;
  }
  button:hover { background: rgba(255, 255, 255, 0.08); border-color: rgba(255,255,255,0.2); }
  button.primary { background: var(--accent); border-color: transparent; }
  button.primary:hover { background: var(--accent-hover); }
  button.danger { background: rgba(239, 68, 68, 0.15); color: #fca5a5; border-color: rgba(239, 68, 68, 0.3); }
  button.danger:hover { background: rgba(239, 68, 68, 0.3); }

  .stats-grid {
    display: grid;
    grid-template-columns: repeat(auto-fit, minmax(180px, 1fr));
    gap: 1rem;
    margin-bottom: 1.5rem;
  }
  .stat-card {
    background: var(--card);
    border: 1px solid var(--card-border);
    padding: 1rem;
    border-radius: 12px;
    box-shadow: 0 4px 12px rgba(0,0,0,0.25);
  }
  .stat-label { font-size: 0.75rem; color: var(--text-muted); text-transform: uppercase; font-weight: 600; }
  .stat-value { font-size: 1.5rem; font-weight: 700; margin-top: 0.25rem; }

  .section-card {
    background: var(--card);
    border: 1px solid var(--card-border);
    border-radius: 12px;
    padding: 1.25rem;
    margin-bottom: 1.5rem;
    box-shadow: 0 4px 12px rgba(0,0,0,0.25);
  }
  .section-title {
    font-size: 1rem;
    font-weight: 600;
    margin-bottom: 1rem;
    display: flex;
    justify-content: space-between;
    align-items: center;
  }

  /* Chart Styles */
  .chart-container {
    display: flex;
    flex-direction: column;
    gap: 0.85rem;
    margin-top: 0.5rem;
  }
  .bar-item {
    display: grid;
    grid-template-columns: 140px 1fr 70px;
    align-items: center;
    gap: 0.75rem;
  }
  @media(max-width: 540px) {
    .bar-item { grid-template-columns: 100px 1fr 60px; font-size: 0.8rem; }
  }
  .bar-label { font-size: 0.85rem; font-weight: 500; overflow: hidden; text-overflow: ellipsis; white-space: nowrap; }
  .bar-track {
    background: rgba(255, 255, 255, 0.05);
    border-radius: 6px;
    height: 22px;
    position: relative;
    overflow: hidden;
  }
  .bar-fill {
    height: 100%;
    border-radius: 6px;
    transition: width 0.4s ease;
  }
  .bar-val { font-size: 0.85rem; font-weight: 700; text-align: right; }

  /* Table Styles */
  .table-responsive { width: 100%; overflow-x: auto; }
  table { width: 100%; border-collapse: collapse; text-align: left; font-size: 0.85rem; }
  th, td { padding: 0.75rem 0.6rem; border-bottom: 1px solid var(--card-border); }
  th { color: var(--text-muted); font-weight: 600; font-size: 0.75rem; text-transform: uppercase; }
  tr:hover td { background: rgba(255, 255, 255, 0.02); }

  .badge {
    display: inline-block;
    padding: 0.2rem 0.5rem;
    border-radius: 9999px;
    font-size: 0.7rem;
    font-weight: 700;
    text-transform: uppercase;
  }
  .badge-excellent { background: rgba(16, 185, 129, 0.18); color: #34d399; }
  .badge-good { background: rgba(59, 130, 246, 0.18); color: #60a5fa; }
  .badge-weak { background: rgba(245, 158, 11, 0.18); color: #fbbf24; }
  .badge-dead { background: rgba(239, 68, 68, 0.18); color: #f87171; }

  .empty-state {
    text-align: center;
    padding: 2.5rem 1rem;
    color: var(--text-muted);
  }
  .empty-state svg { width: 48px; height: 48px; stroke: var(--text-muted); opacity: 0.5; margin-bottom: 0.75rem; }

  .legend {
    display: flex;
    gap: 1rem;
    font-size: 0.75rem;
    color: var(--text-muted);
    flex-wrap: wrap;
    margin-top: 0.75rem;
  }
  .legend-item { display: flex; align-items: center; gap: 0.35rem; }
  .legend-dot { width: 10px; height: 10px; border-radius: 3px; }
  .dot-green { background: var(--green); }
  .dot-amber { background: var(--amber); }
  .dot-red { background: var(--red); }
</style>
</head>
<body>
<div class="container">
  <header>
    <div class="brand">
      <div class="brand-icon">
        <svg width="22" height="22" viewBox="0 0 24 24" fill="none" stroke="white" stroke-width="2.5" stroke-linecap="round" stroke-linejoin="round">
          <path d="M5 12.55a11 11 0 0 1 14.08 0"></path>
          <path d="M1.42 9a16 16 0 0 1 21.16 0"></path>
          <path d="M8.53 16.11a6 6 0 0 1 6.95 0"></path>
          <line x1="12" y1="20" x2="12.01" y2="20"></line>
        </svg>
      </div>
      <div>
        <h1>WiFi Signal Mapper</h1>
        <p>Handheld ESP32 Coverage Survey</p>
      </div>
    </div>
    <div class="actions">
      <button onclick="fetchReadings()">
        <svg width="14" height="14" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M21.5 2v6h-6M21.34 15.57a10 10 0 1 1-.57-8.38l5.67-5.67"/></svg>
        Refresh
      </button>
      <button class="primary" onclick="downloadCSV()">
        <svg width="14" height="14" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M21 15v4a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2v-4"/><polyline points="7 10 12 15 17 10"/><line x1="12" y1="15" x2="12" y2="3"/></svg>
        Download CSV
      </button>
      <button class="danger" onclick="clearData()">Clear</button>
    </div>
  </header>

  <div class="stats-grid">
    <div class="stat-card">
      <div class="stat-label">Total Spots</div>
      <div class="stat-value" id="stat-total">0</div>
    </div>
    <div class="stat-card">
      <div class="stat-label">Strongest Spot</div>
      <div class="stat-value" id="stat-max" style="color: var(--green);">--</div>
    </div>
    <div class="stat-card">
      <div class="stat-label">Weakest Spot</div>
      <div class="stat-value" id="stat-min" style="color: var(--red);">--</div>
    </div>
    <div class="stat-card">
      <div class="stat-label">Avg Signal</div>
      <div class="stat-value" id="stat-avg">--</div>
    </div>
  </div>

  <div class="section-card">
    <div class="section-title">
      <span>Coverage Signal Strength Bar Chart</span>
    </div>
    <div id="chart-area">
      <div class="empty-state">
        <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><circle cx="12" cy="12" r="10"/><line x1="12" y1="8" x2="12" y2="12"/><line x1="12" y1="16" x2="12.01" y2="16"/></svg>
        <p>No survey readings recorded yet.<br>Use Hunt Mode on device to save spots.</p>
      </div>
    </div>
    <div class="legend" id="chart-legend" style="display: none;">
      <div class="legend-item"><div class="legend-dot dot-green"></div> Strong (> -60 dBm)</div>
      <div class="legend-item"><div class="legend-dot dot-amber"></div> Medium (-60 to -75 dBm)</div>
      <div class="legend-item"><div class="legend-dot dot-red"></div> Weak (< -75 dBm)</div>
    </div>
  </div>

  <div class="section-card">
    <div class="section-title">
      <span>Survey Logs</span>
    </div>
    <div class="table-responsive">
      <table>
        <thead>
          <tr>
            <th>#</th>
            <th>Spot Label</th>
            <th>Network (SSID)</th>
            <th>BSSID</th>
            <th>RSSI</th>
            <th>Quality</th>
            <th>Time (s)</th>
          </tr>
        </thead>
        <tbody id="table-body">
          <tr><td colspan="7" class="empty-state">No records available</td></tr>
        </tbody>
      </table>
    </div>
  </div>
</div>

<script>
let currentReadings = [];

function getQualityBadge(rssi) {
  if (rssi >= -50) return '<span class="badge badge-excellent">Excellent</span>';
  if (rssi >= -65) return '<span class="badge badge-good">Good</span>';
  if (rssi >= -80) return '<span class="badge badge-weak">Weak</span>';
  return '<span class="badge badge-dead">Dead</span>';
}

function getBarColor(rssi) {
  if (rssi > -60) return 'var(--green)';
  if (rssi >= -75) return 'var(--amber)';
  return 'var(--red)';
}

function renderUI(readings) {
  currentReadings = readings || [];
  
  // Stats
  document.getElementById('stat-total').innerText = currentReadings.length;
  if (currentReadings.length > 0) {
    let maxRssi = -999, minRssi = 999, sum = 0;
    currentReadings.forEach(r => {
      if (r.rssi > maxRssi) maxRssi = r.rssi;
      if (r.rssi < minRssi) minRssi = r.rssi;
      sum += r.rssi;
    });
    document.getElementById('stat-max').innerText = maxRssi + " dBm";
    document.getElementById('stat-min').innerText = minRssi + " dBm";
    document.getElementById('stat-avg').innerText = Math.round(sum / currentReadings.length) + " dBm";
  } else {
    document.getElementById('stat-max').innerText = "--";
    document.getElementById('stat-min').innerText = "--";
    document.getElementById('stat-avg').innerText = "--";
  }

  // Chart
  const chartArea = document.getElementById('chart-area');
  const chartLegend = document.getElementById('chart-legend');
  if (currentReadings.length === 0) {
    chartArea.innerHTML = `
      <div class="empty-state">
        <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><circle cx="12" cy="12" r="10"/><line x1="12" y1="8" x2="12" y2="12"/><line x1="12" y1="16" x2="12.01" y2="16"/></svg>
        <p>No survey readings recorded yet.<br>Use Hunt Mode on device to save spots.</p>
      </div>`;
    chartLegend.style.display = 'none';
  } else {
    chartLegend.style.display = 'flex';
    let chartHtml = '<div class="chart-container">';
    currentReadings.forEach(r => {
      // Map RSSI (-95 to -30) to percentage (5% to 100%)
      let pct = Math.min(100, Math.max(5, Math.round(((r.rssi + 95) / 65) * 100)));
      let color = getBarColor(r.rssi);
      chartHtml += `
        <div class="bar-item">
          <div class="bar-label" title="${r.label}">${r.label}</div>
          <div class="bar-track">
            <div class="bar-fill" style="width: ${pct}%; background: ${color};"></div>
          </div>
          <div class="bar-val" style="color: ${color};">${r.rssi} dBm</div>
        </div>`;
    });
    chartHtml += '</div>';
    chartArea.innerHTML = chartHtml;
  }

  // Table
  const tbody = document.getElementById('table-body');
  if (currentReadings.length === 0) {
    tbody.innerHTML = '<tr><td colspan="7" class="empty-state">No records available</td></tr>';
  } else {
    let tableHtml = '';
    currentReadings.forEach((r, idx) => {
      let seconds = Math.round(r.timestamp / 1000);
      tableHtml += `
        <tr>
          <td>${idx + 1}</td>
          <td><strong>${r.label}</strong></td>
          <td>${r.ssid || 'Unknown'}</td>
          <td><code>${r.bssid || '--'}</code></td>
          <td><strong>${r.rssi} dBm</strong></td>
          <td>${getQualityBadge(r.rssi)}</td>
          <td>${seconds}s</td>
        </tr>`;
    });
    tbody.innerHTML = tableHtml;
  }
}

function fetchReadings() {
  fetch('/api/readings')
    .then(res => res.json())
    .then(data => { renderUI(data); })
    .catch(err => { console.error('Fetch error:', err); });
}

function downloadCSV() {
  if (currentReadings.length === 0) {
    alert('No data to export!');
    return;
  }
  let csv = 'Spot Label,SSID,BSSID,RSSI (dBm),Timestamp (ms)\n';
  currentReadings.forEach(r => {
    let cleanLabel = (r.label || '').replace(/"/g, '""');
    let cleanSSID = (r.ssid || '').replace(/"/g, '""');
    csv += `"${cleanLabel}","${cleanSSID}","${r.bssid}",${r.rssi},${r.timestamp}\n`;
  });

  const blob = new Blob([csv], { type: 'text/csv;charset=utf-8;' });
  const url = URL.createObjectURL(blob);
  const link = document.createElement('a');
  link.setAttribute('href', url);
  link.setAttribute('download', `wifi_survey_${Date.now()}.csv`);
  document.body.appendChild(link);
  link.click();
  document.body.removeChild(link);
}

function clearData() {
  if (!confirm('Are you sure you want to clear all survey readings?')) return;
  fetch('/api/clear', { method: 'POST' })
    .then(() => { fetchReadings(); })
    .catch(err => { console.error(err); });
}

// Auto-refresh every 5 seconds
fetchReadings();
setInterval(fetchReadings, 5000);
</script>
</body>
</html>
)rawliteral";

WebServerManager::WebServerManager() : server(80) {}

void WebServerManager::begin() {
    // Setup SoftAP
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAP(SOFTAP_SSID);

    Serial.printf("[AP] SoftAP Started! SSID: %s, IP: %s\n",
                  SOFTAP_SSID, WiFi.softAPIP().toString().c_str());

    // Register HTTP routes
    server.on("/", HTTP_GET, [this]() { handleRoot(); });
    server.on("/api/readings", HTTP_GET, [this]() { handleApiReadings(); });
    server.on("/api/clear", HTTP_POST, [this]() { handleApiClear(); });
    server.on("/api/clear", HTTP_GET, [this]() { handleApiClear(); });
    server.on("/api/status", HTTP_GET, [this]() { handleApiStatus(); });
    server.onNotFound([this]() { handleNotFound(); });

    server.begin();
    Serial.println("[HTTP] WebServer started on port 80.");
}

void WebServerManager::update() {
    server.handleClient();
}

void WebServerManager::handleRoot() {
    server.send_P(200, "text/html", INDEX_HTML);
}

String WebServerManager::serializeReadingsJson() {
    uint16_t count = storage.getCount();

    DynamicJsonDocument doc(count * 160 + 256);
    JsonArray array = doc.to<JsonArray>();

    for (uint16_t i = 0; i < count; i++) {
        const SavedReading* r = storage.getReading(i);
        if (r) {
            JsonObject obj = array.createNestedObject();
            obj["label"] = r->label;
            obj["ssid"] = r->ssid;
            obj["bssid"] = r->bssid;
            obj["rssi"] = r->rssi;
            obj["timestamp"] = r->timestamp;
        }
    }

    String response;
    serializeJson(doc, response);
    return response;
}

void WebServerManager::handleApiReadings() {
    server.sendHeader("Access-Control-Allow-Origin", "*");
    server.send(200, "application/json", serializeReadingsJson());
}

void WebServerManager::handleApiClear() {
    storage.clearAll();
    server.sendHeader("Access-Control-Allow-Origin", "*");
    server.send(200, "application/json", "{\"status\":\"cleared\"}");
    Serial.println("[HTTP] Cleared readings via web API.");
}

void WebServerManager::handleApiStatus() {
    DynamicJsonDocument doc(256);
    doc["count"] = storage.getCount();
    doc["max"] = MAX_SAVED_READINGS;
    doc["freeHeap"] = ESP.getFreeHeap();
    doc["uptime"] = millis();
    doc["lockedBSSID"] = wifiScanner.getHuntBSSID();
    doc["huntRSSI"] = wifiScanner.getSmoothedRSSI();

    String response;
    serializeJson(doc, response);
    server.sendHeader("Access-Control-Allow-Origin", "*");
    server.send(200, "application/json", response);
}

void WebServerManager::handleNotFound() {
    server.send(404, "text/plain", "404: Not Found");
}
