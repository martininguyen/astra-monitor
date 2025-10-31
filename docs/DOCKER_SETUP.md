# Docker Setup Guide for NodeOps Submission

This guide will walk you through building and publishing your Docker image for the NodeOps marketplace.

---

## Prerequisites

1. **Docker Desktop** installed and running
   - Download: https://www.docker.com/products/docker-desktop
   - Ensure it's configured for Linux containers

2. **Docker Hub Account**
   - Sign up: https://hub.docker.com/signup
   - Note your username (you'll need it)

3. **Git Bash** (Windows only)
   - If using `build_docker.sh`, run it in Git Bash
   - Or use `build_docker.bat` in Command Prompt

---

## Step 1: Configure Your Docker Image

Open either `build_docker.sh` (Linux/Mac/Git Bash) or `build_docker.bat` (Windows CMD):

```bash
# Find this section at the top
DOCKER_USERNAME="YOUR_DOCKERHUB_USERNAME"  # ← CHANGE THIS
IMAGE_NAME="astra-monitor"                 # Keep this
VERSION="1.0.0"                            # Keep this or update
```

**Replace `YOUR_DOCKERHUB_USERNAME` with your actual Docker Hub username.**

Example:
```bash
DOCKER_USERNAME="johndoe"
```

---

## Step 2: Build the Docker Image

### On Windows (Command Prompt):

```cmd
build_docker.bat
```

### On Linux/Mac/Git Bash:

```bash
chmod +x build_docker.sh
./build_docker.sh
```

### What Happens:

1. Docker reads the `Dockerfile`
2. Installs all dependencies (GStreamer, libwebsockets, Node.js)
3. Builds the C++ backend
4. Builds the Svelte UI
5. Creates the container image (~800MB)

**This takes 5-10 minutes on first build.**

---

## Step 3: Test Locally

Before publishing, test the Docker image:

```bash
# Start the container
docker run -d \
  --name astra-test \
  -p 9000:9000 \
  -p 4173:4173 \
  YOUR_DOCKERHUB_USERNAME/astra-monitor:latest

# Check logs
docker logs -f astra-test

# Open dashboard
open http://localhost:4173  # or visit in browser

# Test the demo
# Click "Simulate Error" → should see buffer spike and bitrate drop

# Clean up when done
docker stop astra-test
docker rm astra-test
```

---

## Step 4: Push to Docker Hub

When the build script asks:

```
Do you want to push to Docker Hub? (y/n):
```

Type **`y`** and press Enter.

### What Happens:

1. You'll be prompted to log in to Docker Hub:
   ```
   Username: your-username
   Password: your-password-or-token
   ```

2. The image will be pushed (takes 5-10 minutes):
   ```
   Pushing YOUR_USERNAME/astra-monitor:1.0.0...
   Pushing YOUR_USERNAME/astra-monitor:latest...
   ```

3. Verify on Docker Hub:
   - Go to https://hub.docker.com/r/YOUR_USERNAME/astra-monitor
   - You should see your image listed

---

## Step 5: Submit to NodeOps Marketplace

Now that your Docker image is public, submit it to NodeOps:

### 5.1: Go to NodeOps Marketplace

Visit: https://cloud.nodeops.network/marketplace

### 5.2: Submit Template

Click **"Submit Template"** or **"Add Template"**

Fill in the form:

**Template Name**: Astra Node Monitor

**Docker Image**: `YOUR_DOCKERHUB_USERNAME/astra-monitor:latest`

**Description** (copy from README.md):
```
Real-time GStreamer pipeline health monitoring with application-level intelligence.
Detects encoder stalls, buffer overflows, and bitrate drops that standard
infrastructure monitors cannot see. Includes interactive dashboard, WebSocket API,
and built-in error simulation demo.
```

**Category**: Monitoring / Observability

**Ports**:
- `9000/tcp` - WebSocket API for monitoring data
- `4173/tcp` - Web dashboard interface

**Environment Variables** (optional):
- `BITRATE_THRESHOLD` - Alert threshold in Kbps (default: 1000)
- `BUFFER_WARNING` - Buffer warning percentage (default: 70)

**Documentation URL**: `https://github.com/YOUR_USERNAME/astra-monitor/blob/main/README.md`

**Getting Started URL**: `https://github.com/YOUR_USERNAME/astra-monitor/blob/main/GETTING_STARTED.md`

**Demo Video URL**: `YOUR_YOUTUBE_VIDEO_URL` (record this next)

### 5.3: Copy Template URL

After submission, NodeOps will give you a template URL like:
```
https://cloud.nodeops.network/marketplace/templates/astra-monitor-12345
```

**Copy this URL!** You'll need it for your final submission.

---

## Step 6: Update SUBMISSION.md

Open `SUBMISSION.md` and update the template URL:

```markdown
## Template URL

**NodeOps Marketplace Link**: `cloud.nodeops.network/marketplace/templates/astra-monitor-12345`
```

---

## Step 7: Record Demo Video

Create a 5-minute demo video showing:

1. **Introduction** (30 seconds)
   - What is Astra?
   - Why does it matter?

2. **Deployment** (1 minute)
   - Show NodeOps marketplace
   - Deploy the template
   - Access the dashboard

3. **Dashboard Tour** (1 minute)
   - Explain each metric
   - Show live data

4. **Error Simulation** (2 minutes)
   - Click "Simulate Error"
   - Explain what's happening
   - Show the recovery

5. **API Demo** (30 seconds)
   - Quick WebSocket connection
   - Show JSON messages

Upload to YouTube and update:
- `README.md` → Demo Video link
- `SUBMISSION.md` → Demo Video link
- `GETTING_STARTED.md` → Demo Video link

---

## Troubleshooting

### Build Fails: "Cannot find GStreamer"

**Solution**: Docker is likely using Windows containers instead of Linux.

```bash
# Right-click Docker Desktop tray icon
# Select "Switch to Linux containers"
# Retry build
```

---

### Build Fails: "Out of disk space"

**Solution**: Docker images are large (~800MB). Free up space:

```bash
# Remove old images
docker system prune -a

# Check disk usage
docker system df
```

---

### Push Fails: "Authentication required"

**Solution**: Log in to Docker Hub:

```bash
docker login
# Enter your Docker Hub username and password
```

---

### Container Won't Start

**Solution**: Check logs:

```bash
docker logs YOUR_CONTAINER_NAME
```

Common issues:
- Port 9000 or 4173 already in use
- GStreamer plugins not loading

---

## Next Steps

Once your template is live on NodeOps marketplace:

1. **Test Deployment**: Deploy from marketplace to verify it works
2. **Share**: Tweet about it, post on Reddit, share with friends
3. **Monitor**: Watch for deployments and feedback
4. **Iterate**: Improve based on user feedback

---

## Support

If you encounter issues:

1. **Check Docker logs**: `docker logs CONTAINER_NAME`
2. **Check build output**: Review error messages during build
3. **Search GitHub Issues**: https://github.com/YOUR_USERNAME/astra-monitor/issues
4. **Ask for help**: Open a new issue with details

---

## Checklist

Before final submission, verify:

- ✅ Docker image builds successfully
- ✅ Image pushed to Docker Hub
- ✅ Template submitted to NodeOps marketplace
- ✅ Template URL added to SUBMISSION.md
- ✅ Demo video recorded and uploaded
- ✅ All documentation links updated
- ✅ Tested deployment from marketplace

**Good luck with your submission!** 🚀
