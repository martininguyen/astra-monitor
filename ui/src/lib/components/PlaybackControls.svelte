<script lang="ts">
  import { sendCommand } from '../api'
  import type { PlaybackState, ClipMetadata } from '../stores/system'
  import { isConnected } from '../stores/connection'
  
  interface Props {
    playbackState: PlaybackState
    selectedClip: ClipMetadata | null
  }
  
  let { playbackState, selectedClip }: Props = $props()
  
  // Speed presets
  const speedPresets = [0.25, 0.5, 1.0, 2.0]
  
  // Transport control handlers
  async function handlePlay() {
    try {
      await sendCommand('play_clip')
    } catch (error) {
      console.error('Failed to play:', error)
    }
  }
  
  async function handlePause() {
    try {
      await sendCommand('pause_playback')
    } catch (error) {
      console.error('Failed to pause:', error)
    }
  }
  
  async function handleStop() {
    try {
      await sendCommand('stop_playback')
    } catch (error) {
      console.error('Failed to stop:', error)
    }
  }
  
  // Speed control handlers
  async function handleSpeedChange(speed: number) {
    try {
      await sendCommand('set_playback_speed', { speed })
    } catch (error) {
      console.error('Failed to set speed:', error)
    }
  }
  
  async function handleSpeedSlider(event: Event) {
    const target = event.target as HTMLInputElement
    const speed = parseFloat(target.value)
    await handleSpeedChange(speed)
  }
  
  // Frame stepping handlers
  async function handleStepForward() {
    try {
      await sendCommand('step_frame', { direction: 'forward' })
    } catch (error) {
      console.error('Failed to step forward:', error)
    }
  }
  
  async function handleStepBackward() {
    try {
      await sendCommand('step_frame', { direction: 'backward' })
    } catch (error) {
      console.error('Failed to step backward:', error)
    }
  }
  
  // Seek handler
  async function handleSeek(event: Event) {
    const target = event.target as HTMLInputElement
    const position = parseFloat(target.value)
    try {
      await sendCommand('seek_to_position', { position })
    } catch (error) {
      console.error('Failed to seek:', error)
    }
  }
  
  // Angle switching handlers
  async function handleAngleSwitch(angle: number) {
    try {
      await sendCommand('switch_angle', { angle })
    } catch (error) {
      console.error('Failed to switch angle:', error)
    }
  }
  
  // Check if angle is available
  function isAngleAvailable(angle: number): boolean {
    return selectedClip?.channels.includes(angle) ?? false
  }
  
  // Format time display
  function formatTime(seconds: number): string {
    const mins = Math.floor(seconds / 60)
    const secs = Math.floor(seconds % 60)
    return `${mins.toString().padStart(2, '0')}:${secs.toString().padStart(2, '0')}`
  }
</script>

<div class="playback-controls" class:disconnected={!$isConnected}>
  {#if !$isConnected}
    <div class="connection-overlay">
      <div class="connection-message">
        <span class="connection-icon">⚠</span>
        <span>Disconnected from server</span>
      </div>
    </div>
  {/if}
  
  <!-- Transport Controls -->
  <div class="transport-section">
    <h5>Transport</h5>
    <div class="transport-buttons">
      <button 
        class="control-btn stop-btn" 
        onclick={handleStop}
        disabled={!selectedClip || !$isConnected}
        title="Stop"
      >
        ⏹
      </button>
      
      <button 
        class="control-btn step-btn" 
        onclick={handleStepBackward}
        disabled={!selectedClip || !$isConnected}
        title="Step Backward"
      >
        ⏮
      </button>
      
      {#if playbackState.is_playing}
        <button 
          class="control-btn pause-btn" 
          onclick={handlePause}
          disabled={!selectedClip || !$isConnected}
          title="Pause"
        >
          ⏸
        </button>
      {:else}
        <button 
          class="control-btn play-btn" 
          onclick={handlePlay}
          disabled={!selectedClip || !$isConnected}
          title="Play"
        >
          ▶
        </button>
      {/if}
      
      <button 
        class="control-btn step-btn" 
        onclick={handleStepForward}
        disabled={!selectedClip || !$isConnected}
        title="Step Forward"
      >
        ⏭
      </button>
    </div>
  </div>
  
  <!-- Seek Control -->
  <div class="seek-section">
    <h5>Position</h5>
    <div class="seek-controls">
      <div class="time-display">
        <span class="current-time">{formatTime(playbackState.position)}</span>
        <span class="separator">/</span>
        <span class="total-time">{formatTime(playbackState.duration)}</span>
      </div>
      
      <input 
        type="range" 
        class="seek-slider"
        min="0" 
        max={playbackState.duration}
        value={playbackState.position}
        step="0.1"
        oninput={handleSeek}
        disabled={!selectedClip || !$isConnected}
      />
    </div>
  </div>
  
  <!-- Speed Control -->
  <div class="speed-section">
    <h5>Speed</h5>
    <div class="speed-controls">
      <div class="speed-presets">
        {#each speedPresets as preset}
          <button 
            class="speed-preset-btn"
            class:active={Math.abs(playbackState.speed - preset) < 0.01}
            onclick={() => handleSpeedChange(preset)}
            disabled={!selectedClip || !$isConnected}
          >
            {preset}x
          </button>
        {/each}
      </div>
      
      <div class="speed-slider-container">
        <label for="speed-slider">Custom:</label>
        <input 
          id="speed-slider"
          type="range" 
          class="speed-slider"
          min="0.25" 
          max="2.0"
          value={playbackState.speed}
          step="0.25"
          oninput={handleSpeedSlider}
          disabled={!selectedClip || !$isConnected}
        />
        <span class="speed-value">{playbackState.speed.toFixed(2)}x</span>
      </div>
    </div>
  </div>
  
  <!-- Angle Switching -->
  <div class="angle-section">
    <h5>Camera Angle</h5>
    <div class="angle-controls">
      <button 
        class="angle-btn"
        class:active={playbackState.current_angle === 1}
        class:available={isAngleAvailable(1)}
        onclick={() => handleAngleSwitch(1)}
        disabled={!selectedClip || !isAngleAvailable(1) || !$isConnected}
        title={isAngleAvailable(1) ? "Switch to Channel 1" : "Channel 1 not available"}
      >
        <span class="angle-label">CH1</span>
        <span class="angle-indicator" class:available={isAngleAvailable(1)}></span>
      </button>
      
      <button 
        class="angle-btn"
        class:active={playbackState.current_angle === 2}
        class:available={isAngleAvailable(2)}
        onclick={() => handleAngleSwitch(2)}
        disabled={!selectedClip || !isAngleAvailable(2) || !$isConnected}
        title={isAngleAvailable(2) ? "Switch to Channel 2" : "Channel 2 not available"}
      >
        <span class="angle-label">CH2</span>
        <span class="angle-indicator" class:available={isAngleAvailable(2)}></span>
      </button>
    </div>
    
    <div class="angle-info">
      <span class="current-angle">Current: CH{playbackState.current_angle}</span>
    </div>
  </div>
</div>

<style>
  .playback-controls {
    background: #2a2a2a;
    border-radius: 6px;
    padding: 1rem;
    display: flex;
    flex-direction: column;
    gap: 1.5rem;
    border: 1px solid #404040;
    position: relative;
    transition: opacity 0.3s ease;
  }
  
  .playback-controls.disconnected {
    opacity: 0.5;
  }
  
  .connection-overlay {
    position: absolute;
    top: 0;
    left: 0;
    right: 0;
    bottom: 0;
    background: rgba(0, 0, 0, 0.8);
    display: flex;
    align-items: center;
    justify-content: center;
    border-radius: 6px;
    z-index: 100;
  }
  
  .connection-message {
    display: flex;
    align-items: center;
    gap: 0.5rem;
    color: #ff6b6b;
    font-size: 0.9rem;
    font-weight: 600;
    padding: 0.75rem 1rem;
    background: rgba(255, 107, 107, 0.1);
    border: 1px solid rgba(255, 107, 107, 0.3);
    border-radius: 4px;
  }
  
  .connection-icon {
    font-size: 1.1rem;
  }
  
  h5 {
    margin: 0 0 0.75rem 0;
    color: #ffffff;
    font-size: 0.85rem;
    font-weight: 600;
    text-transform: uppercase;
    letter-spacing: 0.5px;
    border-bottom: 1px solid #404040;
    padding-bottom: 0.5rem;
  }
  
  /* Transport Controls */
  .transport-buttons {
    display: flex;
    gap: 0.5rem;
    justify-content: center;
  }
  
  .control-btn {
    width: 48px;
    height: 48px;
    border: none;
    border-radius: 6px;
    background: #404040;
    color: #ffffff;
    font-size: 1.2rem;
    cursor: pointer;
    transition: all 0.2s ease;
    display: flex;
    align-items: center;
    justify-content: center;
  }
  
  .control-btn:hover:not(:disabled) {
    background: #505050;
    transform: translateY(-1px);
  }
  
  .control-btn:active:not(:disabled) {
    transform: translateY(0);
  }
  
  .control-btn:disabled {
    background: #333333;
    color: #666666;
    cursor: not-allowed;
  }
  
  .play-btn:not(:disabled) {
    background: #006600;
  }
  
  .play-btn:hover:not(:disabled) {
    background: #008800;
  }
  
  .pause-btn:not(:disabled) {
    background: #cc6600;
  }
  
  .pause-btn:hover:not(:disabled) {
    background: #ee8800;
  }
  
  .stop-btn:not(:disabled) {
    background: #cc0000;
  }
  
  .stop-btn:hover:not(:disabled) {
    background: #ee0000;
  }
  
  /* Seek Controls */
  .seek-controls {
    display: flex;
    flex-direction: column;
    gap: 0.5rem;
  }
  
  .time-display {
    display: flex;
    justify-content: center;
    align-items: center;
    gap: 0.5rem;
    font-family: monospace;
    font-size: 0.9rem;
    color: #ffffff;
  }
  
  .separator {
    color: #666666;
  }
  
  .seek-slider {
    width: 100%;
    height: 6px;
    background: #404040;
    border-radius: 3px;
    outline: none;
    cursor: pointer;
  }
  
  .seek-slider::-webkit-slider-thumb {
    appearance: none;
    width: 16px;
    height: 16px;
    background: #0066cc;
    border-radius: 50%;
    cursor: pointer;
  }
  
  .seek-slider::-moz-range-thumb {
    width: 16px;
    height: 16px;
    background: #0066cc;
    border-radius: 50%;
    cursor: pointer;
    border: none;
  }
  
  .seek-slider:disabled {
    opacity: 0.5;
    cursor: not-allowed;
  }
  
  /* Speed Controls */
  .speed-controls {
    display: flex;
    flex-direction: column;
    gap: 0.75rem;
  }
  
  .speed-presets {
    display: flex;
    gap: 0.5rem;
    justify-content: center;
  }
  
  .speed-preset-btn {
    padding: 0.5rem 0.75rem;
    border: none;
    border-radius: 4px;
    background: #404040;
    color: #ffffff;
    font-size: 0.8rem;
    font-weight: 600;
    cursor: pointer;
    transition: all 0.2s ease;
    min-width: 48px;
  }
  
  .speed-preset-btn:hover:not(:disabled) {
    background: #505050;
  }
  
  .speed-preset-btn.active {
    background: #0066cc;
  }
  
  .speed-preset-btn:disabled {
    background: #333333;
    color: #666666;
    cursor: not-allowed;
  }
  
  .speed-slider-container {
    display: flex;
    align-items: center;
    gap: 0.5rem;
  }
  
  .speed-slider-container label {
    color: #cccccc;
    font-size: 0.8rem;
    min-width: 50px;
  }
  
  .speed-slider {
    flex: 1;
    height: 4px;
    background: #404040;
    border-radius: 2px;
    outline: none;
    cursor: pointer;
  }
  
  .speed-slider::-webkit-slider-thumb {
    appearance: none;
    width: 14px;
    height: 14px;
    background: #0066cc;
    border-radius: 50%;
    cursor: pointer;
  }
  
  .speed-slider::-moz-range-thumb {
    width: 14px;
    height: 14px;
    background: #0066cc;
    border-radius: 50%;
    cursor: pointer;
    border: none;
  }
  
  .speed-value {
    color: #ffffff;
    font-family: monospace;
    font-size: 0.8rem;
    min-width: 40px;
    text-align: right;
  }
  
  /* Angle Controls */
  .angle-controls {
    display: flex;
    gap: 0.5rem;
    justify-content: center;
    margin-bottom: 0.5rem;
  }
  
  .angle-btn {
    display: flex;
    flex-direction: column;
    align-items: center;
    gap: 0.25rem;
    padding: 0.75rem;
    border: none;
    border-radius: 6px;
    background: #404040;
    color: #ffffff;
    cursor: pointer;
    transition: all 0.2s ease;
    min-width: 60px;
  }
  
  .angle-btn:hover:not(:disabled) {
    background: #505050;
  }
  
  .angle-btn.active {
    background: #0066cc;
  }
  
  .angle-btn:disabled {
    background: #333333;
    color: #666666;
    cursor: not-allowed;
  }
  
  .angle-label {
    font-size: 0.8rem;
    font-weight: 600;
  }
  
  .angle-indicator {
    width: 8px;
    height: 8px;
    border-radius: 50%;
    background: #666666;
    transition: background-color 0.2s ease;
  }
  
  .angle-indicator.available {
    background: #00cc00;
  }
  
  .angle-info {
    text-align: center;
  }
  
  .current-angle {
    color: #cccccc;
    font-size: 0.8rem;
  }
</style>