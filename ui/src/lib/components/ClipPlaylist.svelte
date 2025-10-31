<script lang="ts">
  import type { ClipMetadata } from '../stores/system'
  import { isConnected } from '../stores/connection'
  
  interface Props {
    clips?: ClipMetadata[]
    selectedClipId?: string | null
    onSelectClip?: (clipId: string) => void
  }
  
  let { clips = [], selectedClipId = null, onSelectClip }: Props = $props()
  
  function selectClip(clipId: string) {
    onSelectClip?.(clipId)
  }
  
  function formatDuration(seconds: number): string {
    const mins = Math.floor(seconds / 60)
    const secs = Math.floor(seconds % 60)
    return `${mins}:${secs.toString().padStart(2, '0')}`
  }
  
  function formatTimestamp(timestamp: number): string {
    const date = new Date(timestamp * 1000)
    return date.toLocaleTimeString([], { 
      hour: '2-digit', 
      minute: '2-digit',
      second: '2-digit'
    })
  }
  
  function getChannelText(channels: number[]): string {
    if (channels.length === 2) return 'Both'
    return `CH${channels[0]}`
  }
  
  function getStatusColor(status: string): string {
    switch (status) {
      case 'ready': return '#00cc00'
      case 'processing': return '#cccc00'
      case 'error': return '#cc0000'
      default: return '#666666'
    }
  }
</script>

<div class="clip-playlist">
  <div class="playlist-header">
    <div class="clip-count">
      {clips.length} clip{clips.length !== 1 ? 's' : ''}
    </div>
    <div class="playlist-actions">
      <!-- Future: Add sort/filter controls -->
    </div>
  </div>
  
  <div class="playlist-content">
    {#if clips.length === 0}
      <div class="empty-playlist">
        <div class="empty-icon">📋</div>
        <div class="empty-message">No clips available</div>
        <div class="empty-instruction">Mark events during recording to create clips</div>
      </div>
    {:else}
      <div class="clip-list">
        {#each clips as clip (clip.clip_id)}
          <div 
            class="clip-item" 
            class:selected={selectedClipId === clip.clip_id}
            class:processing={clip.status === 'processing'}
            class:error={clip.status === 'error'}
            class:disabled={!$isConnected}
            onclick={() => $isConnected && selectClip(clip.clip_id)}
            role="button"
            tabindex="0"
            onkeydown={(e) => e.key === 'Enter' && $isConnected && selectClip(clip.clip_id)}
          >
            <div class="clip-main">
              <div class="clip-header">
                <div class="clip-id">{clip.clip_id}</div>
                <div class="clip-status" style="color: {getStatusColor(clip.status)}">
                  {clip.status.toUpperCase()}
                </div>
              </div>
              
              <div class="clip-metadata">
                <div class="metadata-row">
                  <span class="metadata-label">Time:</span>
                  <span class="metadata-value">{formatTimestamp(clip.start_time)}</span>
                </div>
                <div class="metadata-row">
                  <span class="metadata-label">Duration:</span>
                  <span class="metadata-value">{formatDuration(clip.duration)}</span>
                </div>
                <div class="metadata-row">
                  <span class="metadata-label">Channels:</span>
                  <span class="metadata-value">{getChannelText(clip.channels)}</span>
                </div>
              </div>
              
              {#if clip.description}
                <div class="clip-description">
                  {clip.description}
                </div>
              {/if}
            </div>
            
            <div class="clip-actions">
              {#if selectedClipId === clip.clip_id}
                <div class="selected-indicator">
                  <span class="indicator-icon">▶</span>
                  <span class="indicator-text">SELECTED</span>
                </div>
              {:else if clip.status === 'ready'}
                <div class="select-hint">
                  Click to select
                </div>
              {/if}
            </div>
          </div>
        {/each}
      </div>
    {/if}
  </div>
</div>

<style>
  .clip-playlist {
    height: 100%;
    display: flex;
    flex-direction: column;
  }
  
  .playlist-header {
    display: flex;
    justify-content: space-between;
    align-items: center;
    padding-bottom: 1rem;
    border-bottom: 1px solid #404040;
    margin-bottom: 1rem;
  }
  
  .clip-count {
    font-size: 0.9rem;
    color: #cccccc;
    font-weight: 500;
  }
  
  .playlist-content {
    flex: 1;
    overflow-y: auto;
  }
  
  .empty-playlist {
    display: flex;
    flex-direction: column;
    align-items: center;
    justify-content: center;
    height: 200px;
    text-align: center;
    color: #666666;
  }
  
  .empty-icon {
    font-size: 2.5rem;
    margin-bottom: 1rem;
  }
  
  .empty-message {
    font-size: 1.1rem;
    font-weight: 600;
    margin-bottom: 0.5rem;
  }
  
  .empty-instruction {
    font-size: 0.9rem;
    opacity: 0.7;
  }
  
  .clip-list {
    display: flex;
    flex-direction: column;
    gap: 0.75rem;
  }
  
  .clip-item {
    background: #333333;
    border: 2px solid #404040;
    border-radius: 6px;
    padding: 1rem;
    cursor: pointer;
    transition: all 0.2s ease;
    position: relative;
  }
  
  .clip-item:hover:not(.disabled) {
    border-color: #555555;
    background: #3a3a3a;
  }
  
  .clip-item.disabled {
    opacity: 0.5;
    cursor: not-allowed;
  }
  
  .clip-item.selected {
    border-color: #0066cc;
    background: #1a3d5c;
  }
  
  .clip-item.processing {
    border-color: #cccc00;
    background: #3d3d1a;
  }
  
  .clip-item.error {
    border-color: #cc0000;
    background: #3d1a1a;
  }
  
  .clip-main {
    margin-bottom: 0.75rem;
  }
  
  .clip-header {
    display: flex;
    justify-content: space-between;
    align-items: center;
    margin-bottom: 0.75rem;
  }
  
  .clip-id {
    font-weight: 600;
    color: #ffffff;
    font-size: 0.95rem;
  }
  
  .clip-status {
    font-size: 0.75rem;
    font-weight: 600;
    padding: 0.25rem 0.5rem;
    border-radius: 3px;
    background: rgba(0, 0, 0, 0.3);
  }
  
  .clip-metadata {
    display: flex;
    flex-direction: column;
    gap: 0.25rem;
  }
  
  .metadata-row {
    display: flex;
    justify-content: space-between;
    align-items: center;
    font-size: 0.8rem;
  }
  
  .metadata-label {
    color: #cccccc;
  }
  
  .metadata-value {
    color: #ffffff;
    font-weight: 500;
  }
  
  .clip-description {
    margin-top: 0.75rem;
    padding: 0.5rem;
    background: rgba(0, 0, 0, 0.3);
    border-radius: 4px;
    font-size: 0.85rem;
    color: #cccccc;
    font-style: italic;
  }
  
  .clip-actions {
    display: flex;
    justify-content: flex-end;
    align-items: center;
  }
  
  .selected-indicator {
    display: flex;
    align-items: center;
    gap: 0.5rem;
    color: #0066cc;
    font-size: 0.75rem;
    font-weight: 600;
  }
  
  .indicator-icon {
    font-size: 0.8rem;
  }
  
  .select-hint {
    font-size: 0.75rem;
    color: #888888;
    opacity: 0;
    transition: opacity 0.2s ease;
  }
  
  .clip-item:hover .select-hint {
    opacity: 1;
  }
  
  /* Custom scrollbar for playlist */
  .playlist-content::-webkit-scrollbar {
    width: 6px;
  }
  
  .playlist-content::-webkit-scrollbar-track {
    background: #2a2a2a;
    border-radius: 3px;
  }
  
  .playlist-content::-webkit-scrollbar-thumb {
    background: #555555;
    border-radius: 3px;
  }
  
  .playlist-content::-webkit-scrollbar-thumb:hover {
    background: #666666;
  }
</style>