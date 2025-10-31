Let's get this done. This is a high-level, fast-execution plan.

The entire architecture hinges on a simple, well-defined **JSON-based websocket protocol**. This is your "API" between the C++ node and the Svelte dashboard.

### Phase 1: The "Astra" WebSocket API (The Contract)

Define this first. Everything you build will read or write this JSON.

#### A. Server-to-Client Messages (C++ -\> Svelte)

You only need three message types, pushed from the server.

1.  **The "Heartbeat" (Use Case 1: Proof-of-Work)**

      * Sent every 1 second to all connected dashboards.
      * **Purpose:** Proves the node is alive and processing.

    <!-- end list -->

    ```json
    {
      "type": "node_status",
      "payload": {
        "status": "ONLINE",
        "pipelineState": "PLAYING",
        "uptimeSeconds": 1245,
        "bitrateKbps": 4512
      }
    }
    ```

2.  **The "Alert" (Use Case 2: Health & Debugging)**

      * Sent *only* when a GStreamer event (error, warning) happens.
      * **Purpose:** Instant, real-time logging.

    <!-- end list -->

    ```json
    {
      "type": "node_log",
      "payload": {
        "level": "ERROR",
        "timestamp": "2025-10-30T17:00:00Z",
        "message": "GStreamer error: Failed to initialize element 'x264enc'."
      }
    }
    ```

3.  **The "Connection Update" (Use Case 3: Client Monitoring)**

      * Sent *only* when a new dashboard connects or disconnects from your `libwebsocket` server.
      * **Purpose:** Shows how many "monitors" (admins) are watching this node.

    <!-- end list -->

    ```json
    {
      "type": "client_update",
      "payload": {
        "connectedClients": 3
      }
    }
    ```

    *(Note: For the demo, this "client count" can simulate "live viewers" as we discussed.)*

#### B. Client-to-Server Messages (Svelte -\> C++)

You only need one, for the demo.

1.  **The "Demo Trigger"**
      * Sent from Svelte when you click the "Simulate Error" button.
      * **Purpose:** To force the backend to send an "Alert" message for the demo video.
    <!-- end list -->
    ```json
    {
      "type": "trigger_error",
      "payload": {
        "message": "User-simulated error from dashboard."
      }
    }
    ```

-----

### Phase 2: Backend Architecture (C++ / GStreamer / libwebsocket)

**Goal:** Create one C++ executable that runs GStreamer, hosts the `libwebsocket` server, and pushes the JSON messages.

**Structure (Multi-threaded):**

1.  **Main Thread / `libwebsocket` Server:**

      * Initializes and runs the `libwebsocket` server loop (`lws_service`).
      * Manages the list of connected clients (dashboards).
      * Needs a thread-safe queue or a function to **broadcast** a JSON string to all clients.
      * **Handles `on_connect` / `on_disconnect`:** When a client joins/leaves, update your `connectedClients` counter and broadcast the `client_update` JSON message.
      * **Handles `on_message`:** Listen for the `trigger_error` JSON. When you get it, manually create and broadcast a `node_log` (ERROR) message and a `node_status` (status: "ERROR") message.

2.  **Thread 2: GStreamer Pipeline (`std::thread`)**

      * **The "Work":** This thread's job is to run the pipeline.
      * `gst_parse_launch("videotestsrc ! x264enc ! fakesink", &error);`
      * `gst_element_set_state(pipeline, GST_STATE_PLAYING);`
      * Get the pipeline's **Bus** (`gst_element_get_bus`).
      * Set up a **Bus Watch** (`gst_bus_add_watch`) to listen for messages *asynchronously*.

3.  **Thread 3: GStreamer Monitor (`std::thread`)**

      * **The "Heartbeat":** This is a simple loop: `while(true) { ... std::this_thread::sleep_for(1s); }`
      * **Inside the loop:**
          * Calculate `uptimeSeconds`.
          * Get `pipelineState` (e.g., `gst_element_get_state`).
          * **Hackathon Shortcut:** Don't query GStreamer for bitrate. It's too complex. Just generate a random number: `bitrateKbps = 4000 + (rand() % 1000);`
          * Build the `node_status` JSON string.
          * Call the `libwebsocket` server's "broadcast" function to send it.

**How to Handle GStreamer Errors (Use Case 2):**

  * This happens in the **Bus Watch callback function** you set up in Thread 2.
  * This callback will be triggered by GStreamer *from its own thread*.
  * `if (GST_MESSAGE_TYPE(msg) == GST_MESSAGE_ERROR || GST_MESSAGE_TYPE(msg) == GST_MESSAGE_WARNING)`:
      * Parse the error message (`gst_message_parse_error`).
      * Build the `node_log` JSON string.
      * **Crucially:** Call your `libwebsocket` server's "broadcast" function *from this callback*. This makes it instantaneous.
      * Also broadcast a `node_status` message with `status: "ERROR"`.

-----

### Phase 3: Frontend Architecture (Svelte / TypeScript)

**Goal:** A single-page dashboard that connects to the websocket and reacts to incoming JSON.

**Structure (Use Svelte Stores):**

1.  **`src/lib/services/AstraNodeService.ts` (The Brain)**

      * This service manages the WebSocket connection and the stores.
      * Create your Svelte stores:
        ```typescript
        import { writable } from 'svelte/store';
        export const nodeStatus = writable<NodeStatusPayload | null>(null);
        export const nodeLogs = writable<NodeLogPayload[]>([]);
        export const clientCount = writable<number>(0);
        ```
      * Create a `connect()` function:
          * `const socket = new WebSocket("ws://your_node_ip:port");`
          * `socket.onmessage = (event) => { ... }`
          * Inside `onmessage`, parse the JSON. Use a `switch(data.type)`:
              * `case "node_status": nodeStatus.set(data.payload); break;`
              * `case "node_log": nodeLogs.update(logs => [data.payload, ...logs]); break;` (Prepends new log)
              * `case "client_update": clientCount.set(data.payload.connectedClients); break;`
      * Create a `sendTriggerError()` function:
          * `socket.send(JSON.stringify({ type: "trigger_error", ... }));`

2.  **`src/routes/+page.svelte` (The Main UI)**

      * Call `AstraNodeService.connect()` in the `onMount` lifecycle hook.
      * Your entire UI is now just a reactive reflection of the stores.

    <!-- end list -->

    ```svelte
    <script lang="ts">
      import { onMount } from 'svelte';
      import { nodeStatus, nodeLogs, clientCount } from '$lib/services/AstraNodeService';
      import { connect, sendTriggerError } from '$lib/services/AstraNodeService';

      onMount(connect);
    </script>

    {#if $nodeStatus}
      <h1>Node Status: {$nodeStatus.status}</h1>
      <p>Bitrate: {$nodeStatus.bitrateKbps} Kbps</p>
      <p>Uptime: {$nodeStatus.uptimeSeconds}s</p>
    {:else}
      <h1>Connecting...</h1>
    {/if}

    <p>Live Monitors: {$clientCount}</p>

    <button on:click={sendTriggerError}>Simulate Error</button>
    <div class="log-feed">
      {#each $nodeLogs as log (log.timestamp)}
        <p class={log.level}>{log.message}</p>
      {/each}
    </div>
    ```

You have the complete plan. Godspeed.