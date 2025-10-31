<script lang="ts">
  import type { SystemHealth } from '../stores/system'
  
  export let health: SystemHealth
  
  // Format numbers for display
  function formatPercentage(value: number): string {
    return `${Math.round(value)}%`
  }
  
  function formatFPS(value: number): string {
    return `${value.toFixed(1)} fps`
  }
  
  function formatFrameDrops(value: number): string {
    return value.toString()
  }
  
  // Determine status colors based on thresholds
  function getStatusClass(value: number, warningThreshold: number, criticalThreshold: number): string {
    if (value >= criticalThreshold) return 'critical'
    if (value >= warningThreshold) return 'warning'
    return 'good'
  }
  
  function getFPSStatusClass(value: number, target: number): string {
    if (value < target * 0.9) return 'critical'
    if (value < target * 0.95) return 'warning'
    return 'good'
  }
</script>

<div class="performance-metrics">
  <div class="metrics-header">
    <h4>Performance Metrics</h4>
    <div class="refresh-indicator">
      <div class="pulse-dot"></div>
      <span>Live</span>
    </div>
  </div>
  
  <div class="metrics-grid">
    <!-- CPU Usage -->
    <div class="metric-card">
      <div class="metric-header">
        <span class="metric-label">CPU Usage</span>
        <span class="metric-value {getStatusClass(health.cpu_usage, 75, 90)}">
          {formatPercentage(health.cpu_usage)}
        </span>
      </div>
      <div class="metric-bar">
        <div 
          class="metric-fill {getStatusClass(health.cpu_usage, 75, 90)}" 
          style="width: {Math.min(health.cpu_usage, 100)}%"
        ></div>
      </div>
    </div>
    
    <!-- Memory Usage -->
    <div class="metric-card">
      <div class="metric-header">
        <span class="metric-label">Memory Usage</span>
        <span class="metric-value {getStatusClass(health.memory_usage, 75, 90)}">
          {formatPercentage(health.memory_usage)}
        </span>
      </div>
      <div class="metric-bar">
        <div 
          class="metric-fill {getStatusClass(health.memory_usage, 75, 90)}" 
          style="width: {Math.min(health.memory_usage, 100)}%"
        ></div>
      </div>
    </div>
    
    <!-- Disk Usage -->
    <div class="metric-card">
      <div class="metric-header">
        <span class="metric-label">Disk Usage</span>
        <span class="metric-value {getStatusClass(health.disk_usage, 80, 95)}">
          {formatPercentage(health.disk_usage)}
        </span>
      </div>
      <div class="metric-bar">
        <div 
          class="metric-fill {getStatusClass(health.disk_usage, 80, 95)}" 
          style="width: {Math.min(health.disk_usage, 100)}%"
        ></div>
      </div>
    </div>
    
    <!-- Frame Drops -->
    <div class="metric-card">
      <div class="metric-header">
        <span class="metric-label">Frame Drops</span>
        <span class="metric-value {health.frame_drops > 0 ? (health.frame_drops > 10 ? 'critical' : 'warning') : 'good'}">
          {formatFrameDrops(health.frame_drops)}
        </span>
      </div>
      <div class="metric-info">
        <span class="metric-description">
          {#if health.frame_drops === 0}
            No frames dropped
          {:else if health.frame_drops <= 5}
            Minor frame drops detected
          {:else if health.frame_drops <= 10}
            Moderate frame drops - check system load
          {:else}
            Critical frame drops - system overloaded
          {/if}
        </span>
      </div>
    </div>
    
    <!-- Recording FPS -->
    <div class="metric-card">
      <div class="metric-header">
        <span class="metric-label">Recording FPS</span>
        <span class="metric-value {getFPSStatusClass(health.recording_fps, 60)}">
          {formatFPS(health.recording_fps)}
        </span>
      </div>
      <div class="metric-info">
        <span class="metric-description">Target: 60.0 fps</span>
      </div>
    </div>
    
    <!-- Playback FPS -->
    <div class="metric-card">
      <div class="metric-header">
        <span class="metric-label">Playback FPS</span>
        <span class="metric-value {getFPSStatusClass(health.playback_fps, 60)}">
          {formatFPS(health.playback_fps)}
        </span>
      </div>
      <div class="metric-info">
        <span class="metric-description">Target: 60.0 fps</span>
      </div>
    </div>
  </div>
</div>

<style>
  .performance-metrics {
    padding: 1.5rem;
    border-top: 1px solid #404040;
  }
  
  .metrics-header {
    display: flex;
    justify-content: space-between;
    align-items: center;
    margin-bottom: 1rem;
  }
  
  .metrics-header h4 {
    margin: 0;
    color: #ffffff;
    font-size: 1rem;
    font-weight: 600;
  }
  
  .refresh-indicator {
    display: flex;
    align-items: center;
    gap: 0.5rem;
    font-size: 0.8rem;
    color: #aaaaaa;
  }
  
  .pulse-dot {
    width: 6px;
    height: 6px;
    background: #00cc00;
    border-radius: 50%;
    animation: livePulse 2s infinite;
  }
  
  @keyframes livePulse {
    0%, 100% { opacity: 1; }
    50% { opacity: 0.3; }
  }
  
  .metrics-grid {
    display: grid;
    grid-template-columns: repeat(auto-fit, minmax(250px, 1fr));
    gap: 1rem;
  }
  
  .metric-card {
    background: #333333;
    border-radius: 6px;
    padding: 1rem;
    border: 1px solid #404040;
  }
  
  .metric-header {
    display: flex;
    justify-content: space-between;
    align-items: center;
    margin-bottom: 0.5rem;
  }
  
  .metric-label {
    font-size: 0.85rem;
    color: #aaaaaa;
    font-weight: 500;
  }
  
  .metric-value {
    font-size: 0.9rem;
    font-weight: 600;
    transition: color 0.3s ease;
  }
  
  .metric-value.good {
    color: #00cc00;
  }
  
  .metric-value.warning {
    color: #ffaa00;
  }
  
  .metric-value.critical {
    color: #cc0000;
  }
  
  .metric-bar {
    height: 4px;
    background: #404040;
    border-radius: 2px;
    overflow: hidden;
  }
  
  .metric-fill {
    height: 100%;
    transition: width 0.5s ease, background-color 0.3s ease;
    border-radius: 2px;
  }
  
  .metric-fill.good {
    background: #00cc00;
  }
  
  .metric-fill.warning {
    background: #ffaa00;
  }
  
  .metric-fill.critical {
    background: #cc0000;
  }
  
  .metric-info {
    margin-top: 0.5rem;
  }
  
  .metric-description {
    font-size: 0.75rem;
    color: #888888;
    font-style: italic;
  }
  
  @media (max-width: 768px) {
    .metrics-grid {
      grid-template-columns: 1fr;
    }
  }
</style>