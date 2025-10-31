<script lang="ts">
  export let errors: string[]
  export let onClearErrors: () => void
  
  let expandedErrors = new Set<number>()
  
  function toggleError(index: number) {
    if (expandedErrors.has(index)) {
      expandedErrors.delete(index)
    } else {
      expandedErrors.add(index)
    }
    expandedErrors = expandedErrors // Trigger reactivity
  }
  
  function removeError(index: number) {
    errors.splice(index, 1)
    errors = errors // Trigger reactivity
    expandedErrors.delete(index)
    expandedErrors = expandedErrors
  }
  
  function getErrorSeverity(error: string): 'error' | 'warning' | 'info' {
    const lowerError = error.toLowerCase()
    if (lowerError.includes('critical') || lowerError.includes('failed') || lowerError.includes('error')) {
      return 'error'
    }
    if (lowerError.includes('warning') || lowerError.includes('dropped') || lowerError.includes('slow')) {
      return 'warning'
    }
    return 'info'
  }
  
  function formatTimestamp(): string {
    return new Date().toLocaleTimeString()
  }
  
  function truncateError(error: string, maxLength: number = 80): string {
    return error.length > maxLength ? error.substring(0, maxLength) + '...' : error
  }
</script>

<div class="error-display">
  <div class="error-header">
    <h4>System Alerts & Errors</h4>
    <div class="error-controls">
      {#if errors.length > 0}
        <span class="error-count">{errors.length} alert{errors.length !== 1 ? 's' : ''}</span>
        <button class="clear-btn" on:click={onClearErrors}>
          Clear All
        </button>
      {:else}
        <span class="no-errors">No alerts</span>
      {/if}
    </div>
  </div>
  
  <div class="error-list">
    {#if errors.length === 0}
      <div class="empty-state">
        <div class="empty-icon">✓</div>
        <p>System is running smoothly</p>
        <span class="empty-subtitle">No errors or warnings to display</span>
      </div>
    {:else}
      {#each errors as error, index}
        <div class="error-item {getErrorSeverity(error)}" class:expanded={expandedErrors.has(index)}>
          <div class="error-main">
            <div class="error-icon">
              {#if getErrorSeverity(error) === 'error'}
                ❌
              {:else if getErrorSeverity(error) === 'warning'}
                ⚠️
              {:else}
                ℹ️
              {/if}
            </div>
            <div class="error-content" on:click={() => toggleError(index)} on:keydown={(e) => e.key === 'Enter' && toggleError(index)} role="button" tabindex="0">
              <div class="error-message">
                {expandedErrors.has(index) ? error : truncateError(error)}
              </div>
              <div class="error-meta">
                <span class="error-time">{formatTimestamp()}</span>
                <span class="error-severity">{getErrorSeverity(error).toUpperCase()}</span>
              </div>
            </div>
            <div class="error-actions">
              <button class="expand-btn" class:expanded={expandedErrors.has(index)} on:click={() => toggleError(index)}>
                {expandedErrors.has(index) ? '▼' : '▶'}
              </button>
              <button class="remove-btn" on:click={() => removeError(index)}>
                ✕
              </button>
            </div>
          </div>
          
          {#if expandedErrors.has(index)}
            <div class="error-details">
              <div class="error-full-text">{error}</div>
              <div class="error-suggestions">
                {#if getErrorSeverity(error) === 'error'}
                  <strong>Suggested Actions:</strong>
                  <ul>
                    <li>Check system resources and hardware connections</li>
                    <li>Restart the affected pipeline if the error persists</li>
                    <li>Review system logs for additional context</li>
                  </ul>
                {:else if getErrorSeverity(error) === 'warning'}
                  <strong>Recommended:</strong>
                  <ul>
                    <li>Monitor system performance closely</li>
                    <li>Consider reducing recording quality if issues persist</li>
                  </ul>
                {/if}
              </div>
            </div>
          {/if}
        </div>
      {/each}
    {/if}
  </div>
</div>

<style>
  .error-display {
    border-top: 1px solid #404040;
  }
  
  .error-header {
    display: flex;
    justify-content: space-between;
    align-items: center;
    padding: 1rem 1.5rem;
    background: #333333;
    border-bottom: 1px solid #404040;
  }
  
  .error-header h4 {
    margin: 0;
    color: #ffffff;
    font-size: 1rem;
    font-weight: 600;
  }
  
  .error-controls {
    display: flex;
    align-items: center;
    gap: 1rem;
  }
  
  .error-count {
    font-size: 0.8rem;
    color: #aaaaaa;
  }
  
  .no-errors {
    font-size: 0.8rem;
    color: #00cc00;
  }
  
  .clear-btn {
    padding: 0.4rem 0.8rem;
    background: #cc0000;
    border: 1px solid #dd0000;
    border-radius: 4px;
    color: #ffffff;
    font-size: 0.8rem;
    cursor: pointer;
    transition: all 0.2s ease;
  }
  
  .clear-btn:hover {
    background: #dd0000;
    border-color: #ee0000;
  }
  
  .error-list {
    max-height: 300px;
    overflow-y: auto;
  }
  
  .empty-state {
    display: flex;
    flex-direction: column;
    align-items: center;
    justify-content: center;
    padding: 2rem;
    text-align: center;
  }
  
  .empty-icon {
    font-size: 2rem;
    margin-bottom: 0.5rem;
    color: #00cc00;
  }
  
  .empty-state p {
    margin: 0 0 0.5rem 0;
    color: #ffffff;
    font-weight: 500;
  }
  
  .empty-subtitle {
    font-size: 0.8rem;
    color: #aaaaaa;
  }
  
  .error-item {
    border-bottom: 1px solid #404040;
    transition: all 0.2s ease;
  }
  
  .error-item:hover {
    background: #353535;
  }
  
  .error-item.error {
    border-left: 3px solid #cc0000;
  }
  
  .error-item.warning {
    border-left: 3px solid #ffaa00;
  }
  
  .error-item.info {
    border-left: 3px solid #0066cc;
  }
  
  .error-main {
    display: flex;
    align-items: flex-start;
    gap: 0.75rem;
    padding: 1rem 1.5rem;
  }
  
  .error-content {
    flex: 1;
    min-width: 0;
    cursor: pointer;
  }
  
  .error-icon {
    font-size: 1rem;
    margin-top: 0.1rem;
  }
  

  
  .error-message {
    color: #ffffff;
    font-size: 0.9rem;
    line-height: 1.4;
    margin-bottom: 0.5rem;
    word-wrap: break-word;
  }
  
  .error-meta {
    display: flex;
    gap: 1rem;
    font-size: 0.75rem;
  }
  
  .error-time {
    color: #aaaaaa;
  }
  
  .error-severity {
    font-weight: 600;
  }
  
  .error-item.error .error-severity {
    color: #cc0000;
  }
  
  .error-item.warning .error-severity {
    color: #ffaa00;
  }
  
  .error-item.info .error-severity {
    color: #0066cc;
  }
  
  .error-actions {
    display: flex;
    gap: 0.5rem;
    align-items: flex-start;
  }
  
  .expand-btn, .remove-btn {
    padding: 0.2rem 0.4rem;
    background: transparent;
    border: 1px solid #555555;
    border-radius: 3px;
    color: #aaaaaa;
    font-size: 0.7rem;
    cursor: pointer;
    transition: all 0.2s ease;
  }
  
  .expand-btn:hover, .remove-btn:hover {
    background: #404040;
    border-color: #666666;
    color: #ffffff;
  }
  
  .expand-btn.expanded {
    background: #0066cc;
    border-color: #0088ff;
    color: #ffffff;
  }
  
  .remove-btn:hover {
    background: #cc0000;
    border-color: #dd0000;
  }
  
  .error-details {
    padding: 0 1.5rem 1rem 3.25rem;
    background: #2a2a2a;
    border-top: 1px solid #404040;
  }
  
  .error-full-text {
    color: #cccccc;
    font-size: 0.85rem;
    line-height: 1.4;
    margin-bottom: 1rem;
    font-family: monospace;
    background: #1a1a1a;
    padding: 0.75rem;
    border-radius: 4px;
    word-wrap: break-word;
  }
  
  .error-suggestions {
    font-size: 0.8rem;
    color: #aaaaaa;
  }
  
  .error-suggestions strong {
    color: #ffffff;
    display: block;
    margin-bottom: 0.5rem;
  }
  
  .error-suggestions ul {
    margin: 0;
    padding-left: 1.2rem;
  }
  
  .error-suggestions li {
    margin-bottom: 0.3rem;
    line-height: 1.3;
  }
  
  /* Scrollbar styling */
  .error-list::-webkit-scrollbar {
    width: 6px;
  }
  
  .error-list::-webkit-scrollbar-track {
    background: #2a2a2a;
  }
  
  .error-list::-webkit-scrollbar-thumb {
    background: #555555;
    border-radius: 3px;
  }
  
  .error-list::-webkit-scrollbar-thumb:hover {
    background: #666666;
  }
</style>