# Getting Started with Astra Node Monitor

This guide will help you deploy and use Astra Node Monitor in less than 5 minutes.

---

## Prerequisites

- Docker installed ([Get Docker](https://docs.docker.com/get-docker/))
- 2GB available RAM
- Ports 9000 and 4173 available

---

## Step 1: Deploy the Container

### Option A: Using NodeOps Marketplace (Recommended)

1. Visit [cloud.nodeops.network/marketplace](https://cloud.nodeops.network/marketplace)
2. Search for "Astra Node Monitor"
3. Click **"Deploy Template"**
4. Configure:
   - **Container Name**: `astra-monitor`
   - **Ports**:
     - `9000:9000` (WebSocket API)
     - `4173:4173` (Web Dashboard)
5. Click **"Deploy"**

### Option B: Using Docker CLI

```bash
# Pull the image
docker pull YOUR_DOCKERHUB_USERNAME/astra-monitor:latest

# Run the container
docker run -d \
  --name astra-monitor \
  -p 9000:9000 \
  -p 4173:4173 \
  YOUR_DOCKERHUB_USERNAME/astra-monitor:latest

# Verify it's running
docker ps | grep astra-monitor
```

---

## Step 2: Access the Dashboard

1. **Open your browser** to:
   ```
   http://localhost:4173
   ```
   *(Replace `localhost` with your server IP if deploying remotely)*

2. **You should see**:
   - **Connection Status**: Green "Connected" indicator in the top right
   - **Node Status**: "ONLINE" in green
   - **Live Metrics**: Bitrate ~3000-5000 Kbps
   - **Buffer Health**: 0% (green bar - healthy)
   - **Bitrate Graph**: Line chart showing data flow
   - **Event Log**: Real-time log entries

---

## Step 3: Test the Error Detection

This demo proves that Astra detects application-level failures that standard monitors miss.

### Run the Demo

1. **Click the red "Simulate Error" button** in the "Demo Controls" card

2. **Observe the immediate response**:
   - ✅ **Bitrate drops to 0 Kbps** (flatline on graph)
   - ✅ **Buffer Health spikes to 80-100%** (red bar)
   - ✅ **Status changes to "ERROR"** (red badge)
   - ✅ **Event log shows**: "FATAL: User-simulated error"

3. **What's happening behind the scenes**:
   - The GStreamer pipeline is still RUNNING
   - The Docker container is still HEALTHY
   - CPU/RAM usage appears normal
   - **But the encoder is STALLED** (data backing up in queue)

4. **Click "Reset Error"** to recover:
   - Bitrate returns to ~4000 Kbps
   - Buffer drains to 0%
   - Status returns to "ONLINE"

### Why This Matters

Standard infrastructure monitoring would report:
- Container: ✅ Running
- CPU: ✅ 20%
- RAM: ✅ 2GB
- **Conclusion**: System is healthy

**But the stream is dead.**

Astra detects this **instantly** by monitoring:
- Bitrate (0 Kbps = no output)
- Buffer fill (rising = backpressure)
- Pipeline state (internal errors)

---

## Step 4: Integrate with Your Application

Astra provides a WebSocket API for programmatic access.

### Connect from JavaScript

```javascript
const ws = new WebSocket('ws://localhost:9000');

ws.onmessage = (event) => {
  const message = JSON.parse(event.data);

  if (message.type === 'node_status') {
    const { status, bitrateKbps, bufferPercent } = message.payload;

    // Alert if buffer is critical
    if (bufferPercent > 70) {
      console.error('WARNING: Buffer at', bufferPercent, '%');
    }

    // Alert if bitrate drops
    if (bitrateKbps < 1000) {
      console.error('ERROR: Bitrate dropped to', bitrateKbps, 'Kbps');
    }
  }
};
```

### Connect from Python

```python
import websocket
import json

def on_message(ws, message):
    data = json.loads(message)
    if data['type'] == 'node_status':
        payload = data['payload']
        print(f"Status: {payload['status']}")
        print(f"Bitrate: {payload['bitrateKbps']} Kbps")
        print(f"Buffer: {payload['bufferPercent']}%")

        # Alert on critical buffer
        if payload['bufferPercent'] > 70:
            send_alert(f"Buffer critical: {payload['bufferPercent']}%")

ws = websocket.WebSocketApp(
    "ws://localhost:9000",
    on_message=on_message
)
ws.run_forever()
```

### Trigger Commands

```javascript
// Simulate an error (for testing)
ws.send(JSON.stringify({
  type: 'trigger_error',
  payload: { message: 'Testing alert system' }
}));

// Reset the error
ws.send(JSON.stringify({
  type: 'reset_error',
  payload: {}
}));
```

---

## Step 5: Production Deployment

### Recommended Configuration

1. **Enable Persistent Logging**:
   ```bash
   docker run -d \
     --name astra-monitor \
     -p 9000:9000 \
     -p 4173:4173 \
     -v /var/log/astra:/app/logs \
     YOUR_DOCKERHUB_USERNAME/astra-monitor:latest
   ```

2. **Set Environment Variables**:
   ```bash
   docker run -d \
     --name astra-monitor \
     -p 9000:9000 \
     -p 4173:4173 \
     -e BITRATE_THRESHOLD=1000 \
     -e BUFFER_WARNING=70 \
     YOUR_DOCKERHUB_USERNAME/astra-monitor:latest
   ```

3. **Monitor Container Health**:
   ```bash
   # Check health status
   docker inspect --format='{{.State.Health.Status}}' astra-monitor

   # View logs
   docker logs -f astra-monitor
   ```

---

## Common Issues

### Dashboard Won't Load

**Problem**: Browser shows "Cannot connect"

**Solution**:
```bash
# Check if container is running
docker ps | grep astra-monitor

# Check logs for errors
docker logs astra-monitor

# Ensure port 4173 is not in use
netstat -an | grep 4173
```

---

### WebSocket Connection Fails

**Problem**: Dashboard shows "Disconnected"

**Solution**:
```bash
# Verify backend is running
curl http://localhost:9000

# Check firewall rules
# Ensure port 9000 is open

# Restart container
docker restart astra-monitor
```

---

### No Bitrate Data

**Problem**: Graph shows 0 Kbps constantly

**Solution**:
- This is normal on first startup (takes 3-5 seconds to initialize)
- If it persists, check GStreamer is installed:
  ```bash
  docker exec astra-monitor gst-inspect-1.0 --version
  ```

---

## Next Steps

- **Read the full API documentation**: [API.md](API.md)
- **Watch the demo video**: [YouTube link](YOUR_YOUTUBE_LINK)
- **Join the community**: [GitHub Discussions](https://github.com/YOUR_USERNAME/astra-monitor/discussions)
- **Report issues**: [GitHub Issues](https://github.com/YOUR_USERNAME/astra-monitor/issues)

---

## Need Help?

- **Email**: support@your-domain.com
- **Discord**: [Join our server](YOUR_DISCORD_LINK)
- **GitHub**: [Open an issue](https://github.com/YOUR_USERNAME/astra-monitor/issues/new)

---

**Congratulations!** You're now monitoring GStreamer pipelines like a pro. 🎉
