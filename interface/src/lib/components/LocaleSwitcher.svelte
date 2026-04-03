<script lang="ts">
	import * as m from '$lib/paraglide/messages.js';
	import { getLocale, setLocale } from '$lib/paraglide/runtime.js';

	type AppLocale = 'ru' | 'en';

	function current(): AppLocale {
		const l = getLocale();
		return l === 'en' || l === 'ru' ? l : 'ru';
	}

	function select(code: AppLocale) {
		if (code === current()) return;
		setLocale(code, { reload: true });
	}
</script>

<div class="form-control w-full max-w-xs">
	<label class="label py-0" for="locale-select">
		<span class="label-text text-sm">{m.locale_label()}</span>
	</label>
	<select
		id="locale-select"
		class="select select-bordered select-sm w-full"
		value={current()}
		onchange={(e) => select(e.currentTarget.value as AppLocale)}
	>
		<option value="ru">{m.locale_ru()}</option>
		<option value="en">{m.locale_en()}</option>
	</select>
</div>