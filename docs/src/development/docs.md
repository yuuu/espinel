---
layout: doc
title: This site
description: How the documentation site is built and published.
---

This site lives in `docs/` of the repository. It is built with
[Bridgetown](https://www.bridgetownrb.com), searched with
[Pagefind](https://pagefind.app), and published on Cloudflare Pages.

```sh
cd docs
bundle install
npm ci
bin/bridgetown start   # http://localhost:4000, rebuilt on every change
bundle exec rake       # build into docs/output/, as Cloudflare Pages does
```

Search works only on the built site: `rake` builds Pagefind's index after
the pages, and `bin/bridgetown start` does not. `bundle exec rake serve`
builds the site and serves it with search at http://localhost:1414.

## Where things are

| Path | |
|---|---|
| `src/**/*.md` | the pages (`layout: doc`, a `title` and a `description`) |
| `src/index.md` | the landing page (`layout: home`; its cards are in the front matter) |
| `src/_data/sidebar.yml` | the sidebar, in order; previous and next links follow it |
| `src/_data/site_metadata.yml` | the title, description and repository URL |
| `src/_layouts/`, `src/_partials/` | the HTML (ERB) |
| `frontend/styles/` | the CSS: colours for both themes, Rouge's syntax colours |
| `config/initializers.rb` | the site's URL |

A new page needs an entry in `sidebar.yml`. Link between pages with
relative links (`../tasks/`). A callout is a blockquote with a class:

```markdown
> **Caution**
>
> Close each `SSLSocket`.
{: .callout .caution}
```

## Publishing

Cloudflare Pages builds the site from the repository:

| Setting | Value |
|---|---|
| Root directory | `docs` |
| Build command | `bundle exec rake` |
| Build output directory | `output` |
| Build watch paths | include `docs/*` |

It reads Ruby's version from `docs/.ruby-version` and Node's from
`docs/.node-version`. Each pull request gets a preview URL. GitHub Actions
(`.github/workflows/docs.yml`) builds the site on pull requests that change
`docs/`, so a broken build shows up in the pull request too.
