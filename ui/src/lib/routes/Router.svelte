<script lang="ts">
  import { Route } from 'svelte-routing'
  
  import Layout from '../components/Layout.svelte'
  import MainControl from './MainControl.svelte'
  import PlaybackControl from './PlaybackControl.svelte'
  import SystemMonitoring from './SystemMonitoring.svelte'
</script>

<Layout>
  <Route path="/" component={MainControl} />
  <Route path="/playback" component={PlaybackControl} />
  <Route path="/monitoring" component={SystemMonitoring} />
</Layout>