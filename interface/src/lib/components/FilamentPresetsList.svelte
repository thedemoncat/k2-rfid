<script lang="ts">
	import * as m from '$lib/paraglide/messages.js';

	export type FilamentPreset = {
		id: string;
		label: string;
		brand: string;
		materialType: string;
		materialColor: string;
		materialWeight: string;
	};

	let {
		items = [],
		onApply,
		onDelete
	}: {
		items: FilamentPreset[];
		onApply: (p: FilamentPreset) => void;
		onDelete: (id: string) => void;
	} = $props();
</script>

<p class="text-base-content/60 mb-1 text-xs">{m.spool_preset_row_hint()}</p>

{#if items.length === 0}
	<p class="text-base-content/70 text-sm">{m.spool_preset_empty()}</p>
{:else}
	<ul
		class="divide-y divide-base-300 max-h-[min(55vh,28rem)] overflow-y-auto rounded-box border border-base-300 bg-base-100"
	>
		{#each items as p (p.id)}
			<li class="flex items-stretch gap-0">
				<button
					type="button"
					class="hover:bg-base-200/80 flex min-w-0 flex-1 flex-wrap items-center gap-2 px-3 py-2.5 text-left transition-colors"
					onclick={() => onApply(p)}
				>
					<div class="min-w-0 flex-1">
						<p class="truncate font-medium">{p.label}</p>
						<p class="text-base-content/70 truncate text-xs">
							{p.brand} · {p.materialType} · {p.materialWeight}
						</p>
					</div>
					<div
						class="h-7 w-7 shrink-0 rounded border border-base-300 shadow-inner"
						style="background-color: {p.materialColor}"
						title={p.materialColor}
					></div>
				</button>
				<button
					type="button"
					class="btn btn-ghost btn-sm shrink-0 rounded-none border-l border-base-300 px-2 text-error"
					onclick={() => onDelete(p.id)}
					aria-label={m.spool_preset_delete()}
				>
					{m.spool_preset_delete()}
				</button>
			</li>
		{/each}
	</ul>
{/if}
