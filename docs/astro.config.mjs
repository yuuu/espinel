// @ts-check
import { defineConfig } from 'astro/config';
import starlight from '@astrojs/starlight';

// Where the site is served. GitHub Pages of yuuu/espinel for now; a
// custom domain or another repository changes these two (and the links
// to the repository below).
const site = 'https://yuuu.github.io';
const base = '/espinel';
const repository = 'https://github.com/yuuu/espinel';

export default defineConfig({
	site,
	base,
	integrations: [
		starlight({
			title: 'espinel',
			description:
				'Ruby compiled ahead of time by Spinel, running on ESP32 SoCs with ESP-IDF.',
			logo: { src: './src/assets/logo.svg', alt: 'espinel' },
			favicon: '/favicon.svg',
			social: [{ icon: 'github', label: 'GitHub', href: repository }],
			editLink: { baseUrl: `${repository}/edit/main/docs/` },
			customCss: ['@fontsource-variable/jetbrains-mono', './src/styles/custom.css'],
			lastUpdated: true,
			sidebar: [
				{
					label: 'Getting started',
					items: [
						{ label: 'What is espinel?', slug: 'getting-started/introduction' },
						{ label: 'Quick start', slug: 'getting-started/quick-start' },
						{ label: 'Projects', slug: 'getting-started/projects' },
					],
				},
				{
					label: 'Guides',
					items: [
						{ label: 'Peripherals', slug: 'guides/peripherals' },
						{ label: 'Tasks', slug: 'guides/tasks' },
						{ label: 'Networking', slug: 'guides/networking' },
						{ label: 'Path dependencies', slug: 'guides/path-dependencies' },
						{ label: 'Limits', slug: 'guides/limits' },
					],
				},
				{
					label: 'Packages',
					items: [{ autogenerate: { directory: 'packages' } }],
				},
				{
					label: 'Reference',
					items: [
						{ label: 'espinel command', slug: 'reference/cli' },
						{ label: 'Examples', slug: 'reference/examples' },
						{ label: 'Targets', slug: 'reference/targets' },
						{ label: 'Performance', slug: 'reference/performance' },
					],
				},
				{
					label: 'Working on espinel',
					collapsed: true,
					items: [{ autogenerate: { directory: 'development' } }],
				},
			],
		}),
	],
});
