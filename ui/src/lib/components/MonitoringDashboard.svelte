<script lang="ts">
  import { onMount, onDestroy } from 'svelte'
  import { nodeStatus, nodeLogs, clientCount, isConnected, bitrateHistory, addLog } from '../stores/monitoring'
  import { connect, disconnect } from '../services/AstraNodeService'

  // Configuration state
  let bitrateThreshold = 3000 // Kbps
  let bufferWarningLevel = 70 // Percentage
  let autoRefresh = true
  let refreshInterval = 1 // seconds

  // Status indicator colors
  function getStatusColor(status: string | undefined): string {
    switch (status) {
      case 'ONLINE': return '#10b981' // green
      case 'OFFLINE': return '#6b7280' // gray
      case 'ERROR': return '#ef4444' // red
      default: return '#6b7280'
    }
  }

  function getStatusIcon(status: string | undefined): string {
    switch (status) {
      case 'ONLINE': return '●'
      case 'OFFLINE': return '○'
      case 'ERROR': return '⚠'
      default: return '○'
    }
  }

  function getLogLevelClass(level: string): string {
    switch (level) {
      case 'ERROR': return 'log-error'
      case 'WARNING': return 'log-warning'
      case 'INFO': return 'log-info'
      default: return ''
    }
  }

  // Configuration handlers
  function saveConfiguration() {
    // Save to localStorage for persistence
    localStorage.setItem('astra_config', JSON.stringify({
      bitrateThreshold,
      bufferWarningLevel,
      autoRefresh,
      refreshInterval
    }))
    console.log('Configuration saved:', { bitrateThreshold, bufferWarningLevel, autoRefresh, refreshInterval })
  }

  function loadConfiguration() {
    const saved = localStorage.getItem('astra_config')
    if (saved) {
      const config = JSON.parse(saved)
      bitrateThreshold = config.bitrateThreshold ?? 3000
      bufferWarningLevel = config.bufferWarningLevel ?? 70
      autoRefresh = config.autoRefresh ?? true
      refreshInterval = config.refreshInterval ?? 1
    }
  }

  function formatUptime(seconds: number): string {
    const hours = Math.floor(seconds / 3600)
    const mins = Math.floor((seconds % 3600) / 60)
    const secs = seconds % 60
    return `${hours}h ${mins}m ${secs}s`
  }

  function getBufferColor(percent: number): string {
    if (percent < 30) return '#10b981' // green - healthy
    if (percent < 70) return '#f59e0b' // orange - warning
    return '#ef4444' // red - critical
  }

  // Generate SVG path for bitrate trend line
  function generateBitratePath(history: typeof $bitrateHistory): string {
    if (history.length < 2) return ''

    const width = 400
    const height = 150
    const padding = 20

    // Calculate min/max for scaling
    const bitrates = history.map(d => d.bitrate)
    const maxBitrate = Math.max(...bitrates, 5000) // At least 5000 for scale
    const minBitrate = Math.max(0, Math.min(...bitrates) - 500)

    // Scale functions
    const xScale = (index: number) =>
      padding + (index / (history.length - 1)) * (width - 2 * padding)
    const yScale = (bitrate: number) =>
      height - padding - ((bitrate - minBitrate) / (maxBitrate - minBitrate)) * (height - 2 * padding)

    // Build path
    const points = history.map((d, i) => `${xScale(i)},${yScale(d.bitrate)}`)
    return `M ${points.join(' L ')}`
  }

  // Generate Y-axis labels
  function getBitrateAxisLabels(history: typeof $bitrateHistory): number[] {
    if (history.length === 0) return [0, 2000, 4000, 6000]

    const bitrates = history.map(d => d.bitrate)
    const maxBitrate = Math.max(...bitrates, 5000)
    const minBitrate = Math.max(0, Math.min(...bitrates) - 500)

    const step = (maxBitrate - minBitrate) / 3
    return [
      Math.round(minBitrate),
      Math.round(minBitrate + step),
      Math.round(minBitrate + 2 * step),
      Math.round(maxBitrate)
    ]
  }

  // Track last threshold warnings to avoid spam
  let lastBitrateWarning = 0
  let lastBufferWarning = 0

  // Reactive: Monitor bitrate threshold
  $: {
    if ($nodeStatus && $nodeStatus.bitrateKbps > bitrateThreshold) {
      const now = Date.now()
      // Only warn once every 5 seconds to avoid spam
      if (now - lastBitrateWarning > 5000) {
        addLog({
          level: 'WARNING',
          timestamp: new Date().toLocaleTimeString(),
          message: `Bitrate ${$nodeStatus.bitrateKbps} Kbps exceeds threshold of ${bitrateThreshold} Kbps`
        })
        lastBitrateWarning = now
      }
    }
  }

  // Reactive: Monitor buffer warning level
  $: {
    if ($nodeStatus && $nodeStatus.bufferPercent > bufferWarningLevel) {
      const now = Date.now()
      // Only warn once every 10 seconds to avoid spam
      if (now - lastBufferWarning > 10000) {
        addLog({
          level: 'WARNING',
          timestamp: new Date().toLocaleTimeString(),
          message: `Buffer level at ${$nodeStatus.bufferPercent}% - exceeds warning level of ${bufferWarningLevel}%`
        })
        lastBufferWarning = now
      }
    }
  }

  onMount(() => {
    loadConfiguration()
    connect()
  })

  onDestroy(() => {
    disconnect()
  })
</script>

<div class="dashboard">
  <header>
    <h1>Astra Node Monitor</h1>
    <div class="connection-status" class:connected={$isConnected}>
      <span class="indicator">{$isConnected ? '●' : '○'}</span>
      {$isConnected ? 'Connected' : 'Disconnected'}
    </div>
  </header>

  <div class="grid">
    <!-- Node Status Card -->
    <div class="card status-card">
      <h2>Node Status</h2>
      {#if $nodeStatus}
        <div class="status-info">
          <div class="status-badge" style="color: {getStatusColor($nodeStatus.status)}">
            <span class="status-icon">{getStatusIcon($nodeStatus.status)}</span>
            <span class="status-text">{$nodeStatus.status}</span>
          </div>

          <div class="metrics">
            <div class="metric">
              <span class="label">Pipeline</span>
              <span class="value">{$nodeStatus.pipelineState}</span>
            </div>
            <div class="metric">
              <span class="label">Uptime</span>
              <span class="value">{formatUptime($nodeStatus.uptimeSeconds)}</span>
            </div>
            <div class="metric">
              <span class="label">Bitrate</span>
              <span class="value">{$nodeStatus.bitrateKbps.toLocaleString()} Kbps</span>
            </div>
            <div class="metric">
              <span class="label">Data Sent</span>
              <span class="value">{($nodeStatus.totalBytes / 1073741824).toFixed(2)} GB</span>
            </div>
          </div>
        </div>
      {:else}
        <p class="no-data">Waiting for data...</p>
      {/if}
    </div>

    <!-- Client Count Card -->
    <div class="card clients-card">
      <h2>Live Monitors</h2>
      <div class="client-count">
        <span class="count">{$clientCount}</span>
        <span class="label">connected</span>
      </div>
    </div>

    <!-- Buffer Health Card (NEW METRIC) -->
    <div class="card buffer-card">
      <h2>Buffer Health</h2>
      {#if $nodeStatus}
        <div class="buffer-info">
          <div class="big-percent">{$nodeStatus.bufferPercent}%</div>
          <div class="buffer-label">ENCODER QUEUE</div>
          <div class="buffer-bar">
            <div
              class="buffer-fill"
              style="width: {$nodeStatus.bufferPercent}%; background: {getBufferColor($nodeStatus.bufferPercent)}"
            ></div>
          </div>
        </div>
      {:else}
        <p class="no-data">Waiting for data...</p>
      {/if}
    </div>

    <!-- Configuration Panel -->
    <div class="card config-card">
      <h2>Settings</h2>
      <div class="config-section">
        <div class="config-item">
          <label for="bitrate-threshold">
            <span class="config-label">Bitrate Threshold</span>
            <span class="config-value">{bitrateThreshold} Kbps</span>
          </label>
          <input
            id="bitrate-threshold"
            type="range"
            min="1000"
            max="10000"
            step="100"
            bind:value={bitrateThreshold}
            on:change={saveConfiguration}
          />
        </div>

        <div class="config-item">
          <label for="buffer-warning">
            <span class="config-label">Buffer Warning Level</span>
            <span class="config-value">{bufferWarningLevel}%</span>
          </label>
          <input
            id="buffer-warning"
            type="range"
            min="0"
            max="100"
            step="5"
            bind:value={bufferWarningLevel}
            on:change={saveConfiguration}
          />
        </div>

        <div class="config-toggle">
          <label>
            <input
              type="checkbox"
              bind:checked={autoRefresh}
              on:change={saveConfiguration}
            />
            <span>Auto Refresh</span>
          </label>
        </div>
      </div>
    </div>

    <!-- Bitrate Trend Graph -->
    <div class="card graph-card">
      <h2>Bitrate Trend (60s)</h2>
      {#if $bitrateHistory.length > 1}
        <svg viewBox="0 0 400 150" class="bitrate-graph">
          <!-- Grid lines -->
          {#each getBitrateAxisLabels($bitrateHistory) as label, i}
            <line
              x1="20"
              y1={150 - 20 - (i / 3) * 110}
              x2="380"
              y2={150 - 20 - (i / 3) * 110}
              class="grid-line"
            />
            <text
              x="10"
              y={150 - 20 - (i / 3) * 110 + 4}
              class="axis-label"
            >
              {label}
            </text>
          {/each}

          <!-- Target line at 4000 Kbps -->
          <line
            x1="20"
            y1="75"
            x2="380"
            y2="75"
            class="target-line"
            stroke-dasharray="4,4"
          />
          <text x="385" y="78" class="target-label">Target</text>

          <!-- Bitrate trend line -->
          <path
            d={generateBitratePath($bitrateHistory)}
            class="trend-line"
          />

          <!-- Data points -->
          {#each $bitrateHistory as point, i}
            <circle
              cx={20 + (i / ($bitrateHistory.length - 1)) * 360}
              cy={150 - 20 - ((point.bitrate - Math.min(...$bitrateHistory.map(d => d.bitrate), 0)) /
                  (Math.max(...$bitrateHistory.map(d => d.bitrate), 5000) - Math.min(...$bitrateHistory.map(d => d.bitrate), 0))) * 110}
              r="2"
              class="data-point"
            />
          {/each}
        </svg>
      {:else}
        <p class="no-data">Collecting data...</p>
      {/if}
    </div>
  </div>

  <!-- Logs Feed -->
  <div class="card logs-card">
    <h2>Event Log</h2>
    <div class="logs-feed">
      {#if $nodeLogs.length > 0}
        {#each $nodeLogs as log (log.timestamp)}
          <div class="log-entry {getLogLevelClass(log.level)}">
            <span class="log-level">[{log.level}]</span>
            <span class="log-time">{new Date(log.timestamp).toLocaleTimeString()}</span>
            <span class="log-message">{log.message}</span>
          </div>
        {/each}
      {:else}
        <p class="no-logs">No events yet</p>
      {/if}
    </div>
  </div>
</div>

<style>
  .dashboard {
    max-width: 1400px;
    margin: 0 auto;
    padding: 2rem;
    font-family: system-ui, -apple-system, sans-serif;
  }

  header {
    display: flex;
    justify-content: space-between;
    align-items: center;
    margin-bottom: 2rem;
  }

  h1 {
    font-size: 2rem;
    font-weight: 700;
    color: #111827;
    margin: 0;
  }

  .connection-status {
    display: flex;
    align-items: center;
    gap: 0.5rem;
    padding: 0.5rem 1rem;
    border-radius: 0.5rem;
    background: #f3f4f6;
    color: #6b7280;
    font-size: 0.875rem;
    font-weight: 500;
  }

  .connection-status.connected {
    background: #d1fae5;
    color: #065f46;
  }

  .indicator {
    font-size: 1.25rem;
    line-height: 1;
  }

  .grid {
    display: grid;
    grid-template-columns: repeat(auto-fit, minmax(300px, 1fr));
    gap: 1.5rem;
    margin-bottom: 1.5rem;
  }

  .card {
    background: white;
    border-radius: 0.75rem;
    padding: 1.5rem;
    box-shadow: 0 1px 3px rgba(0, 0, 0, 0.1);
  }

  .card h2 {
    font-size: 1.125rem;
    font-weight: 600;
    color: #374151;
    margin: 0 0 1rem 0;
  }

  .status-badge {
    display: flex;
    align-items: center;
    gap: 0.5rem;
    font-size: 1.5rem;
    font-weight: 600;
    margin-bottom: 1.5rem;
  }

  .status-icon {
    font-size: 2rem;
    line-height: 1;
  }

  .metrics {
    display: flex;
    flex-direction: column;
    gap: 0.75rem;
  }

  .metric {
    display: flex;
    justify-content: space-between;
    padding: 0.5rem;
    background: #f9fafb;
    border-radius: 0.375rem;
  }

  .metric .label {
    color: #6b7280;
    font-size: 0.875rem;
  }

  .metric .value {
    font-weight: 600;
    color: #111827;
    font-family: 'SF Mono', Monaco, monospace;
  }

  .client-count {
    text-align: center;
    padding: 2rem 0;
  }

  .client-count .count {
    display: block;
    font-size: 4rem;
    font-weight: 700;
    color: #3b82f6;
    line-height: 1;
  }

  .client-count .label {
    display: block;
    margin-top: 0.5rem;
    color: #6b7280;
    font-size: 0.875rem;
    text-transform: uppercase;
    letter-spacing: 0.05em;
  }

  /* Configuration Panel Styles */
  .config-section {
    display: flex;
    flex-direction: column;
    gap: 1.25rem;
  }

  .config-item {
    display: flex;
    flex-direction: column;
    gap: 0.5rem;
  }

  .config-item label {
    display: flex;
    justify-content: space-between;
    align-items: center;
    margin-bottom: 0.25rem;
  }

  .config-label {
    font-size: 0.875rem;
    color: #6b7280;
    font-weight: 500;
  }

  .config-value {
    font-size: 0.875rem;
    color: #111827;
    font-weight: 600;
    font-family: 'SF Mono', Monaco, monospace;
  }

  .config-item input[type="range"] {
    width: 100%;
    height: 6px;
    border-radius: 3px;
    background: #e5e7eb;
    outline: none;
    -webkit-appearance: none;
  }

  .config-item input[type="range"]::-webkit-slider-thumb {
    -webkit-appearance: none;
    appearance: none;
    width: 16px;
    height: 16px;
    border-radius: 50%;
    background: #3b82f6;
    cursor: pointer;
  }

  .config-item input[type="range"]::-moz-range-thumb {
    width: 16px;
    height: 16px;
    border-radius: 50%;
    background: #3b82f6;
    cursor: pointer;
    border: none;
  }

  .config-toggle {
    display: flex;
    align-items: center;
    padding: 0.75rem;
    background: #f9fafb;
    border-radius: 0.5rem;
  }

  .config-toggle label {
    display: flex;
    align-items: center;
    gap: 0.5rem;
    cursor: pointer;
    user-select: none;
  }

  .config-toggle input[type="checkbox"] {
    width: 18px;
    height: 18px;
    cursor: pointer;
  }

  .config-toggle span {
    font-size: 0.875rem;
    color: #374151;
    font-weight: 500;
  }

  .logs-card {
    grid-column: 1 / -1;
  }

  .logs-feed {
    max-height: 400px;
    overflow-y: auto;
    background: #111827;
    border-radius: 0.5rem;
    padding: 1rem;
    font-family: 'SF Mono', Monaco, Consolas, monospace;
    font-size: 0.875rem;
  }

  .log-entry {
    display: flex;
    gap: 0.75rem;
    padding: 0.5rem;
    border-bottom: 1px solid #1f2937;
  }

  .log-entry:last-child {
    border-bottom: none;
  }

  .log-level {
    font-weight: 700;
    min-width: 4rem;
  }

  .log-time {
    color: #9ca3af;
    min-width: 5rem;
  }

  .log-message {
    flex: 1;
    color: #e5e7eb;
  }

  .log-error .log-level {
    color: #ef4444;
  }

  .log-warning .log-level {
    color: #f59e0b;
  }

  .log-info .log-level {
    color: #10b981;
  }

  .no-data, .no-logs {
    color: #9ca3af;
    font-style: italic;
    text-align: center;
    padding: 2rem 0;
  }

  .graph-card {
    grid-column: 1 / -1;
  }

  .bitrate-graph {
    width: 100%;
    height: auto;
    background: #f9fafb;
    border-radius: 0.5rem;
    padding: 1rem;
  }

  .grid-line {
    stroke: #e5e7eb;
    stroke-width: 1;
  }

  .axis-label {
    fill: #6b7280;
    font-size: 10px;
    font-family: 'SF Mono', Monaco, monospace;
  }

  .target-line {
    stroke: #f59e0b;
    stroke-width: 2;
  }

  .target-label {
    fill: #f59e0b;
    font-size: 10px;
    font-weight: 600;
  }

  .trend-line {
    fill: none;
    stroke: #3b82f6;
    stroke-width: 3;
    stroke-linecap: round;
    stroke-linejoin: round;
  }

  .data-point {
    fill: #3b82f6;
  }

  /* Buffer Health Card Styles (NEW METRIC) */
  .buffer-info {
    text-align: center;
    padding: 1rem 0;
  }

  .big-percent {
    font-size: 3rem;
    font-weight: 700;
    color: #111827;
    line-height: 1;
    margin-bottom: 0.5rem;
  }

  .buffer-label {
    font-size: 0.75rem;
    color: #6b7280;
    text-transform: uppercase;
    letter-spacing: 0.05em;
    margin-bottom: 1rem;
  }

  .buffer-bar {
    height: 8px;
    background: #e5e7eb;
    border-radius: 4px;
    overflow: hidden;
  }

  .buffer-fill {
    height: 100%;
    transition: width 0.3s ease, background 0.3s ease;
  }
</style>
