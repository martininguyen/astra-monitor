<script lang="ts">
  import type { PlaybackState, ClipMetadata } from '../stores/system'
  import PlaybackControls from './PlaybackControls.svelte'
  
  interface Props {
    playbackState: PlaybackState
    selectedClipId: string | null
    selectedClip: ClipMetadata | null
  }
  
  let { playbackState, selectedClipId, selectedClip }: Props = $props()
</script>

<div class="replay-window">
  <div class="replay-header">
    <h4>Replay Output</h4>
    <div class="playback-status" class:playing={playbackState.is_playing}>
      <span class="status-indicator"></span>
      {playbackState.is_playing ? 'PLAYING' : 'STOPPED'}
    </div>
  </div>
  
  <div class="replay-viewport">
    {#if selectedClipId && playbackState.current_clip_id}
      <div class="replay-content">
        <div class="clip-info">
          <div class="clip-id">Clip: {playbackState.current_clip_id}</div>
          <div class="angle-info">Angle: {playbackState.current_angle}</div>
          <div class="speed-info">Speed: {playbackState.speed}x</div>
        </div>
        
        <!-- Video placeholder - in real implementation this would be actual video -->
        <div class="video-placeholder">
          <div class="playback-indicator" class:playing={playbackState.is_playing}>
            {#if playbackState.is_playing}
              <div class="play-icon">▶</div>
            {:else}
              <div class="pause-icon">⏸</div>
            {/if}
          </div>
        </div>
      </div>
    {:else}
      <div class="no-clip-selected">
        <div class="standby-message">
          <div class="standby-icon">⏹</div>
          <div class="message">No clip selected</div>
          <div class="instruction">Select a clip from the playlist to begin playback</div>
        </div>
      </div>
    {/if}
  </div>
  
  <div class="replay-controls">
    <PlaybackControls {playbackState} {selectedClip} />
  </div>
</div>

<style>
  .replay-window {
    background: #1a1a1a;
    border-radius: 6px;
    border: 2px solid #404040;
    overflow: hidden;
    height: 100%;
    display: flex;
    flex-direction: column;
  }
  
  .replay-header {
    display: flex;
    justify-content: space-between;
    align-items: center;
    padding: 0.75rem 1rem;
    background: #333333;
    border-bottom: 1px solid #404040;
  }
  
  .replay-header h4 {
    margin: 0;
    color: #ffffff;
    font-size: 0.9rem;
    font-weight: 600;
  }
  
  .playback-status {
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
  
  .playback-status.playing {
    background: #006600;
    color: #ffffff;
  }
  
  .status-indicator {
    width: 6px;
    height: 6px;
    border-radius: 50%;
    background: #808080;
    transition: background-color 0.3s ease;
  }
  
  .playback-status.playing .status-indicator {
    background: #00ff00;
  }
  
  .replay-viewport {
    flex: 1;
    background: #000000;
    position: relative;
    display: flex;
    align-items: center;
    justify-content: center;
  }
  
  .replay-content {
    width: 100%;
    height: 100%;
    position: relative;
  }
  
  .clip-info {
    position: absolute;
    top: 1rem;
    left: 1rem;
    display: flex;
    flex-direction: column;
    gap: 0.25rem;
    background: rgba(0, 0, 0, 0.7);
    padding: 0.5rem;
    border-radius: 4px;
    font-size: 0.75rem;
    color: #ffffff;
    z-index: 10;
  }
  
  .video-placeholder {
    width: 100%;
    height: 100%;
    display: flex;
    align-items: center;
    justify-content: center;
    background: #111111;
  }
  
  .playback-indicator {
    display: flex;
    align-items: center;
    justify-content: center;
    width: 80px;
    height: 80px;
    border-radius: 50%;
    background: rgba(255, 255, 255, 0.1);
    color: #ffffff;
    font-size: 2rem;
    transition: all 0.3s ease;
  }
  
  .playback-indicator.playing {
    background: rgba(0, 255, 0, 0.2);
    color: #00ff00;
  }
  
  .no-clip-selected {
    display: flex;
    align-items: center;
    justify-content: center;
    width: 100%;
    height: 100%;
  }
  
  .standby-message {
    text-align: center;
    color: #666666;
  }
  
  .standby-icon {
    font-size: 3rem;
    margin-bottom: 1rem;
  }
  
  .message {
    font-size: 1.1rem;
    font-weight: 600;
    margin-bottom: 0.5rem;
  }
  
  .instruction {
    font-size: 0.9rem;
    opacity: 0.7;
  }
  
  .replay-controls {
    padding: 1rem;
    background: #333333;
    border-top: 1px solid #404040;
  }
  

</style>