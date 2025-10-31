<script lang="ts">
  export let channelId: number;
  export let title: string;
  export let isRecording: boolean = false;

  // In a real implementation, this would connect to a video stream
  // For now, we'll show a placeholder with channel information
  let previewElement: HTMLDivElement;
</script>

<div class="live-preview" class:recording={isRecording}>
  <div class="preview-header">
    <h4>{title}</h4>
    <div class="recording-indicator" class:active={isRecording}>
      <span class="indicator-dot"></span>
      {isRecording ? "REC" : "STANDBY"}
    </div>
  </div>

  <div class="preview-window" bind:this={previewElement}>
    <div class="preview-placeholder">
      <div class="channel-info">
        <div class="channel-number">CH{channelId}</div>
        <div class="resolution">4K 60fps</div>
        <div class="status">{isRecording ? "RECORDING" : "NO SIGNAL"}</div>
      </div>
    </div>
  </div>

  <div class="preview-controls">
    <div class="signal-strength">
      <span class="label">Signal:</span>
      <div class="strength-bars">
        <div class="bar" class:active={isRecording}></div>
        <div class="bar" class:active={isRecording}></div>
        <div class="bar" class:active={isRecording}></div>
        <div class="bar" class:active={isRecording}></div>
      </div>
    </div>
  </div>
</div>

<style>
  .live-preview {
    background: #1a1a1a;
    border-radius: 6px;
    border: 2px solid #404040;
    overflow: hidden;
    transition: border-color 0.3s ease;
  }

  .live-preview.recording {
    border-color: #cc0000;
  }

  .preview-header {
    display: flex;
    justify-content: space-between;
    align-items: center;
    padding: 0.75rem 1rem;
    background: #333333;
    border-bottom: 1px solid #404040;
  }

  .preview-header h4 {
    margin: 0;
    color: #ffffff;
    font-size: 0.9rem;
    font-weight: 600;
  }

  .recording-indicator {
    display: flex;
    align-items: center;
    gap: 0.5rem;
    padding: 0.25rem 0.75rem;
    border-radius: 4px;
    background: #404040;
    font-size: 0.75rem;
    font-weight: 600;
    color: #cccccc;
    transition: all 0.3s ease;
  }

  .recording-indicator.active {
    background: #cc0000;
    color: #ffffff;
  }

  .indicator-dot {
    width: 6px;
    height: 6px;
    border-radius: 50%;
    background: #808080;
    transition: background-color 0.3s ease;
  }

  .recording-indicator.active .indicator-dot {
    background: #ffffff;
    animation: pulse 1s infinite;
  }

  @keyframes pulse {
    0%,
    100% {
      opacity: 1;
    }
    50% {
      opacity: 0.3;
    }
  }

  .preview-window {
    aspect-ratio: 16/9;
    background: #000000;
    position: relative;
    display: flex;
    align-items: center;
    justify-content: center;
  }

  .preview-placeholder {
    text-align: center;
    color: #666666;
  }

  .channel-info {
    display: flex;
    flex-direction: column;
    gap: 0.5rem;
  }

  .channel-number {
    font-size: 2rem;
    font-weight: bold;
    color: #888888;
  }

  .resolution {
    font-size: 0.9rem;
    color: #666666;
  }

  .status {
    font-size: 0.8rem;
    font-weight: 600;
    color: #999999;
  }

  .recording .status {
    color: #cc0000;
  }

  .preview-controls {
    padding: 0.75rem 1rem;
    background: #333333;
    border-top: 1px solid #404040;
  }

  .signal-strength {
    display: flex;
    align-items: center;
    gap: 0.75rem;
  }

  .label {
    font-size: 0.75rem;
    color: #cccccc;
  }

  .strength-bars {
    display: flex;
    gap: 2px;
  }

  .bar {
    width: 4px;
    height: 12px;
    background: #404040;
    border-radius: 1px;
    transition: background-color 0.3s ease;
  }

  .bar.active {
    background: #00cc00;
  }

  .bar:nth-child(1).active {
    background: #00cc00;
  }
  .bar:nth-child(2).active {
    background: #66cc00;
  }
  .bar:nth-child(3).active {
    background: #cccc00;
  }
  .bar:nth-child(4).active {
    background: #cc6600;
  }
</style>
