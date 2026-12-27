#!/bin/bash
set -e

cd "$(dirname "$0")"

echo "Building Pixels Dice Hub documentation..."

# Install Zola if not available
if ! command -v zola &> /dev/null; then
    echo "Installing Zola..."
    if command -v cargo &> /dev/null; then
        cargo install zola 2>/dev/null || {
            echo "cargo install failed, downloading binary..."
            cd /tmp
            curl -sL "https://github.com/getzola/zola/releases/download/v0.23.6/zola-v0.23.6-x86_64-unknown-linux-musl.tar.gz" -o zola.tar.gz
            tar -xzf zola.tar.gz && sudo mv zola /usr/local/bin/
        }
    else
        echo "ERROR: Please install Zola manually or install Rust"
        exit 1
    fi
fi

echo "Building documentation..."
zola build

echo ""
echo "Documentation built successfully!"
echo "Output: public/"
echo "Preview: zola serve (in docs/manual/)"
