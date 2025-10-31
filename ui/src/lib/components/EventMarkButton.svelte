<script lang="ts">
  import { isConnected } from '../stores/connection'
  
  interface Props {
    isRecording?: boolean
    onMarkEvent?: () => void
  }
  
  let { isRecording = false, onMarkEvent }: Props = $props()
  
  let isMarking = $state(false)
  let lastMarkTime = $state(0)
  
  function handleMarkEvent() {
    if (!isRecording || isMarking || !$isConnected) return
    
    const now = Date.now()
    if (now - lastMarkTime < 1000) return // Prevent rapid clicking
    
    isMarking = true
    lastMarkTime = now
    
    onMarkEvent?.()
    
    // Visual feedback duration
    setTimeout(() => {
      isMarking = false
    }, 2000)
  }
  
  // Keyboard shortcut support
  function handleKeydown(event: KeyboardEvent) {
    if (event.code === 'Space' && event.target === document.body) {
      event.preventDefault()
      handleMarkEvent()
    }
  }
  
  // Add keyboard listener when component mounts
  import { onMount, onDestroy } from 'svelte'
  
  onMount(() => {
    if (typeof window !== 'undefined') {
      window.addEventListener('keydown', handleKeydown)
    }
  })
  
  onDestroy(() => {
    if (typeof window !== 'undefined') {
      window.removeEventListener('keydown', handleKeydown)
    }
  })
</script>

<div class="event-mark-section">
  <div class="mark-button-container">
    <button 
      class="mark-button" 
      class:recording={isRecording && $isConnected}
      class:marking={isMarking}
      class:disabled={!isRecording || !$isConnected}
      onclick={handleMarkEvent}
      disabled={!isRecording || !$isConnected}
    >
      <div class="button-content">
        <div class="mark-icon">
          {#if isMarking}
            ✓
          {:else}
            ⚫
          {/if}
        </div>
        <div class="button-text">
          {#if isMarking}
            EVENT MARKED
          {:else if !$isConnected}
            DISCONNECTED
          {:else if isRecording}
            MARK EVENT
          {:else}
            NOT RECORDING
          {/if}
        </div>
      </div>
      
      {#if isMarking}
        <div class="success-pulse"></div>
      {/if}
    </button>
  </div>
  
  <div class="event-info">
    <div class="info-row">
      <span class="label">Pre-roll:</span>
      <span class="value">15 seconds</span>
    </div>
    <div class="info-row">
      <span class="label">Channels:</span>
      <span class="value">Both (1 & 2)</span>
    </div>
    <div class="info-row">
      <span class="label">Shortcut:</span>
      <span class="value">Spacebar</span>
    </div>
  </div>
  
  <div class="recording-status" class:active={isRecording && $isConnected}>
    <div class="status-indicator"></div>
    <span class="status-text">
      {#if !$isConnected}
        Disconnected from server
      {:else if isRecording}
        Ready to mark events
      {:else}
        Start recording to enable
      {/if}
    </span>
  </div>
</div>

<style>
  .event-mark-section {
    display: flex;
    flex-direction: column;
    gap: 1.5rem;
  }
  
  .mark-button-container {
    display: flex;
    justify-content: center;
  }
  
  .mark-button {
    position: relative;
    width: 200px;
    height: 80px;
    border: none;
    border-radius: 12px;
    background: #404040;
    color: #cccccc;
    font-size: 1rem;
    font-weight: 600;
    cursor: pointer;
    transition: all 0.3s ease;
    overflow: hidden;
  }
  
  .mark-button:hover:not(.disabled) {
    background: #505050;
    transform: translateY(-2px);
  }
  
  .mark-button.recording {
    background: #cc0000;
    color: #ffffff;
    box-shadow: 0 4px 20px rgba(204, 0, 0, 0.3);
  }
  
  .mark-button.recording:hover {
    background: #dd0000;
    box-shadow: 0 6px 25px rgba(204, 0, 0, 0.4);
  }
  
  .mark-button.marking {
    background: #00cc00;
    color: #ffffff;
    animation: markSuccess 2s ease-out;
  }
  
  .mark-button.disabled {
    cursor: not-allowed;
    opacity: 0.5;
  }
  
  @keyframes markSuccess {
    0% {
      background: #00cc00;
      transform: scale(1);
    }
    50% {
      background: #00ff00;
      transform: scale(1.05);
    }
    100% {
      background: #00cc00;
      transform: scale(1);
    }
  }
  
  .button-content {
    display: flex;
    flex-direction: column;
    align-items: center;
    gap: 0.5rem;
    position: relative;
    z-index: 2;
  }
  
  .mark-icon {
    font-size: 1.5rem;
    transition: all 0.3s ease;
  }
  
  .button-text {
    font-size: 0.9rem;
    font-weight: 700;
    letter-spacing: 0.5px;
  }
  
  .success-pulse {
    position: absolute;
    top: 50%;
    left: 50%;
    width: 100%;
    height: 100%;
    border-radius: 12px;
    background: rgba(0, 255, 0, 0.3);
    transform: translate(-50%, -50%);
    animation: pulse 2s ease-out;
    z-index: 1;
  }
  
  @keyframes pulse {
    0% {
      transform: translate(-50%, -50%) scale(1);
      opacity: 1;
    }
    100% {
      transform: translate(-50%, -50%) scale(1.5);
      opacity: 0;
    }
  }
  
  .event-info {
    background: #333333;
    border-radius: 6px;
    padding: 1rem;
    border: 1px solid #404040;
  }
  
  .info-row {
    display: flex;
    justify-content: space-between;
    align-items: center;
    padding: 0.25rem 0;
    font-size: 0.85rem;
  }
  
  .info-row:not(:last-child) {
    border-bottom: 1px solid #404040;
    margin-bottom: 0.5rem;
    padding-bottom: 0.75rem;
  }
  
  .label {
    color: #cccccc;
  }
  
  .value {
    color: #ffffff;
    font-weight: 600;
  }
  
  .recording-status {
    display: flex;
    align-items: center;
    gap: 0.75rem;
    padding: 0.75rem 1rem;
    border-radius: 6px;
    background: #333333;
    border: 1px solid #404040;
    transition: all 0.3s ease;
  }
  
  .recording-status.active {
    background: #1a4d1a;
    border-color: #00cc00;
  }
  
  .status-indicator {
    width: 10px;
    height: 10px;
    border-radius: 50%;
    background: #666666;
    transition: all 0.3s ease;
  }
  
  .recording-status.active .status-indicator {
    background: #00cc00;
    animation: statusPulse 2s infinite;
  }
  
  @keyframes statusPulse {
    0%, 100% { opacity: 1; }
    50% { opacity: 0.3; }
  }
  
  .status-text {
    font-size: 0.85rem;
    color: #cccccc;
    font-weight: 500;
  }
  
  .recording-status.active .status-text {
    color: #ffffff;
  }
</style>