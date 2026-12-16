import tailwindcss from '@tailwindcss/vite';
import { sveltekit } from '@sveltejs/kit/vite';
import { svelteSitemap } from 'svelte-sitemap/vite';
import { defineConfig } from 'vite';

export default defineConfig({
    plugins: [
        tailwindcss(),
        sveltekit(),
        svelteSitemap({
            domain: 'https://coffandro.dk',
            transform: (config, path) => {
                if (path.endsWith('/game')) {
                    return null;
                }
                if (path.includes('experiments')) {
                    return null;
                }
            }
        })
    ]
});
