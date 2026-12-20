# The site's configuration. Site-wide text (title, description, the
# repository's URL) is in src/_data/site_metadata.yml, the sidebar in
# src/_data/sidebar.yml.
Bridgetown.configure do |_config|
  # Where the site is served (Cloudflare Pages). A custom domain changes
  # this alone: every link in the site is relative to the root.
  url "https://espinel.pages.dev"

  template_engine "erb"

  # guides/tasks.md is served as /guides/tasks/.
  permalink "pretty"
end
