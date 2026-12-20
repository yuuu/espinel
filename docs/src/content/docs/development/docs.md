---
title: This site
description: How the documentation site is built and published.
sidebar:
  order: 4
---

This site lives in `docs/` of the repository. It is built with
[Astro Starlight](https://starlight.astro.build) and published to GitHub
Pages by `.github/workflows/docs.yml` when `docs/` changes on `main`.

```sh
cd docs
npm ci
npm run dev     # http://localhost:4321/espinel/
npm run build   # into docs/dist/
```

Pages are Markdown under `docs/src/content/docs/`. The sidebar is set in
`docs/astro.config.mjs`; the pages under `packages/` and `development/` are
listed in the order of their `sidebar.order`. Link between pages with
relative links (`../tasks/`), so the site works under any base path.
