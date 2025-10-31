<script lang="ts">
  import { systemHealth, recordingState, errors } from '../stores/system'
  import { connectionStatus, isConnected } from '../stores/connection'
  import { sendCommand } from '../api'
  import PerformanceMetrics from './PerformanceMetrics.svelte'
  import ErrorDisplay from './ErrorDisplay.svelte'
  import SystemConfiguration from './SystemConfiguration.svelte'
  
  let showConfiguration = false
  let showMetrics = true
  let showErrors = true
  
  // Health status calculations
  $: overallHealth = calculateOverallHealth($systemHealth)
  $: hasErrors = $errors.length > 0
  $: hasWarnings = checkForWarnings($systemHealth, $recordingState)
  
  function calculateOverallHealth(health: typeof $systemHealth): 'good' | 'warning' | 'critical' {
    if (health.frame_drops > 10 || health.cpu_usage > 90 || health.memory_usage > 90) {
      return 'critical'
    }
    if (health.frame_drops > 0 || health.cpu_usage > 75 || health.memory_usage > 75 || health.disk_usage > 85) {
      return 'warning'
    }
    return 'good'
  }
  
  function checkForWarnings(health: typeof $systemHealth, recording: typeof $recordingState): boolean {
    return health.disk_usage > 80 || recording.buffer_used / recording.buffer_duration > 0.9
  }
  
  function toggleConfiguration() {
    showConfiguration = !showConfiguration
  }
  
  function clearErrors() {
    errors.set([])
  }
</script>

<div class="system-monitor">
  <div class="monitor-header">
    <h3>System Monitor</h3>
    <div class="header-controls">
      <button 
        class="toggle-btn" 
        class:active={showMetrics}
        on:click={() => showMetrics = !showMetrics}
      >
        Metrics
      </button>
      <button 
        class="toggle-btn" 
        class:active={showErrors}
        on:click={() => showErrors = !showErrors}
      >
        Errors {#if hasErrors}({$errors.length}){/if}
      </button>
      <button 
        class="config-btn" 
        class:active={showConfiguration}
        on:click={toggleConfiguration}
      >
        ⚙️ Config
      </button>
    </div>
  </div>
  
  <!-- System Status Overview -->
  <div class="status-overview">
    <div class="status-card connection" class:connected={$isConnected} class:disconnected={!$isConnected}>
      <div class="status-indicator"></div>
      <div class="status-info">
        <span class="status-label">Connection</span>
        <span class="status-value">{$connectionStatus}</span>
      </div>
    </div>
    
    <div class="status-card health" class:good={overallHealth === 'good'} class:warning={overallHealth === 'warning'} class:critical={overallHealth === 'critical'}>
      <div class="status-indicator"></div>
      <div class="status-info">
        <span class="status-label">System Health</span>
        <span class="status-value">{overallHealth.toUpperCase()}</span>
      </div>
    </div>
    
    <div class="status-card recording" class:active={$recordingState.channel1_recording || $recordingState.channel2_recording}>
      <div class="status-indicator"></div>
      <div class="status-info">
        <span class="status-label">Recording</span>
        <span class="status-value">
          {#if $recordingState.channel1_recording && $recordingState.channel2_recording}
            Both Channels
          {:else if $recordingState.channel1_recording}
            Channel 1
          {:else if $recordingState.channel2_recording}
            Channel 2
          {:else}
            Stopped
          {/if}
        </span>
      </div>
    </div>
    
    <div class="status-card buffer" class:warning={$recordingState.buffer_used / $recordingState.buffer_duration > 0.8}>
      <div class="status-indicator"></div>
      <div class="status-info">
        <span class="status-label">Buffer Usage</span>
        <span class="status-value">
          {Math.round(($recordingState.buffer_used / $recordingState.buffer_duration) * 100)}%
        </span>
      </div>
    </div>
  </div>
  
  <!-- Performance Metrics -->
  {#if showMetrics}
    <PerformanceMetrics health={$systemHealth} />
  {/if}
  
  <!-- Error Display -->
  {#if showErrors}
    <ErrorDisplay errors={$errors} onClearErrors={clearErrors} />
  {/if}
  
  <!-- Configuration Panel -->
  {#if showConfiguration}
    <SystemConfiguration recordingState={$recordingState} />
  {/if}
</div>

<style>
  .system-monitor {
    background: #2a2a2a;
    border-radius: 8px;
    border: 1px solid #404040;
    overflow: hidden;
  }
  
  .monitor-header {
    display: flex;
    justify-content: space-between;
    align-items: center;
    padding: 1rem 1.5rem;
    background: #333333;
    border-bottom: 1px solid #404040;
  }
  
  .monitor-header h3 {
    margin: 0;
    color: #ffffff;
    font-size: 1.1rem;
    font-weight: 600;
  }
  
  .header-controls {
    display: flex;
    gap: 0.5rem;
  }
  
  .toggle-btn, .config-btn {
    padding: 0.4rem 0.8rem;
    background: #404040;
    border: 1px solid #555555;
    border-radius: 4px;
    color: #cccccc;
    font-size: 0.8rem;
    cursor: pointer;
    transition: all 0.2s ease;
  }
  
  .toggle-btn:hover, .config-btn:hover {
    background: #4a4a4a;
    border-color: #666666;
  }
  
  .toggle-btn.active, .config-btn.active {
    background: #0066cc;
    border-color: #0088ff;
    color: #ffffff;
  }
  
  .status-overview {
    display: grid;
    grid-template-columns: repeat(auto-fit, minmax(200px, 1fr));
    gap: 1rem;
    padding: 1.5rem;
  }
  
  .status-card {
    display: flex;
    align-items: center;
    gap: 0.75rem;
    padding: 1rem;
    background: #333333;
    border-radius: 6px;
    border: 1px solid #404040;
    transition: all 0.3s ease;
  }
  
  .status-indicator {
    width: 12px;
    height: 12px;
    border-radius: 50%;
    transition: all 0.3s ease;
  }
  
  .status-info {
    display: flex;
    flex-direction: column;
    gap: 0.2rem;
  }
  
  .status-label {
    font-size: 0.8rem;
    color: #aaaaaa;
    font-weight: 500;
  }
  
  .status-value {
    font-size: 0.9rem;
    color: #ffffff;
    font-weight: 600;
  }
  
  /* Connection Status */
  .status-card.connection.connected {
    border-color: #00cc00;
  }
  
  .status-card.connection.connected .status-indicator {
    background: #00cc00;
    animation: connectedPulse 2s infinite;
  }
  
  .status-card.connection.disconnected {
    border-color: #cc0000;
  }
  
  .status-card.connection.disconnected .status-indicator {
    background: #cc0000;
    animation: disconnectedPulse 1s infinite;
  }
  
  /* Health Status */
  .status-card.health.good {
    border-color: #00cc00;
  }
  
  .status-card.health.good .status-indicator {
    background: #00cc00;
  }
  
  .status-card.health.warning {
    border-color: #ffaa00;
  }
  
  .status-card.health.warning .status-indicator {
    background: #ffaa00;
    animation: warningPulse 1.5s infinite;
  }
  
  .status-card.health.critical {
    border-color: #cc0000;
  }
  
  .status-card.health.critical .status-indicator {
    background: #cc0000;
    animation: criticalPulse 1s infinite;
  }
  
  /* Recording Status */
  .status-card.recording.active {
    border-color: #cc0000;
  }
  
  .status-card.recording.active .status-indicator {
    background: #cc0000;
    animation: recordingPulse 1s infinite;
  }
  
  .status-card.recording:not(.active) .status-indicator {
    background: #666666;
  }
  
  /* Buffer Status */
  .status-card.buffer.warning {
    border-color: #ffaa00;
  }
  
  .status-card.buffer.warning .status-indicator {
    background: #ffaa00;
    animation: warningPulse 1.5s infinite;
  }
  
  .status-card.buffer:not(.warning) .status-indicator {
    background: #00cc00;
  }
  
  /* Animations */
  @keyframes connectedPulse {
    0%, 100% { opacity: 1; }
    50% { opacity: 0.5; }
  }
  
  @keyframes disconnectedPulse {
    0%, 100% { opacity: 1; }
    50% { opacity: 0.3; }
  }
  
  @keyframes warningPulse {
    0%, 100% { opacity: 1; }
    50% { opacity: 0.6; }
  }
  
  @keyframes criticalPulse {
    0%, 100% { opacity: 1; }
    50% { opacity: 0.4; }
  }
  
  @keyframes recordingPulse {
    0%, 100% { opacity: 1; }
    50% { opacity: 0.3; }
  }
  
  @media (max-width: 768px) {
    .status-overview {
      grid-template-columns: 1fr;
    }
    
    .header-controls {
      flex-wrap: wrap;
    }
  }
</style>