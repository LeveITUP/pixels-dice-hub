# Cloudflare R2 Worker

## Setup

1. Get your Cloudflare Account ID from https://dash.cloudflare.com/
2. Save it to `~/.cf_account_id`:
   ```bash
   echo 'YOUR_ACCOUNT_ID' > ~/.cf_account_id
   ```
3. Deploy:
   ```bash
   ./deploy.sh
   ```

## Worker Script

Create a Worker in the Cloudflare dashboard and use this code:

```javascript
export default {
  async fetch(request, env) {
    const url = new URL(request.url);
    // R2 keys have no leading slash.
    let key = decodeURIComponent(url.pathname).replace(/^\/+/, '');
    if (key === '' || key.endsWith('/')) key += 'index.html';

    let object = await env.PIXELSHUB_BUCKET.get(key);

    // /settings -> /settings/index.html
    if (object === null && !key.includes('.')) {
      object = await env.PIXELSHUB_BUCKET.get(key + '/index.html');
    }
    if (object === null) {
      const notFound = await env.PIXELSHUB_BUCKET.get('404.html');
      return new Response(notFound ? notFound.body : 'Not Found', {
        status: 404,
        headers: { 'content-type': 'text/html; charset=utf-8' },
      });
    }

    // deploy.sh sets Content-Type on upload; R2 stores it in httpMetadata.
    const headers = new Headers();
    object.writeHttpMetadata(headers);
    if (!headers.has('content-type')) headers.set('content-type', 'application/octet-stream');
    headers.set('etag', object.httpEtag);
    headers.set('cache-control', key.startsWith('img/') || key.endsWith('.pdf')
      ? 'public, max-age=86400' : 'public, max-age=300');
    return new Response(object.body, { headers });
  }
};
```

## Bind R2 Bucket

In the Worker settings, bind:
- **Variable name:** `PIXELSHUB_BUCKET`
- **Bucket:** `pixelshub-docs`

## Add Route

In the Cloudflare dashboard, add a route:
- **Pattern:** `pixelshub.levelitup.tech/*`
- **Worker:** pixelshub-worker
