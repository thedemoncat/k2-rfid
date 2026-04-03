<script lang="ts">
	import type { PageData } from './$types';
	import logo from '$lib/assets/logo.png';
	import * as m from '$lib/paraglide/messages.js';

	interface Props {
		data: PageData;
	}

	let { data: _data }: Props = $props();

	const introHtml = $derived(
		m.home_intro({
			svelte: `<a href="https://kit.svelte.dev/" class="link" target="_blank" rel="noopener noreferrer">SvelteKit</a>`,
			tailwind: `<a href="https://tailwindcss.com/" class="link" target="_blank" rel="noopener noreferrer">TailwindCSS</a>`,
			daisy: `<a href="https://daisyui.com/" class="link" target="_blank" rel="noopener noreferrer">DaisyUI</a>`
		})
	);
</script>

<div class="hero bg-base-100 h-screen">
	<div class="card md:card-side bg-base-200 shadow-primary shadow-2xl">
		<figure class="bg-base-200"><img src={logo} alt="Logo" class="h-auto w-64" /></figure>
		<div class="card-body w-80">
			<h2 class="card-title text-center text-2xl">{m.home_title()}</h2>
			<p class="py-6 text-center">{@html introHtml}</p>
			<a class="btn btn-primary" href="/spool">{m.home_cta_spool()}</a>
		</div>
	</div>
</div>
