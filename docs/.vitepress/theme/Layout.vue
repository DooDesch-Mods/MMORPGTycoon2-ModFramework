<script setup lang="ts">
import { computed } from 'vue'
import { Content, onContentUpdated, useData, withBase } from 'vitepress'
import contract from '../../../api/contract.json'

const { frontmatter, page } = useData()
const home = computed(() => frontmatter.value.layout === 'home')
const currentPath = computed(() => '/' + page.value.relativePath.replace(/\.md$/, '.html'))

const primaryLinks = [
  { text: 'Home', href: '/index.html' },
  { text: 'Quickstart', href: '/quickstart.html' },
  { text: 'Guides', href: '/guides/how-mods-work.html', prefix: '/guides/' },
  { text: 'API', href: '/reference/index.html', prefix: '/reference/' },
]

const entryLinks = [
  { text: 'Create your first mod', href: '/quickstart.html' },
  { text: 'What you can mod', href: '/guides/what-you-can-mod.html' },
  { text: 'How mods work', href: '/guides/how-mods-work.html' },
  { text: 'Cookbook', href: '/guides/cookbook.html' },
  { text: 'API reference', href: '/reference/index.html' },
  { text: 'Troubleshooting', href: '/guides/troubleshooting.html' },
]

const guideLinks = [
  { text: 'Change game values', href: '/guides/change-game-values.html' },
  { text: 'Windows and apps', href: '/recipes/lua-apps.html' },
  { text: 'Events and shortcuts', href: '/guides/events-input.html' },
  { text: 'Read the world', href: '/recipes/world-queries.html' },
  { text: 'Change the world', href: '/guides/world-actions.html' },
  { text: 'Settings and storage', href: '/guides/config-storage.html' },
  { text: 'Add a 3D model', href: '/guides/scenery.html' },
  { text: 'Hook a game function', href: '/experimental/patches.html' },
  { text: 'Check what your mod costs', href: '/guides/profiling.html' },
  { text: 'Gameplay functions', href: '/experimental/gameplay.html' },
]

const referenceLinks = [
  { text: 'Events', href: '/reference/events.html' },
  { text: 'Types', href: '/reference/types.html' },
  { text: 'Capabilities', href: '/reference/capabilities.html' },
  { text: 'mod.json', href: '/reference/manifests.html' },
  { text: 'Command line', href: '/reference/cli.html' },
  { text: 'Native C++ API', href: '/reference/native.html' },
  { text: 'API changes', href: '/reference/changes.html' },
]

const nativeLinks = [
  { text: 'Overview', href: '/experimental/index.html' },
  { text: 'Native C++ API', href: '/reference/native.html' },
  { text: 'Windows and documents', href: '/experimental/native-document-ui.html' },
  { text: 'Desktop icon', href: '/experimental/native-app-integration.html' },
  { text: 'Native services', href: '/experimental/native-services.html' },
]

const projectLinks = [
  { text: 'Install with Vortex', href: '/guides/vortex.html' },
  { text: 'Linux and Steam Deck', href: '/guides/linux.html' },
  { text: 'Compatibility', href: '/compatibility.html' },
  { text: 'C++ plugins', href: '/experimental/index.html' },
  { text: 'For AI agents', href: '/agents/start.html' },
  { text: 'Build from source', href: '/contributing/build.html' },
]

// The Lua guides live next to the C++ pages in experimental/.
const luaGuides = ['/experimental/patches.html', '/experimental/gameplay.html']
const native = computed(() => currentPath.value.startsWith('/experimental/') && !luaGuides.includes(currentPath.value))

const section = computed(() => {
  if (currentPath.value.startsWith('/reference/')) return { title: 'Reference', links: referenceLinks }
  if (native.value) return { title: 'C++ plugins', links: nativeLinks }
  return { title: 'Guides', links: guideLinks }
})

const sectionLabel = computed(() => {
  if (currentPath.value.startsWith('/reference/')) return 'API reference'
  if (native.value) return 'C++ plugins'
  if (currentPath.value.startsWith('/agents/')) return 'For AI agents'
  if (currentPath.value.startsWith('/contributing/')) return 'Development'
  return 'Documentation'
})

function primaryState(link: typeof primaryLinks[number]) {
  if (link.href === currentPath.value) return 'page'
  if (link.prefix && currentPath.value.startsWith(link.prefix)) return 'location'
  return undefined
}

// Shared search and copy controls also initialize after client-side navigation.
onContentUpdated(() => {
  window.dispatchEvent(new CustomEvent('mt2:content-updated'))
})
</script>

<template>
  <a class="skip" href="#content">Skip to content</a>
  <header class="site-header">
    <div class="header-inner">
      <a class="brand" :href="withBase('/index.html')" aria-label="MT2 Mod Framework home">
        <img :src="withBase('/brand/icon.svg')" width="45" height="45" alt="">
        <span><strong>MT2</strong> Mod Framework</span>
      </a>
      <div class="header-navigation">
        <nav aria-label="Main navigation">
          <a v-for="link in primaryLinks" :key="link.href" :href="withBase(link.href)" :aria-current="primaryState(link)">{{ link.text }}</a>
        </nav>
        <span class="site-version">Lua {{ contract.api_version }}</span>
      </div>
    </div>
  </header>

  <section class="search-area wrap" aria-label="Documentation search">
    <form id="docs-search" role="search" :action="withBase('/reference/index.html')" method="get">
      <label for="docs-search-input">Search documentation</label>
      <div class="search-controls">
        <input id="docs-search-input" name="q" type="search" placeholder="Try quests, monsters or ui.window" autocomplete="off" aria-controls="search-results">
        <button type="submit">Search</button>
      </div>
    </form>
    <div id="search-results" aria-live="polite" aria-label="Search results"></div>
    <p class="search-fallback"><a :href="withBase('/reference/index.html')">Browse the API reference</a></p>
  </section>

  <main v-if="page.isNotFound" id="content" class="not-found wrap" tabindex="-1">
    <p class="eyebrow">Page unavailable</p>
    <h1>This page could not be found.</h1>
    <p>Open the documentation overview to find the current page.</p>
    <a class="button" :href="withBase('/index.html')">Open the overview <span aria-hidden="true">→</span></a>
  </main>
  <main v-else-if="home" id="content" class="home-content" tabindex="-1">
    <Content />
  </main>
  <main v-else id="content" class="docs-shell wrap" tabindex="-1">
    <aside class="docs-sidebar" aria-label="Documentation sections">
      <p class="eyebrow">Start here</p>
      <nav aria-label="Documentation">
        <a v-for="link in entryLinks" :key="link.href" :href="withBase(link.href)" :aria-current="link.href === currentPath ? 'page' : undefined">{{ link.text }}</a>
      </nav>
      <div class="sidebar-section">
        <p class="eyebrow">{{ section.title }}</p>
        <nav :aria-label="section.title">
          <a v-for="link in section.links" :key="link.href" :href="withBase(link.href)" :aria-current="link.href === currentPath ? 'page' : undefined">{{ link.text }}</a>
        </nav>
      </div>
      <div class="sidebar-section">
        <p class="eyebrow">More</p>
        <nav aria-label="More">
          <a v-for="link in projectLinks" :key="link.href" :href="withBase(link.href)" :aria-current="link.href === currentPath ? 'page' : undefined">{{ link.text }}</a>
        </nav>
      </div>
      <div class="sidebar-note">
        <strong>Framework {{ contract.framework_version }}</strong>
        <p>Lua API {{ contract.api_version }} - native ABI {{ contract.abi_version }}</p>
      </div>
    </aside>
    <article class="docs-content vp-doc">
      <p class="breadcrumb">{{ sectionLabel }}</p>
      <Content />
    </article>
  </main>

  <footer class="site-footer framework-footer">
    <div>
      <a class="footer-brand" :href="withBase('/index.html')">MT2 Mod Framework</a>
      <p>Mod loader and modding API for MMORPG Tycoon 2.</p>
      <p class="footer-support">🛟 <strong>Need help or found a bug?</strong> Get support at <a href="https://support.doodesch.de/modframework">support.doodesch.de/modframework</a>.</p>
    </div>
    <div class="footer-status">
      <p>Lua, C++ and custom scenery.</p>
      <p>Original framework, documentation and icons: MIT.<br>Game imagery belongs to its respective owners.</p>
      <a :href="withBase('/compatibility.html')">Compatibility <span aria-hidden="true">↗</span></a>
    </div>
  </footer>
</template>
