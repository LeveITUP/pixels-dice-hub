# Pixels Dice Hub documentation site

Source for the online user manual at <https://pixelshub.levelitup.tech>, built
with [Zola](https://www.getzola.org/). The printable PDF manual
(`pixels-dice-hub-manual.pdf`, generated from `manual.html`) lives alongside it
and is published from the same site.

## Layout

```
docs/manual/
├── config.toml           # Site config; [[extra.nav]] defines the sidebar + prev/next order
├── content/              # One Markdown page per sidebar entry (see weights)
│   ├── _index.md         # Overview (home page)
│   ├── getting-started.md
│   ├── pairing.md
│   ├── dashboard.md
│   ├── results.md
│   ├── history.md
│   ├── settings.md
│   ├── advanced.md       # Guided rolls
│   ├── web-ui.md         # Web UI + HTTP API
│   ├── hardware.md
│   ├── technical.md
│   ├── troubleshooting.md
│   └── license.md
├── templates/
│   ├── base.html         # Shell: top bar, sidebar nav, prev/next, footer
│   ├── index.html        # Home page (hero + cards)
│   ├── page.html         # Regular page with on-page TOC
│   └── section.html
├── static/
│   ├── manual.css        # Site stylesheet
│   ├── img -> ../img     # Symlink so the PDF screenshots are served at /img/
│   └── pixels-dice-hub-manual.pdf
├── img/                  # Screenshots shared by manual.html (PDF) and the site
├── manual.html           # Printable manual source
├── build.sh              # Installs Zola if missing and runs `zola build`
├── deploy.sh             # Uploads public/ to Cloudflare R2
└── CLOUDFLARE.md         # Worker + custom-domain setup
```

Screenshots are captured from the real S3 AMOLED device with the developer
tools build (see the project README). Reuse the existing images in `img/`;
`manual.html` and the site both reference them.

## Build and preview

```sh
cd docs/manual
zola serve          # http://127.0.0.1:1111/
zola build          # writes public/
```

Zola 0.23 or newer. `./build.sh` installs it if `zola` is not on the path.

## Adding a page

1. Create `content/<slug>.md` with `+++ title / description / weight +++` front matter.
2. Add `{ title = "...", path = "/<slug>/" }` to the right `[[extra.nav]]` group in
   `config.toml` — the sidebar and prev/next links are generated from that list.
3. Embed screenshots with the `.shots` grid:

   ```html
   <div class="shots">
     <figure><img src="/img/06_one_die.png" alt="One die"><figcaption>One die.</figcaption></figure>
   </div>
   ```

   Add `wide` for landscape shots or `small` for a dense gallery.

## Deploying

`deploy.sh` builds the site and PUTs every file in `public/` (HTML, CSS,
images, PDF) into the R2 bucket `pixelshub-docs`. It needs:

- an API token with R2 write access in `~/.creator.cf.tok` or `~/.cf_token`
- the account ID in `~/.cf_account_id` (or a local, git-ignored `.cf_account_id`)

```sh
./deploy.sh
```

Serving the bucket on `pixelshub.levelitup.tech` is done by a small Worker;
see `CLOUDFLARE.md`.

## License

Documentation and images: CC BY-NC 4.0 (`content/license.md`). The firmware
itself is MIT-licensed; see the repository `LICENSE`.
