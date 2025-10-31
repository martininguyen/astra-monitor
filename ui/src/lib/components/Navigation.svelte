<script lang="ts">
  import { link } from 'svelte-routing'
  
  let currentPath = '/'
  
  // Update current path when location changes
  if (typeof window !== 'undefined') {
    currentPath = window.location.pathname
    window.addEventListener('popstate', () => {
      currentPath = window.location.pathname
    })
  }
</script>

<nav class="navigation">
  <a href="/" use:link class:active={currentPath === '/'}>
    Main Control
  </a>
  <a href="/playback" use:link class:active={currentPath === '/playback'}>
    Playback
  </a>
  <a href="/monitoring" use:link class:active={currentPath === '/monitoring'}>
    Monitoring
  </a>
</nav>

<style>
  .navigation {
    display: flex;
    gap: 1rem;
    padding: 1rem 2rem;
    background: #2a2a2a;
    border-bottom: 1px solid #404040;
  }

  a {
    padding: 0.5rem 1rem;
    text-decoration: none;
    color: #cccccc;
    border-radius: 4px;
    transition: all 0.2s ease;
  }

  a:hover {
    background: #3a3a3a;
    color: #ffffff;
  }

  a.active {
    background: #0066cc;
    color: #ffffff;
  }
</style>