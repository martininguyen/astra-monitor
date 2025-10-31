<script lang="ts">
  import { recordingState, playbackState, clips } from '../stores/system'
  import { connectionStatus, isConnected } from '../stores/connection'
  import { sendCommand } from '../api'
  import LivePreview from '../components/LivePreview.svelte'
  import ReplayWindow from '../components/ReplayWindow.svelte'
  import EventMarkButton from '../components/EventMarkButton.svelte'
  import ClipPlaylist from '../components/ClipPlaylist.svelte'
  import SystemMonitor from '../components/SystemMonitor.svelte'
  
  let selectedClipId: string | null = null
  
  // Get selected clip object
  $: selectedClip = selectedClipId ? $clips.find(clip => clip.clip_id === selectedClipId) || null : null
  
  // Handle clip selection
  function handleClipSelect(clipId: string) {
    selectedClipId = clipId
    sendCommand('select_clip', { clip_id: clipId })
      .catch(error => console.error('Failed to select clip:', error))
  }
  
  // Handle event marking
  function handleMarkEvent() {
    sendCommand('mark_event', { 
      channels: [1, 2], 
      pre_roll_seconds: 15,
      description: 'Manual event mark'
    }).catch(error => console.error('Failed to mark event:', error))
  }
</script>

<div class="main-control">
  <!-- Connection Status Bar -->
  <div class="connection-status-bar" class:connected={$isConnected} class:disconnected={!$isConnected}>
    <div class="status-indicator"></div>
    <span class="status-text">{$connectionStatus}</span>
    {#if !$isConnected}
      <span class="status-message">All controls are disabled until connection is restored</span>
    {/if}
  </div>
  
  <div class="main-content">
    <div class="video-section">
      <!-- Live Preview Windows -->
      <div class="preview-section">
        <h3>Live Inputs</h3>
        <div class="preview-grid">
          <LivePreview 
            channelId={1} 
            title="Channel 1" 
            isRecording={$recordingState.channel1_recording}
          />
          <LivePreview 
            channelId={2} 
            title="Channel 2" 
            isRecording={$recordingState.channel2_recording}
          />
        </div>
      </div>
      
      <!-- Replay Window -->
      <div class="replay-section">
        <h3>Replay Output</h3>
        <ReplayWindow 
          playbackState={$playbackState}
          selectedClipId={selectedClipId}
          selectedClip={selectedClip}
        />
      </div>
    </div>
    
    <div class="control-section">
      <!-- Event Marking -->
      <div class="event-section">
        <h3>Event Control</h3>
        <EventMarkButton 
          onMarkEvent={handleMarkEvent}
          isRecording={$recordingState.channel1_recording || $recordingState.channel2_recording}
        />
      </div>
      
      <!-- Clip Playlist -->
      <div class="playlist-section">
        <h3>Clip Playlist</h3>
        <ClipPlaylist 
          clips={$clips}
          selectedClipId={selectedClipId}
          onSelectClip={handleClipSelect}
        />
      </div>
      
      <!-- System Monitor -->
      <div class="monitor-section">
        <SystemMonitor />
      </div>
    </div>
  </div>
</div>

<style>
  .main-control {
    display: flex;
    flex-direction: column;
    gap: 1rem;
    padding: 2rem;
    height: calc(100vh - 140px); /* Account for header and nav */
  }
  
  .connection-status-bar {
    display: flex;
    align-items: center;
    gap: 0.75rem;
    padding: 0.75rem 1rem;
    border-radius: 6px;
    font-size: 0.85rem;
    font-weight: 600;
    transition: all 0.3s ease;
  }
  
  .connection-status-bar.connected {
    background: #1a4d1a;
    border: 1px solid #00cc00;
    color: #ffffff;
  }
  
  .connection-status-bar.disconnected {
    background: #4d1a1a;
    border: 1px solid #cc0000;
    color: #ffffff;
  }
  
  .status-indicator {
    width: 8px;
    height: 8px;
    border-radius: 50%;
    transition: all 0.3s ease;
  }
  
  .connection-status-bar.connected .status-indicator {
    background: #00cc00;
    animation: connectedPulse 2s infinite;
  }
  
  .connection-status-bar.disconnected .status-indicator {
    background: #cc0000;
    animation: disconnectedPulse 1s infinite;
  }
  
  @keyframes connectedPulse {
    0%, 100% { opacity: 1; }
    50% { opacity: 0.5; }
  }
  
  @keyframes disconnectedPulse {
    0%, 100% { opacity: 1; }
    50% { opacity: 0.3; }
  }
  
  .status-message {
    margin-left: auto;
    font-size: 0.8rem;
    opacity: 0.8;
  }
  
  .main-content {
    display: grid;
    grid-template-columns: 2fr 1fr;
    gap: 2rem;
    flex: 1;
  }
  
  .video-section {
    display: flex;
    flex-direction: column;
    gap: 2rem;
  }
  
  .control-section {
    display: flex;
    flex-direction: column;
    gap: 2rem;
  }
  
  .preview-section,
  .replay-section,
  .event-section,
  .playlist-section {
    background: #2a2a2a;
    border-radius: 8px;
    padding: 1.5rem;
    border: 1px solid #404040;
  }
  
  .preview-grid {
    display: grid;
    grid-template-columns: 1fr 1fr;
    gap: 1rem;
  }
  
  h3 {
    margin: 0 0 1rem 0;
    color: #ffffff;
    font-size: 1.1rem;
    font-weight: 600;
  }
  
  .replay-section {
    flex: 1;
  }
  
  .playlist-section {
    flex: 1;
    min-height: 300px;
  }
  
  .monitor-section {
    flex: 1;
    min-height: 400px;
  }
  
  @media (max-width: 1200px) {
    .main-control {
      grid-template-columns: 1fr;
      grid-template-rows: auto auto;
    }
    
    .preview-grid {
      grid-template-columns: 1fr;
    }
  }
</style>