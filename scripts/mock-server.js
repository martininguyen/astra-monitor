/**
 * Mock WebSocket Server for Astra Monitoring
 *
 * Use this to test the UI without building the C++ backend!
 *
 * Installation:
 *   npm install ws
 *
 * Usage:
 *   node mock-server.js
 */

const WebSocket = require('ws');

const wss = new WebSocket.Server({ port: 9000 });

console.log('\n================================');
console.log('Astra Mock Server');
console.log('================================');
console.log('WebSocket server running on ws://localhost:9000');
console.log('Press Ctrl+C to stop\n');

let startTime = Date.now();
let clientCount = 0;

wss.on('connection', (ws) => {
  clientCount++;
  const clientId = clientCount;

  console.log(`[${new Date().toLocaleTimeString()}] Client ${clientId} connected`);

  // Broadcast updated client count to all clients
  wss.clients.forEach((client) => {
    if (client.readyState === WebSocket.OPEN) {
      client.send(JSON.stringify({
        type: 'client_update',
        payload: {
          connectedClients: wss.clients.size
        }
      }));
    }
  });

  // Send initial log message
  ws.send(JSON.stringify({
    type: 'node_log',
    payload: {
      level: 'INFO',
      timestamp: new Date().toISOString(),
      message: 'Mock server: Client connected successfully'
    }
  }));

  // Heartbeat - send node_status every 1 second
  const heartbeatInterval = setInterval(() => {
    const uptime = Math.floor((Date.now() - startTime) / 1000);
    const bitrate = 4000 + Math.floor(Math.random() * 1000); // Random 4000-5000

    const status = {
      type: 'node_status',
      payload: {
        status: 'ONLINE',
        pipelineState: 'PLAYING',
        uptimeSeconds: uptime,
        bitrateKbps: bitrate
      }
    };

    if (ws.readyState === WebSocket.OPEN) {
      ws.send(JSON.stringify(status));
    }
  }, 1000);

  // Randomly send warnings (10% chance every 5 seconds)
  const warningInterval = setInterval(() => {
    if (Math.random() < 0.1 && ws.readyState === WebSocket.OPEN) {
      ws.send(JSON.stringify({
        type: 'node_log',
        payload: {
          level: 'WARNING',
          timestamp: new Date().toISOString(),
          message: 'Mock server: Simulated warning - Buffer usage high'
        }
      }));
    }
  }, 5000);

  // Handle incoming messages from client
  ws.on('message', (data) => {
    try {
      const message = JSON.parse(data.toString());
      console.log(`[${new Date().toLocaleTimeString()}] Received:`, message);

      // Handle trigger_error command
      if (message.type === 'trigger_error') {
        console.log('Simulating error...');

        // Broadcast error log
        wss.clients.forEach((client) => {
          if (client.readyState === WebSocket.OPEN) {
            client.send(JSON.stringify({
              type: 'node_log',
              payload: {
                level: 'ERROR',
                timestamp: new Date().toISOString(),
                message: message.payload?.message || 'User-simulated error from dashboard'
              }
            }));

            // Also send error status
            client.send(JSON.stringify({
              type: 'node_status',
              payload: {
                status: 'ERROR',
                pipelineState: 'ERROR',
                uptimeSeconds: Math.floor((Date.now() - startTime) / 1000),
                bitrateKbps: 0
              }
            }));
          }
        });

        // After 3 seconds, return to normal
        setTimeout(() => {
          wss.clients.forEach((client) => {
            if (client.readyState === WebSocket.OPEN) {
              client.send(JSON.stringify({
                type: 'node_log',
                payload: {
                  level: 'INFO',
                  timestamp: new Date().toISOString(),
                  message: 'Mock server: Recovered from error'
                }
              }));
            }
          });
        }, 3000);
      }
    } catch (err) {
      console.error('Error parsing message:', err);
    }
  });

  ws.on('close', () => {
    console.log(`[${new Date().toLocaleTimeString()}] Client ${clientId} disconnected`);
    clientCount = Math.max(0, clientCount - 1);

    // Clear intervals
    clearInterval(heartbeatInterval);
    clearInterval(warningInterval);

    // Broadcast updated client count
    wss.clients.forEach((client) => {
      if (client.readyState === WebSocket.OPEN) {
        client.send(JSON.stringify({
          type: 'client_update',
          payload: {
            connectedClients: wss.clients.size
          }
        }));
      }
    });
  });

  ws.on('error', (error) => {
    console.error(`Client ${clientId} error:`, error);
  });
});

// Graceful shutdown
process.on('SIGINT', () => {
  console.log('\n\nShutting down...');
  wss.clients.forEach((client) => {
    client.close();
  });
  wss.close(() => {
    console.log('Server closed');
    process.exit(0);
  });
});
