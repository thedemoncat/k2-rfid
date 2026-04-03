<script lang="ts">
	import type { PageData } from './$types';
	import { onMount } from 'svelte';
	import { notifications } from '$lib/components/toasts/notifications';
	import SettingsCard from '$lib/components/SettingsCard.svelte';
	import FilamentPresetsList, {
		type FilamentPreset
	} from '$lib/components/FilamentPresetsList.svelte';
	import * as m from '$lib/paraglide/messages.js';

	interface Props {
		data: PageData;
	}

	let { data: _data }: Props = $props();

	/** В JSON Creality часто `meterialType` (опечатка в исходных данных). */
	type MatBase = {
		brand: string;
		id: string;
		name: string;
		materialType?: string;
		meterialType?: string;
	};

	type MatItem = {
		base: MatBase;
	};

	type TagSnap = {
		tag_uid: string;
		tag_read_ok: boolean;
		tag_read_error: string;
		tag_plain_hex: string;
		tag_material_type: string;
		tag_color: string;
		tag_weight: string;
		tag_read_ms: number;
		armed_write: boolean;
	};

	let brands = $state<string[]>([]);
	let brand = $state('Generic');
	let materialType = $state('');
	let materialOptions = $state<{ id: string; name: string }[]>([]);
	let materialWeight = $state('1 KG');
	let materialColor = $state('#0000FF');
	let spoolHex = $state('');
	let loading = $state(true);
	let tagSnap = $state<TagSnap | null>(null);
	let presets = $state<FilamentPreset[]>([]);
	let presetLabel = $state('');

	const weights = ['1 KG', '750 G', '600 G', '500 G', '250 G'];

	function refreshFilaments(v: string) {
		if (!dbList.length) return;
		const opts: { id: string; name: string }[] = [];
		for (const item of dbList) {
			if (item?.base?.brand === v) {
				opts.push({ id: item.base.id, name: item.base.name });
			}
		}
		materialOptions = opts;
		if (opts.length && !opts.find((o) => o.id === materialType)) {
			materialType = opts[0].id;
		}
	}

	let dbList: MatItem[] = [];

	function catalogEntry(id: string): { brand: string; name: string } | null {
		const it = dbList.find((x) => x?.base?.id === id);
		if (!it?.base) return null;
		return { brand: it.base.brand, name: it.base.name };
	}

	/** Тип пластика (PLA, ABS, PA …) из каталога; иначе пусто — подставим имя профиля. */
	function polymerTypeFromBase(base: MatBase | undefined): string {
		if (!base) return '';
		const t = (base.materialType ?? base.meterialType ?? '').trim();
		return t;
	}

	/**
	 * Автоимя пресета: производитель · тип пластика (или название профиля) · вес.
	 * Совпадает с логикой отображения в каталоге Creality.
	 */
	function autoPresetLabel(brandFallback: string, materialId: string, weight: string): string {
		const it = dbList.find((x) => x?.base?.id === materialId);
		const base = it?.base;
		const br = (base?.brand ?? brandFallback).trim() || brandFallback;
		const polymer = polymerTypeFromBase(base);
		const name = (base?.name ?? '').trim();
		const typePart = polymer || name || materialId;
		return `${br} · ${typePart} · ${weight}`;
	}

	function resolvePresetLabel(
		manual: string,
		brandFallback: string,
		materialId: string,
		weight: string
	): string {
		const t = manual.trim();
		if (t) return t;
		return autoPresetLabel(brandFallback, materialId, weight);
	}

	function tagErrorMessage(code: string): string {
		switch (code) {
			case 'aes_decrypt':
				return m.spool_tag_err_aes();
			case 'non_ascii':
				return m.spool_tag_err_ascii();
			case 'bad_prefix':
				return m.spool_tag_err_prefix();
			default:
				return m.spool_tag_invalid();
		}
	}

	/** Нормализация цвета с метки для API пресетов (#rrggbb). */
	function normalizeHexColor(c: string): string {
		const s = (c || '').trim();
		if (!s) return '#000000';
		let h = s.startsWith('#') ? s.slice(1) : s;
		h = h.replace(/[^0-9a-fA-F]/g, '');
		if (h.length < 6) return s.startsWith('#') && s.length >= 7 ? s.slice(0, 7).toLowerCase() : '#000000';
		return '#' + h.slice(0, 6).toLowerCase();
	}

	async function refreshStatus() {
		try {
			const st = await fetch('/rest/spool/status');
			if (!st.ok) return;
			const j = await st.json();
			spoolHex = j.spool_hex ?? '';
			tagSnap = {
				tag_uid: j.tag_uid ?? '',
				tag_read_ok: !!j.tag_read_ok,
				tag_read_error: j.tag_read_error ?? '',
				tag_plain_hex: j.tag_plain_hex ?? '',
				tag_material_type: j.tag_material_type ?? '',
				tag_color: j.tag_color ?? '',
				tag_weight: j.tag_weight ?? '',
				tag_read_ms: Number(j.tag_read_ms ?? 0),
				armed_write: !!j.armed_write
			};
		} catch {
			/* ignore */
		}
	}

	async function loadPresets() {
		try {
			const r = await fetch('/rest/spool/presets');
			if (!r.ok) return;
			const j = await r.json();
			const list = j?.presets;
			presets = Array.isArray(list) ? list : [];
		} catch {
			presets = [];
		}
	}

	async function loadMaterialDb() {
		try {
			const r = await fetch('/rest/spool/materialDatabase');
			if (!r.ok) throw new Error(String(r.status));
			const j = await r.json();
			if (!j?.result?.list) throw new Error('Bad database JSON');
			dbList = j.result.list;
			const seen = new Set<string>();
			const b: string[] = [];
			for (const item of dbList) {
				const br = item?.base?.brand;
				if (br && !seen.has(br)) {
					seen.add(br);
					b.push(br);
				}
			}
			brands = b.length ? b : ['Generic'];
			brand = brands[0];
			refreshFilaments(brand);

			await refreshStatus();
			await loadPresets();
		} catch (e) {
			notifications.error(m.toast_db_load_fail(), 5000);
			console.error(e);
		} finally {
			loading = false;
		}
	}

	onMount(() => {
		void loadMaterialDb();
		const poll = setInterval(() => {
			void refreshStatus();
		}, 1200);
		return () => clearInterval(poll);
	});

	function onBrandChange() {
		refreshFilaments(brand);
	}

	async function saveSpool() {
		try {
			const r = await fetch('/rest/spool/data', {
				method: 'POST',
				headers: { 'Content-Type': 'application/json' },
				body: JSON.stringify({
					materialType,
					materialColor,
					materialWeight
				})
			});
			if (!r.ok) throw new Error(await r.text());
			await refreshStatus();
			notifications.success(m.toast_spool_saved(), 4000);
		} catch (e) {
			notifications.error(m.toast_save_fail(), 4000);
			console.error(e);
		}
	}

	async function disarm() {
		try {
			const r = await fetch('/rest/spool/disarm', { method: 'POST' });
			if (!r.ok) throw new Error();
			await refreshStatus();
		} catch {
			notifications.error(m.toast_save_fail(), 3000);
		}
	}

	async function saveCurrentPreset() {
		const label = resolvePresetLabel(presetLabel, brand, materialType, materialWeight);
		try {
			const r = await fetch('/rest/spool/presets', {
				method: 'POST',
				headers: { 'Content-Type': 'application/json' },
				body: JSON.stringify({
					label,
					brand,
					materialType,
					materialColor,
					materialWeight
				})
			});
			if (!r.ok) throw new Error(await r.text());
			presetLabel = '';
			await loadPresets();
			notifications.success(m.spool_preset_saved(), 3000);
		} catch (e) {
			console.error(e);
			notifications.error(m.toast_save_fail(), 4000);
		}
	}

	function applyPreset(p: FilamentPreset) {
		brand = p.brand || brands[0] || 'Generic';
		refreshFilaments(brand);
		materialType = p.materialType;
		materialColor = p.materialColor;
		materialWeight = p.materialWeight;
	}

	async function removePreset(id: string) {
		try {
			const r = await fetch('/rest/spool/presets?id=' + encodeURIComponent(id), {
				method: 'DELETE'
			});
			if (!r.ok) throw new Error();
			await loadPresets();
			notifications.success(m.spool_preset_deleted(), 2500);
		} catch {
			notifications.error(m.toast_save_fail(), 3000);
		}
	}

	async function saveTagAsPreset() {
		if (!tagSnap?.tag_read_ok || !tagSnap.tag_material_type) {
			notifications.error(m.spool_tag_preset_need_read(), 3500);
			return;
		}
		const presetBrand = catalogEntry(tagSnap.tag_material_type)?.brand ?? brand ?? brands[0] ?? 'Generic';
		const label = resolvePresetLabel(
			presetLabel,
			presetBrand,
			tagSnap.tag_material_type,
			tagSnap.tag_weight
		);
		try {
			const r = await fetch('/rest/spool/presets', {
				method: 'POST',
				headers: { 'Content-Type': 'application/json' },
				body: JSON.stringify({
					label,
					brand: presetBrand,
					materialType: tagSnap.tag_material_type,
					materialColor: normalizeHexColor(tagSnap.tag_color),
					materialWeight: tagSnap.tag_weight
				})
			});
			if (!r.ok) throw new Error(await r.text());
			presetLabel = '';
			await loadPresets();
			notifications.success(m.spool_preset_saved(), 3000);
		} catch (e) {
			console.error(e);
			notifications.error(m.toast_save_fail(), 4000);
		}
	}
</script>

<div
	class="mx-0 my-1 flex flex-col space-y-4
     sm:mx-8 sm:my-8"
>
	<!-- Карточка по умолчанию max-w-2xl — для трёх колонок нужна ширина ~до 7xl -->
	<SettingsCard collapsible={false} maxwidth="w-full max-w-7xl">
		{#snippet title()}
			<span>{m.spool_card_title()}</span>
		{/snippet}

		<p class="text-base-content/80 mb-4 text-sm">
			{m.spool_intro()}
		</p>

		{#if loading}
			<p class="text-base-content/70">{m.spool_loading_db()}</p>
		{:else}
			{#if tagSnap?.armed_write}
				<div class="alert alert-info mb-4 flex flex-row flex-wrap items-center justify-between gap-2 shadow-sm">
					<span class="flex-1">{m.spool_armed_banner()}</span>
					<button type="button" class="btn btn-sm btn-ghost shrink-0" onclick={disarm}>
						{m.spool_disarm()}
					</button>
				</div>
			{/if}

			<div
				class="grid w-full min-w-0 grid-cols-1 gap-6 lg:grid-cols-[minmax(0,15rem)_minmax(0,1fr)_minmax(0,17.5rem)]"
			>
				<!-- Слева: пресеты во flash -->
				<aside
					class="border-base-300 bg-base-200/40 flex min-w-0 flex-col gap-3 rounded-box border p-4"
				>
					<h3 class="text-base font-semibold">{m.spool_section_presets()}</h3>

					<div class="flex flex-col gap-2">
						<label class="form-control w-full">
							<div class="label py-0">
								<span class="label-text">{m.spool_preset_label_placeholder()}</span>
							</div>
							<input
								type="text"
								class="input input-bordered input-sm w-full"
								bind:value={presetLabel}
								placeholder={m.spool_preset_label_placeholder()}
							/>
						</label>
						<button type="button" class="btn btn-outline btn-sm w-full" onclick={saveCurrentPreset}>
							{m.spool_preset_save_btn()}
						</button>
						<p class="text-base-content/60 text-xs leading-snug">{m.spool_preset_auto_hint()}</p>
					</div>

					<FilamentPresetsList items={presets} onApply={applyPreset} onDelete={removePreset} />
				</aside>

				<!-- Центр: редактор -->
				<div class="flex min-w-0 flex-col gap-4">
					<h3 class="text-base font-semibold">{m.spool_section_editor()}</h3>

					<label class="form-control w-full">
						<div class="label"><span class="label-text">{m.spool_brand()}</span></div>
						<select class="select select-bordered w-full" bind:value={brand} onchange={onBrandChange}>
							{#each brands as b}
								<option value={b}>{b}</option>
							{/each}
						</select>
					</label>

					<label class="form-control w-full">
						<div class="label"><span class="label-text">{m.spool_filament()}</span></div>
						<select class="select select-bordered w-full" bind:value={materialType}>
							{#each materialOptions as opt}
								<option value={opt.id}>{opt.name}</option>
							{/each}
						</select>
					</label>

					<label class="form-control w-full">
						<div class="label"><span class="label-text">{m.spool_weight()}</span></div>
						<select class="select select-bordered w-full" bind:value={materialWeight}>
							{#each weights as w}
								<option value={w}>{w}</option>
							{/each}
						</select>
					</label>

					<label class="form-control w-full">
						<div class="label"><span class="label-text">{m.spool_color()}</span></div>
						<div class="flex items-center gap-3">
							<input
								type="color"
								class="input input-bordered h-12 w-full max-w-[8rem]"
								bind:value={materialColor}
							/>
							<span class="font-mono text-sm opacity-80">{materialColor}</span>
						</div>
					</label>

					<button
						type="button"
						class="btn btn-primary w-full max-w-md"
						disabled={!materialType}
						onclick={saveSpool}
					>
						{m.spool_save()}
					</button>

					{#if spoolHex}
						<p class="font-mono text-xs break-all opacity-80">
							{m.spool_payload()}: {spoolHex}
						</p>
					{/if}
				</div>

				<!-- Справа: чтение с метки + сохранение в пресеты -->
				<aside class="flex min-w-0 flex-col gap-3">
					<h3 class="text-base font-semibold">{m.spool_section_tag()}</h3>
					<p class="text-base-content/70 text-xs">{m.spool_read_hint()}</p>

					{#if tagSnap && tagSnap.tag_read_ms > 0}
						<div class="bg-base-200 rounded-box border border-base-300 p-4 shadow-sm overflow-hidden">
							<p class="text-base-content/70 mb-3 text-xs">{m.spool_tag_hint()}</p>

							<div class="mb-3 flex flex-wrap items-center gap-2">
								<span class="text-sm opacity-70">{m.spool_tag_uid()}</span>
								<span class="font-mono text-sm">{tagSnap.tag_uid || '—'}</span>
							</div>

							{#if tagSnap.tag_read_ok}
								{@const cat = catalogEntry(tagSnap.tag_material_type)}
								<div class="mb-3 flex flex-wrap items-start gap-4">
									<div
										class="h-14 w-14 shrink-0 rounded-lg border-2 border-base-300 shadow-inner"
										style="background-color: {tagSnap.tag_color}"
										title={tagSnap.tag_color}
									></div>
									<div class="min-w-0 flex-1 space-y-1">
										<p class="text-sm">
											<span class="opacity-70">{m.spool_tag_material_id()}</span>
											<span class="ml-1 font-mono">{tagSnap.tag_material_type}</span>
										</p>
										{#if cat}
											<p class="text-lg font-medium leading-snug">
												{m.spool_material_line({ brand: cat.brand, name: cat.name })}
											</p>
										{:else}
											<p class="text-base-content/60 text-sm">{m.spool_tag_name()}: —</p>
										{/if}
										<p class="text-sm">
											<span class="opacity-70">{m.spool_weight()}</span>
											<span class="ml-1">{tagSnap.tag_weight}</span>
										</p>
										<p class="font-mono text-xs opacity-80">{tagSnap.tag_color}</p>
									</div>
								</div>

								<div class="border-base-300 flex flex-col gap-2 border-t pt-3">
									<label class="form-control w-full">
										<div class="label py-0">
											<span class="label-text text-xs">{m.spool_preset_label_placeholder()}</span>
										</div>
										<input
											type="text"
											class="input input-bordered input-sm w-full"
											bind:value={presetLabel}
											placeholder={m.spool_preset_label_placeholder()}
										/>
									</label>
									<button
										type="button"
										class="btn btn-secondary btn-sm w-full"
										onclick={saveTagAsPreset}
									>
										{m.spool_preset_save_from_tag()}
									</button>
								</div>
							{:else}
								<p class="text-warning text-sm">{tagErrorMessage(tagSnap.tag_read_error)}</p>
							{/if}

							{#if tagSnap.tag_plain_hex}
								<p class="font-mono text-xs break-all opacity-70">
									{m.spool_tag_plain()}: {tagSnap.tag_plain_hex}
								</p>
							{/if}
						</div>
					{:else}
						<p class="text-base-content/70 text-sm">{m.spool_tag_none()}</p>
					{/if}
				</aside>
			</div>
		{/if}
	</SettingsCard>
</div>
