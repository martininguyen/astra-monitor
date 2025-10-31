#!/bin/bash
# Docker Build and Publish Script for NodeOps Submission

set -e  # Exit on error

echo "================================"
echo "Astra Node Monitor - Docker Build"
echo "================================"
echo ""

# Configuration - UPDATE THESE
DOCKER_USERNAME="YOUR_DOCKERHUB_USERNAME"
IMAGE_NAME="astra-monitor"
VERSION="1.0.0"

# Full image name
FULL_IMAGE="${DOCKER_USERNAME}/${IMAGE_NAME}:${VERSION}"
LATEST_IMAGE="${DOCKER_USERNAME}/${IMAGE_NAME}:latest"

echo "Building Docker image..."
echo "Image: ${FULL_IMAGE}"
echo ""

# Build the image
docker build -t ${FULL_IMAGE} -t ${LATEST_IMAGE} .

echo ""
echo "✅ Build complete!"
echo ""
echo "To test the image locally:"
echo "  docker run -d -p 9000:9000 -p 4173:4173 --name astra-test ${LATEST_IMAGE}"
echo "  open http://localhost:4173"
echo ""

read -p "Do you want to push to Docker Hub? (y/n): " -n 1 -r
echo ""

if [[ $REPLY =~ ^[Yy]$ ]]
then
    echo ""
    echo "Logging in to Docker Hub..."
    docker login

    echo ""
    echo "Pushing ${FULL_IMAGE}..."
    docker push ${FULL_IMAGE}

    echo ""
    echo "Pushing ${LATEST_IMAGE}..."
    docker push ${LATEST_IMAGE}

    echo ""
    echo "================================"
    echo "✅ SUCCESS!"
    echo "================================"
    echo ""
    echo "Your image is now available at:"
    echo "  docker pull ${LATEST_IMAGE}"
    echo ""
    echo "Next steps:"
    echo "1. Go to https://cloud.nodeops.network/marketplace"
    echo "2. Submit your template with image: ${LATEST_IMAGE}"
    echo "3. Add the marketplace URL to SUBMISSION.md"
    echo ""
else
    echo ""
    echo "Skipping Docker Hub push."
    echo "You can push later with:"
    echo "  docker push ${FULL_IMAGE}"
    echo "  docker push ${LATEST_IMAGE}"
fi

echo ""
echo "Build script complete!"
