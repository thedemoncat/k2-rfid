<script lang="ts">
	import logo from '$lib/assets/logo.png';
	import Github from '~icons/tabler/brand-github';
	import Discord from '~icons/tabler/brand-discord';
	import Users from '~icons/tabler/users';
	import Settings from '~icons/tabler/settings';
	import Health from '~icons/tabler/stethoscope';
	import Update from '~icons/tabler/refresh-alert';
	import WiFi from '~icons/tabler/wifi';
	import Router from '~icons/tabler/router';
	import AP from '~icons/tabler/access-point';
	import Remote from '~icons/tabler/network';
	import Tags from '~icons/tabler/tags';
	import Avatar from '~icons/tabler/user-circle';
	import Logout from '~icons/tabler/logout';
	import Copyright from '~icons/tabler/copyright';
	import MQTT from '~icons/tabler/topology-star-3';
	import NTP from '~icons/tabler/clock-check';
	import Metrics from '~icons/tabler/report-analytics';
	import Bug from '~icons/tabler/bug';
	import PlugConnected from '~icons/tabler/plug-connected';
	import { page } from '$app/state';
	import { user } from '$lib/stores/user';
	import * as m from '$lib/paraglide/messages.js';
	import LocaleSwitcher from '$lib/components/LocaleSwitcher.svelte';

	let { closeMenu } = $props();

	const github = { href: 'https://github.com/' + page.data.github, active: true };

	const discord = { href: 'https://discord.gg/MTn9mVUG5n', active: true };

	type menuItem = {
		id: string;
		title: () => string;
		icon: ConstructorOfATypedSvelteComponent;
		href?: string;
		feature: boolean;
		submenu?: subMenuItem[];
	};

	type subMenuItem = {
		id: string;
		title: () => string;
		icon: ConstructorOfATypedSvelteComponent;
		href: string;
		feature: boolean;
	};

	function pathActive(href: string): boolean {
		const p = page.url.pathname;
		return p === href || p.startsWith(href + '/');
	}

	let menuItems = $state([
		{
			id: 'spool',
			title: () => m.nav_spool_rfid(),
			icon: Tags,
			href: '/spool',
			feature: true
		},
		{
			id: 'connections',
			title: () => m.nav_connections(),
			icon: Remote,
			feature: page.data.features.mqtt || page.data.features.ntp,
			submenu: [
				{
					id: 'mqtt',
					title: () => m.nav_mqtt(),
					icon: MQTT,
					href: '/connections/mqtt',
					feature: page.data.features.mqtt
				},
				{
					id: 'ntp',
					title: () => m.nav_ntp(),
					icon: NTP,
					href: '/connections/ntp',
					feature: page.data.features.ntp
				}
			]
		},
		{
			id: 'wifi',
			title: () => m.nav_wifi(),
			icon: WiFi,
			feature: true,
			submenu: [
				{
					id: 'wifi_sta',
					title: () => m.nav_wifi_sta(),
					icon: Router,
					href: '/wifi/sta',
					feature: true
				},
				{
					id: 'wifi_ap',
					title: () => m.nav_wifi_ap(),
					icon: AP,
					href: '/wifi/ap',
					feature: true
				}
			]
		},
		{
			id: 'ethernet',
			title: () => m.nav_ethernet(),
			icon: PlugConnected,
			href: '/ethernet',
			feature: page.data.features.ethernet
		},
		{
			id: 'users',
			title: () => m.nav_users(),
			icon: Users,
			href: '/user',
			feature: page.data.features.security && $user.admin
		},
		{
			id: 'system',
			title: () => m.nav_system(),
			icon: Settings,
			feature: true,
			submenu: [
				{
					id: 'sys_status',
					title: () => m.nav_system_status(),
					icon: Health,
					href: '/system/status',
					feature: true
				},
				{
					id: 'sys_metrics',
					title: () => m.nav_system_metrics(),
					icon: Metrics,
					href: '/system/metrics',
					feature: page.data.features.analytics
				},
				{
					id: 'coredump',
					title: () => m.nav_coredump(),
					icon: Bug,
					href: '/system/coredump',
					feature: page.data.features.coredump
				},
				{
					id: 'firmware',
					title: () => m.nav_firmware_update(),
					icon: Update,
					href: '/system/update',
					feature:
						(page.data.features.ota ||
							page.data.features.upload_firmware ||
							page.data.features.download_firmware) &&
						(!page.data.features.security || $user.admin)
				}
			]
		}
	] as unknown as menuItem[]);

</script>

<div class="bg-base-200 text-base-content flex h-full w-80 flex-col p-4">
	<!-- Sidebar content here -->
	<a
		href="/"
		class="rounded-box mb-4 flex items-center hover:scale-[1.02] active:scale-[0.98]"
		onclick={() => closeMenu()}
	>
		<img src={logo} alt="Logo" class="max-h-12 max-w-12 h-auto w-auto object-contain" />
		<h1 class="px-4 text-2xl font-bold">{m.app_name()}</h1>
	</a>
	<ul class="menu w-full rounded-box menu-vertical flex-nowrap overflow-y-auto">
		{#each menuItems as menuItem (menuItem.id)}
			{#if menuItem.feature}
				<li>
					{#if menuItem.submenu}
						<details open={menuItem.submenu.some((subItem) => pathActive(subItem.href))}>
							<summary class="text-lg font-bold">
								<menuItem.icon class="h-6 w-6" />
								{menuItem.title()}
							</summary>
							<ul>
								{#each menuItem.submenu as subMenuItem (subMenuItem.id)}
									{#if subMenuItem.feature}
										<li class="hover-bordered">
											<a
												href={subMenuItem.href}
												class:bg-base-100={pathActive(subMenuItem.href)}
												class="text-ml font-bold"
												onclick={() => closeMenu()}><subMenuItem.icon class="h-5 w-5" />{subMenuItem.title()}</a
											>
										</li>
									{/if}
								{/each}
							</ul>
						</details>
					{:else}
						<a
							href={menuItem.href}
							class:bg-base-100={menuItem.href ? pathActive(menuItem.href) : false}
							class="text-lg font-bold"
							onclick={() => closeMenu()}><menuItem.icon class="h-6 w-6" />{menuItem.title()}</a
						>
					{/if}
				</li>
			{/if}
		{/each}
	</ul>

	<div class="mt-2 px-1">
		<LocaleSwitcher />
	</div>

	<div class="flex-col"></div>
	<div class="grow"></div>

	{#if page.data.features.security}
		<div class="flex items-center">
			<Avatar class="h-8 w-8" />
			<span class="grow px-4 text-xl font-bold">{$user.username}</span>
			<!-- svelte-ignore a11y_click_events_have_key_events -->
			<!-- svelte-ignore a11y_no_static_element_interactions -->
			<div
				class="btn btn-ghost"
				onclick={() => {
					user.invalidate();
				}}
			>
				<Logout class="h-8 w-8 rotate-180" />
			</div>
		</div>
	{/if}

	<div class="divider my-0"></div>
	<div class="flex items-center">
		{#if github.active}
			<a href={github.href} class="btn btn-ghost" target="_blank" rel="noopener noreferrer"
				><Github class="h-5 w-5" /></a
			>
		{/if}
		{#if discord.active}
			<a href={discord.href} class="btn btn-ghost" target="_blank" rel="noopener noreferrer"
				><Discord class="h-5 w-5" /></a
			>
		{/if}
		<div class="inline-flex grow items-center justify-end text-sm">
			<Copyright class="h-4 w-4" /><span class="px-2">{page.data.copyright}</span>
		</div>
	</div>
</div>
