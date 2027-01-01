#!/bin/bash
set -e

cd "$(dirname "$0")"

# Configuration
BUCKET_NAME="pixelshub-docs"

# Get API token from ~/.creator.cf.tok (has R2/Workers permissions)
API_TOKEN=$(cat ~/.creator.cf.tok 2>/dev/null || cat ~/.cf_token)
ACCOUNT_ID=$(cat ~/.cf_account_id 2>/dev/null || cat .cf_account_id 2>/dev/null)

if [ -z "$ACCOUNT_ID" ]; then
    echo "ERROR: ~/.cf_account_id not found"
    echo "Please create it with your Cloudflare Account ID"
    exit 1
fi

echo "=== Pixels Dice Hub Documentation Deployment ==="
echo "Account: $ACCOUNT_ID"
echo "Bucket: $BUCKET_NAME"

# Create bucket if it doesn't exist
echo ""
echo "Ensuring R2 bucket exists..."
RESPONSE=$(curl -s -w "\nHTTP:%{http_code}" -X PUT \
    "https://api.cloudflare.com/client/v4/accounts/$ACCOUNT_ID/r2/buckets/$BUCKET_NAME" \
    -H "Authorization: Bearer $API_TOKEN")

HTTP_CODE=$(echo "$RESPONSE" | grep "HTTP:" | sed 's/HTTP://')
if [ "$HTTP_CODE" = "200" ] || [ "$HTTP_CODE" = "204" ]; then
    echo "Bucket ready"
elif [ "$HTTP_CODE" = "400" ] || [ "$HTTP_CODE" = "409" ]; then
    # Bucket already exists (409 is "Conflict" - bucket exists)
    echo "Bucket already exists"
else
    echo "ERROR: Failed to create bucket (HTTP $HTTP_CODE)"
    exit 1
fi

# Package firmware images for the browser flasher (skips boards without a build)
echo ""
echo "Packaging firmware..."
../../tools/package-firmware.sh

# Build the site (fresh output so deleted pages don't linger locally)
echo ""
echo "Building documentation..."
zola build --force
echo "Build complete"

# Upload to R2
echo ""
echo "Uploading to R2..."
cd public

# Upload every built file (the symlinked img/ directory is followed by -L).
find -L . -type f ! -path "./.*" -print0 | while IFS= read -r -d '' FILE; do
    REL_PATH="${FILE#./}"

    case "$REL_PATH" in
        *.html) CONTENT_TYPE="text/html; charset=utf-8" ;;
        *.css)  CONTENT_TYPE="text/css; charset=utf-8" ;;
        *.js)   CONTENT_TYPE="application/javascript; charset=utf-8" ;;
        *.json) CONTENT_TYPE="application/json" ;;
        *.xml)  CONTENT_TYPE="application/xml" ;;
        *.txt)  CONTENT_TYPE="text/plain; charset=utf-8" ;;
        *.png)  CONTENT_TYPE="image/png" ;;
        *.jpg|*.jpeg) CONTENT_TYPE="image/jpeg" ;;
        *.svg)  CONTENT_TYPE="image/svg+xml" ;;
        *.ico)  CONTENT_TYPE="image/x-icon" ;;
        *.webp) CONTENT_TYPE="image/webp" ;;
        *.pdf)  CONTENT_TYPE="application/pdf" ;;
        *.bin)  CONTENT_TYPE="application/octet-stream" ;;
        *.woff2) CONTENT_TYPE="font/woff2" ;;
        *.woff) CONTENT_TYPE="font/woff" ;;
        *)      CONTENT_TYPE="application/octet-stream" ;;
    esac

    HTTP_CODE=$(curl -s -o /dev/null -w "%{http_code}" -X PUT \
        "https://api.cloudflare.com/client/v4/accounts/$ACCOUNT_ID/r2/buckets/$BUCKET_NAME/objects/$REL_PATH" \
        -H "Authorization: Bearer $API_TOKEN" \
        -H "Content-Type: $CONTENT_TYPE" \
        --data-binary "@$FILE")

    if [ "$HTTP_CODE" = "200" ]; then
        echo "  ✓ $REL_PATH"
    else
        echo "  ✗ $REL_PATH (HTTP $HTTP_CODE)"
        exit 1
    fi
done

cd ..

echo ""
echo "=== Deployment Complete ==="
echo "R2 bucket URL: https://$ACCOUNT_ID.r2.dev/$BUCKET_NAME/"
echo ""
echo "To serve via pixelshub.levelitup.tech:"
echo "1. Create Worker via dashboard or API"
echo "2. Bind R2 bucket: PIXELSHUB_BUCKET = bucket name"
echo "3. Add route: pixelshub.levelitup.tech -> worker"
