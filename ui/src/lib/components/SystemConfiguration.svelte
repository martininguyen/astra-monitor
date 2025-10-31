<script lang="ts">
  import type { RecordingState } from '../stores/system'
  import { sendCommand } from '../api'
  
  export let recordingState: RecordingState
  
  let bufferDuration = recordingState.buffer_duration
  let preRollSeconds = 15
  let autoCleanup = true
  let diskSpaceThreshold = 85
  let maxClips = 50
  let recordingQuality = 'high'
  let enableHardwareAcceleration = true
  let logLevel = 'info'
  
  let isSaving = false
  let saveMessage = ''
  
  // Update local values when recordingState changes
  $: {
    bufferDuration = recordingState.buffer_duration
  }
  
  async function saveConfiguration() {
    isSaving = true
    saveMessage = ''
    
    try {
      // Save buffer duration
      await sendCommand('configure_buffer', {
        duration_seconds: bufferDuration
      })
      
      // Save other settings
      await sendCommand('configure_system', {
        pre_roll_seconds: preRollSeconds,
        auto_cleanup: autoCleanup,
        disk_space_threshold: diskSpaceThreshold,
        max_clips: maxClips,
        recording_quality: recordingQuality,
        hardware_acceleration: enableHardwareAcceleration,
        log_level: logLevel
      })
      
      saveMessage = 'Configuration saved successfully'
      setTimeout(() => saveMessage = '', 3000)
    } catch (error) {
      saveMessage = `Failed to save configuration: ${error}`
      setTimeout(() => saveMessage = '', 5000)
    } finally {
      isSaving = false
    }
  }
  
  function resetToDefaults() {
    bufferDuration = 300 // 5 minutes
    preRollSeconds = 15
    autoCleanup = true
    diskSpaceThreshold = 85
    maxClips = 50
    recordingQuality = 'high'
    enableHardwareAcceleration = true
    logLevel = 'info'
  }
  
  function formatDuration(seconds: number): string {
    const minutes = Math.floor(seconds / 60)
    const remainingSeconds = seconds % 60
    if (minutes === 0) {
      return `${remainingSeconds}s`
    }
    if (remainingSeconds === 0) {
      return `${minutes}m`
    }
    return `${minutes}m ${remainingSeconds}s`
  }
  
  function formatBytes(bytes: number): string {
    const gb = bytes / (1024 * 1024 * 1024)
    return `${gb.toFixed(1)} GB`
  }
  
  // Estimate storage usage
  $: estimatedStoragePerHour = 50 // GB per hour for 4K dual channel
  $: estimatedBufferStorage = (bufferDuration / 3600) * estimatedStoragePerHour
</script>

<div class="system-configuration">
  <div class="config-header">
    <h4>System Configuration</h4>
    <div class="config-actions">
      <button class="reset-btn" on:click={resetToDefaults}>
        Reset Defaults
      </button>
      <button 
        class="save-btn" 
        class:saving={isSaving}
        on:click={saveConfiguration}
        disabled={isSaving}
      >
        {isSaving ? 'Saving...' : 'Save Changes'}
      </button>
    </div>
  </div>
  
  {#if saveMessage}
    <div class="save-message" class:success={saveMessage.includes('success')} class:error={saveMessage.includes('Failed')}>
      {saveMessage}
    </div>
  {/if}
  
  <div class="config-sections">
    <!-- Recording Settings -->
    <div class="config-section">
      <h5>Recording Settings</h5>
      
      <div class="config-group">
        <label for="buffer-duration">Buffer Duration</label>
        <div class="input-with-info">
          <input 
            id="buffer-duration"
            type="range" 
            min="60" 
            max="1800" 
            step="30"
            bind:value={bufferDuration}
          />
          <div class="input-info">
            <span class="input-value">{formatDuration(bufferDuration)}</span>
            <span class="input-detail">~{formatBytes(estimatedBufferStorage * 1024 * 1024 * 1024)} storage</span>
          </div>
        </div>
      </div>
      
      <div class="config-group">
        <label for="pre-roll">Pre-roll Duration</label>
        <div class="input-with-info">
          <input 
            id="pre-roll"
            type="range" 
            min="5" 
            max="60" 
            step="5"
            bind:value={preRollSeconds}
          />
          <div class="input-info">
            <span class="input-value">{preRollSeconds}s</span>
            <span class="input-detail">Footage before event mark</span>
          </div>
        </div>
      </div>
      
      <div class="config-group">
        <label for="recording-quality">Recording Quality</label>
        <select id="recording-quality" bind:value={recordingQuality}>
          <option value="high">High (50 Mbps)</option>
          <option value="medium">Medium (25 Mbps)</option>
          <option value="low">Low (15 Mbps)</option>
        </select>
      </div>
      
      <div class="config-group checkbox-group">
        <label>
          <input 
            type="checkbox" 
            bind:checked={enableHardwareAcceleration}
          />
          <span class="checkbox-label">Hardware Acceleration (NVENC/NVDEC)</span>
        </label>
      </div>
    </div>
    
    <!-- Storage Management -->
    <div class="config-section">
      <h5>Storage Management</h5>
      
      <div class="config-group">
        <label for="disk-threshold">Disk Space Alert Threshold</label>
        <div class="input-with-info">
          <input 
            id="disk-threshold"
            type="range" 
            min="70" 
            max="95" 
            step="5"
            bind:value={diskSpaceThreshold}
          />
          <div class="input-info">
            <span class="input-value">{diskSpaceThreshold}%</span>
            <span class="input-detail">Alert when disk usage exceeds</span>
          </div>
        </div>
      </div>
      
      <div class="config-group">
        <label for="max-clips">Maximum Clips</label>
        <div class="input-with-info">
          <input 
            id="max-clips"
            type="range" 
            min="10" 
            max="200" 
            step="10"
            bind:value={maxClips}
          />
          <div class="input-info">
            <span class="input-value">{maxClips}</span>
            <span class="input-detail">Auto-delete oldest clips</span>
          </div>
        </div>
      </div>
      
      <div class="config-group checkbox-group">
        <label>
          <input 
            type="checkbox" 
            bind:checked={autoCleanup}
          />
          <span class="checkbox-label">Automatic Cleanup</span>
        </label>
      </div>
    </div>
    
    <!-- System Settings -->
    <div class="config-section">
      <h5>System Settings</h5>
      
      <div class="config-group">
        <label for="log-level">Log Level</label>
        <select id="log-level" bind:value={logLevel}>
          <option value="debug">Debug (Verbose)</option>
          <option value="info">Info (Normal)</option>
          <option value="warning">Warning (Minimal)</option>
          <option value="error">Error (Critical Only)</option>
        </select>
      </div>
    </div>
    
    <!-- Current Status -->
    <div class="config-section status-section">
      <h5>Current Status</h5>
      
      <div class="status-grid">
        <div class="status-item">
          <span class="status-label">Buffer Usage</span>
          <span class="status-value">
            {Math.round((recordingState.buffer_used / recordingState.buffer_duration) * 100)}%
          </span>
        </div>
        
        <div class="status-item">
          <span class="status-label">Buffer Remaining</span>
          <span class="status-value">
            {formatDuration(recordingState.buffer_duration - recordingState.buffer_used)}
          </span>
        </div>
        
        <div class="status-item">
          <span class="status-label">Recording Status</span>
          <span class="status-value">
            {#if recordingState.channel1_recording && recordingState.channel2_recording}
              Both Channels
            {:else if recordingState.channel1_recording}
              Channel 1 Only
            {:else if recordingState.channel2_recording}
              Channel 2 Only
            {:else}
              Stopped
            {/if}
          </span>
        </div>
      </div>
    </div>
  </div>
</div>

<style>
  .system-configuration {
    border-top: 1px solid #404040;
  }
  
  .config-header {
    display: flex;
    justify-content: space-between;
    align-items: center;
    padding: 1rem 1.5rem;
    background: #333333;
    border-bottom: 1px solid #404040;
  }
  
  .config-header h4 {
    margin: 0;
    color: #ffffff;
    font-size: 1rem;
    font-weight: 600;
  }
  
  .config-actions {
    display: flex;
    gap: 0.5rem;
  }
  
  .reset-btn, .save-btn {
    padding: 0.5rem 1rem;
    border-radius: 4px;
    font-size: 0.8rem;
    cursor: pointer;
    transition: all 0.2s ease;
    border: 1px solid;
  }
  
  .reset-btn {
    background: #404040;
    border-color: #555555;
    color: #cccccc;
  }
  
  .reset-btn:hover {
    background: #4a4a4a;
    border-color: #666666;
  }
  
  .save-btn {
    background: #0066cc;
    border-color: #0088ff;
    color: #ffffff;
  }
  
  .save-btn:hover:not(:disabled) {
    background: #0088ff;
    border-color: #00aaff;
  }
  
  .save-btn:disabled {
    opacity: 0.6;
    cursor: not-allowed;
  }
  
  .save-btn.saving {
    background: #666666;
    border-color: #777777;
  }
  
  .save-message {
    padding: 0.75rem 1.5rem;
    font-size: 0.85rem;
    font-weight: 500;
  }
  
  .save-message.success {
    background: #1a4d1a;
    color: #00cc00;
    border-bottom: 1px solid #00cc00;
  }
  
  .save-message.error {
    background: #4d1a1a;
    color: #cc0000;
    border-bottom: 1px solid #cc0000;
  }
  
  .config-sections {
    padding: 1.5rem;
    max-height: 400px;
    overflow-y: auto;
  }
  
  .config-section {
    margin-bottom: 2rem;
  }
  
  .config-section:last-child {
    margin-bottom: 0;
  }
  
  .config-section h5 {
    margin: 0 0 1rem 0;
    color: #ffffff;
    font-size: 0.95rem;
    font-weight: 600;
    padding-bottom: 0.5rem;
    border-bottom: 1px solid #404040;
  }
  
  .config-group {
    margin-bottom: 1.5rem;
  }
  
  .config-group:last-child {
    margin-bottom: 0;
  }
  
  .config-group label {
    display: block;
    margin-bottom: 0.5rem;
    color: #cccccc;
    font-size: 0.85rem;
    font-weight: 500;
  }
  
  .input-with-info {
    display: flex;
    align-items: center;
    gap: 1rem;
  }
  
  .input-with-info input[type="range"] {
    flex: 1;
  }
  
  .input-info {
    display: flex;
    flex-direction: column;
    align-items: flex-end;
    min-width: 120px;
  }
  
  .input-value {
    color: #ffffff;
    font-weight: 600;
    font-size: 0.9rem;
  }
  
  .input-detail {
    color: #aaaaaa;
    font-size: 0.75rem;
  }
  
  input[type="range"] {
    width: 100%;
    height: 4px;
    background: #404040;
    border-radius: 2px;
    outline: none;
    -webkit-appearance: none;
  }
  
  input[type="range"]::-webkit-slider-thumb {
    -webkit-appearance: none;
    width: 16px;
    height: 16px;
    background: #0066cc;
    border-radius: 50%;
    cursor: pointer;
    transition: background 0.2s ease;
  }
  
  input[type="range"]::-webkit-slider-thumb:hover {
    background: #0088ff;
  }
  
  select {
    width: 100%;
    padding: 0.5rem;
    background: #333333;
    border: 1px solid #555555;
    border-radius: 4px;
    color: #ffffff;
    font-size: 0.85rem;
  }
  
  select:focus {
    outline: none;
    border-color: #0066cc;
  }
  
  .checkbox-group label {
    display: flex;
    align-items: center;
    gap: 0.5rem;
    cursor: pointer;
  }
  
  .checkbox-group input[type="checkbox"] {
    width: 16px;
    height: 16px;
    accent-color: #0066cc;
  }
  
  .checkbox-label {
    margin: 0;
    font-size: 0.85rem;
  }
  
  .status-section {
    background: #333333;
    border-radius: 6px;
    padding: 1rem;
    border: 1px solid #404040;
  }
  
  .status-grid {
    display: grid;
    grid-template-columns: repeat(auto-fit, minmax(150px, 1fr));
    gap: 1rem;
  }
  
  .status-item {
    display: flex;
    flex-direction: column;
    gap: 0.25rem;
  }
  
  .status-label {
    font-size: 0.75rem;
    color: #aaaaaa;
    font-weight: 500;
  }
  
  .status-value {
    font-size: 0.9rem;
    color: #ffffff;
    font-weight: 600;
  }
  
  /* Scrollbar styling */
  .config-sections::-webkit-scrollbar {
    width: 6px;
  }
  
  .config-sections::-webkit-scrollbar-track {
    background: #2a2a2a;
  }
  
  .config-sections::-webkit-scrollbar-thumb {
    background: #555555;
    border-radius: 3px;
  }
  
  .config-sections::-webkit-scrollbar-thumb:hover {
    background: #666666;
  }
  
  @media (max-width: 768px) {
    .config-header {
      flex-direction: column;
      gap: 1rem;
      align-items: stretch;
    }
    
    .config-actions {
      justify-content: center;
    }
    
    .input-with-info {
      flex-direction: column;
      align-items: stretch;
      gap: 0.5rem;
    }
    
    .input-info {
      align-items: flex-start;
    }
    
    .status-grid {
      grid-template-columns: 1fr;
    }
  }
</style>