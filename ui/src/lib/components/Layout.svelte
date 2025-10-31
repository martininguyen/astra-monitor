<script lang="ts">
  import { connectionStatus } from '../stores/connection'
  
  export let title = 'Replay System - Main Control'
</script>

<div class="layout">
  <header class="header">
    <h1>{title}</h1>
    <div class="connection-status" class:connected={$connectionStatus === 'Connected'} class:error={$connectionStatus === 'Error'}>
      <span class="status-indicator"></span>
      {$connectionStatus}
    </div>
  </header>
  
  <main class="main">
    <slot />
  </main>
</div>

<style>
  .layout {
    display: flex;
    flex-direction: column;
    height: 100vh;
    background: #1a1a1a;
    color: #ffffff;
  }

  .header {
    display: flex;
    justify-content: space-between;
    align-items: center;
    padding: 1rem 2rem;
    background: #2a2a2a;
    border-bottom: 1px solid #404040;
  }

  .header h1 {
    margin: 0;
    font-size: 1.5rem;
    font-weight: 600;
  }

  .connection-status {
    display: flex;
    align-items: center;
    gap: 0.5rem;
    padding: 0.5rem 1rem;
    border-radius: 4px;
    background: #404040;
    font-size: 0.875rem;
  }

  .connection-status.connected {
    background: #1a5f1a;
    color: #90ee90;
  }

  .connection-status.error {
    background: #5f1a1a;
    color: #ff9090;
  }

  .status-indicator {
    width: 8px;
    height: 8px;
    border-radius: 50%;
    background: #808080;
  }

  .connected .status-indicator {
    background: #90ee90;
  }

  .error .status-indicator {
    background: #ff9090;
  }

  .main {
    flex: 1;
    overflow: auto;
  }
</style>