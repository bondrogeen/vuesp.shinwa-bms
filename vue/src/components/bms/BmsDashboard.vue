<script setup lang="ts">
import { computed } from 'vue';

import { VButton, VCard, VIcon } from 'vuesp-components/components';

import { useLocale } from '@/composables/useLocale';
import { createBmsView } from '@/utils/bms';
import type { IBmsEmits, IBmsProps, TBmsState } from '@/types';

const { device, isInit } = defineProps<IBmsProps>();
const emit = defineEmits<IBmsEmits>();

const { $t } = useLocale();

const view = computed(() => createBmsView(device));

const STATE_STYLES: Record<TBmsState, { icon: string; className: string }> = {
  charge: { icon: 'bolt', className: 'bg-green-main/10 text-green-dark-55 dark:text-green-main' },
  discharge: { icon: 'battery', className: 'bg-cyan-main/10 text-blue-dark-25 dark:text-cyan-main' },
  idle: { icon: 'check', className: 'bg-cyan-main/10 text-blue-dark-25 dark:text-cyan-main' },
  offline: { icon: 'close', className: 'bg-red-main/10 text-red-dark-25 dark:text-red-main' },
};

const stateMeta = computed(() => STATE_STYLES[view.value.state]);
const stateLabel = computed(() => $t(`bms.states.${view.value.state}`));

const metrics = computed(() => [
  {
    key: 'voltage',
    label: $t('bms.voltage'),
    value: view.value.voltage,
    unit: $t('bms.units.v'),
    icon: 'bolt',
  },
  {
    key: 'current',
    label: $t('bms.current'),
    value: view.value.current,
    unit: $t('bms.units.a'),
    icon: 'gauge',
  },
  {
    key: 'power',
    label: $t('bms.power'),
    value: view.value.power,
    unit: $t('bms.units.w'),
    icon: 'solar-panel',
  },
]);

const remainingText = computed(() => {
  const minutes = view.value.remainingMinutes;
  if (minutes === null) return '—';

  const hours = Math.floor(minutes / 60);
  const rest = minutes % 60;
  const parts: string[] = [];

  if (hours > 0) parts.push(`${hours} ${$t('bms.units.h')}`);
  if (rest > 0 || hours === 0) parts.push(`${rest} ${$t('bms.units.min')}`);

  return parts.join(' ');
});

const timeTitle = computed(() =>
  view.value.timeDirection === 'full' ? $t('bms.timeToFull') : $t('bms.timeToEmpty')
);

const hasWarnings = computed(() => view.value.warnings.length > 0);

const statusRows = computed(() => [
  {
    key: 'charge',
    label: $t('bms.status.chargeMosfet'),
    icon: 'bolt',
    iconClass: view.value.chargeMosfet
      ? 'bg-green-main/10 text-green-dark-55 dark:text-green-main'
      : 'bg-white/5 text-gray-dark-25 dark:text-gray-main',
    chipIcon: view.value.chargeMosfet ? 'check' : 'close',
    chipText: view.value.chargeMosfet ? $t('bms.status.on') : $t('bms.status.off'),
    chipClass: view.value.chargeMosfet
      ? 'bg-green-main/10 text-green-dark-55 dark:text-green-main'
      : 'bg-white/5 text-gray-dark-25 dark:text-gray-main',
  },
  {
    key: 'discharge',
    label: $t('bms.status.dischargeMosfet'),
    icon: 'battery',
    iconClass: view.value.dischargeMosfet
      ? 'bg-green-main/10 text-green-dark-55 dark:text-green-main'
      : 'bg-white/5 text-gray-dark-25 dark:text-gray-main',
    chipIcon: view.value.dischargeMosfet ? 'check' : 'close',
    chipText: view.value.dischargeMosfet ? $t('bms.status.on') : $t('bms.status.off'),
    chipClass: view.value.dischargeMosfet
      ? 'bg-green-main/10 text-green-dark-55 dark:text-green-main'
      : 'bg-white/5 text-gray-dark-25 dark:text-gray-main',
  },
  {
    key: 'protections',
    label: $t('bms.status.protections'),
    icon: 'shield',
    iconClass: hasWarnings.value
      ? 'bg-red-main/10 text-red-dark-25 dark:text-red-main'
      : 'bg-green-main/10 text-green-dark-55 dark:text-green-main',
    chipIcon: hasWarnings.value ? 'shield' : 'check',
    chipText: hasWarnings.value
      ? $t('bms.status.protectionCount', { count: view.value.warnings.length })
      : $t('bms.status.noProtections'),
    chipClass: hasWarnings.value
      ? 'bg-red-main/10 text-red-dark-25 dark:text-red-main'
      : 'bg-green-main/10 text-green-dark-55 dark:text-green-main',
  },
]);
</script>

<template>
  <div class="space-y-6 pb-10">
    <header class="flex flex-wrap items-center justify-between gap-4">
      <div class="min-w-0">
        <h1>{{ $t('home') }}</h1>
      </div>

      <div class="flex items-center gap-4">
        <span
          class="inline-flex shrink-0 items-center gap-2 rounded-lg px-3 py-2 text-xs font-medium"
          :class="stateMeta.className"
        >
          <VIcon :name="stateMeta.icon" :size="16" aria-hidden="true" />
          {{ stateLabel }}
        </span>

        <VButton
          type="icon"
          variant="soft"
          color="gray"
          :aria-label="$t('bms.refresh')"
          :title="$t('bms.refresh')"
          @click="emit('refresh')"
        >
          <VIcon name="refresh" :size="18" aria-hidden="true" />
        </VButton>
      </div>
    </header>

    <template v-if="view.hasData">
      <VCard variant="glass" padding="lg">
        <div class="flex flex-col items-center gap-6 lg:flex-row lg:items-center">
          <div class="flex shrink-0 flex-col items-center gap-4">
            <div class="relative grid size-36 place-items-center sm:size-40">
              <svg class="size-full -rotate-90" viewBox="0 0 120 120" aria-hidden="true">
                <circle
                  cx="60"
                  cy="60"
                  r="52"
                  fill="none"
                  stroke="currentColor"
                  stroke-width="10"
                  class="text-cyan-main/15"
                />
                <circle
                  cx="60"
                  cy="60"
                  r="52"
                  fill="none"
                  stroke="currentColor"
                  stroke-width="10"
                  stroke-linecap="round"
                  pathLength="100"
                  stroke-dasharray="100"
                  :stroke-dashoffset="100 - view.soc"
                  class="transition-all duration-500"
                  :class="
                    view.state === 'charge' ? 'text-green-dark-55 dark:text-green-main' : 'text-cyan-main'
                  "
                />
              </svg>

              <div class="absolute inset-0 grid place-items-center">
                <div class="text-center">
                  <div class="text-3xl font-bold">{{ view.soc }}%</div>
                  <div class="mt-1 text-xs text-gray-dark-25 dark:text-gray-main">{{ $t('bms.soc') }}</div>
                </div>
              </div>
            </div>

            <div class="text-center">
              <div class="text-sm font-medium">
                {{ view.capacity }} / {{ view.fullCapacity }} {{ $t('bms.units.ah') }}
              </div>
              <div class="mt-2 text-xs text-gray-dark-25 dark:text-gray-main">
                {{ $t('bms.cycles') }}: {{ view.cycles }}
              </div>
              <div v-if="view.timeDirection" class="mt-2 text-xs text-gray-dark-25 dark:text-gray-main">
                {{ timeTitle }}: {{ remainingText }}
              </div>
            </div>
          </div>

          <div class="grid w-full min-w-0 grid-cols-2 gap-3 sm:grid-cols-3 sm:gap-4">
            <VCard
              v-for="metric in metrics"
              :key="metric.key"
              variant="outline"
              padding="none"
              :class="{ 'col-span-2 sm:col-span-1': metric.key === 'power' }"
            >
              <div class="p-4">
                <div class="flex flex-col gap-1 text-xs text-gray-dark-25 sm:flex-row sm:items-center sm:gap-2 dark:text-gray-main">
                  <VIcon :name="metric.icon" :size="16" class="shrink-0" aria-hidden="true" />
                  <span class="min-w-0">{{ metric.label }}</span>
                </div>
                <div class="mt-2 flex items-baseline gap-1 whitespace-nowrap">
                  <span class="text-2xl font-bold">{{ metric.value }}</span>
                  <span class="text-sm text-gray-dark-25 dark:text-gray-main">{{ metric.unit }}</span>
                </div>
              </div>
            </VCard>
          </div>
        </div>
      </VCard>

      <section class="grid gap-4 lg:grid-cols-2">
        <VCard :title="$t('bms.cells.title')" :subtitle="$t('bms.cells.subtitle')">
          <template #header>
            <span
              class="inline-flex items-center rounded-lg px-3 py-2 text-xs font-medium"
              :class="
                view.deltaBalanced
                  ? 'bg-green-main/10 text-green-dark-55 dark:text-green-main'
                  : 'bg-amber-main/10 text-amber-dark-75 dark:text-amber-main'
              "
            >
              {{ $t('bms.cells.delta') }}: {{ view.deltaMv }} {{ $t('bms.units.mv') }}
            </span>
          </template>

          <div class="grid grid-cols-2 gap-3 sm:gap-4">
            <VCard v-for="cell in view.cells" :key="cell.index" variant="outline" padding="none">
              <div class="p-3 sm:p-4">
                <div class="flex flex-wrap items-center justify-between gap-2">
                  <span class="text-xs text-gray-dark-25 dark:text-gray-main">
                    {{ $t('bms.cells.cell', { n: cell.index }) }}
                  </span>
                  <span
                    v-if="cell.isMax"
                    class="rounded-lg bg-cyan-main/10 px-2 py-1 text-xs font-medium text-blue-dark-25 dark:text-cyan-main"
                  >
                    {{ $t('bms.cells.max') }}
                  </span>
                  <span
                    v-else-if="cell.isMin"
                    class="rounded-lg bg-amber-main/10 px-2 py-1 text-xs font-medium text-amber-dark-75 dark:text-amber-main"
                  >
                    {{ $t('bms.cells.min') }}
                  </span>
                </div>

                <div class="mt-2 text-lg font-bold sm:text-xl">
                  {{ cell.voltage }} {{ $t('bms.units.v') }}
                </div>

                <div class="mt-2 h-2 overflow-hidden rounded-full bg-cyan-main/10">
                  <div
                    class="h-full rounded-full"
                    :class="cell.isMin ? 'bg-amber-main' : 'bg-cyan-main'"
                    :style="{ width: `${cell.percent}%` }"
                  ></div>
                </div>
              </div>
            </VCard>
          </div>
        </VCard>

        <VCard :title="$t('bms.temperatures.title')" :subtitle="$t('bms.temperatures.subtitle')">
          <div class="grid grid-cols-2 gap-3 sm:gap-4">
            <VCard v-for="sensor in view.temperatures" :key="sensor.index" variant="outline" padding="none">
              <div class="p-3 sm:p-4">
                <div class="flex items-center gap-2 text-xs text-gray-dark-25 dark:text-gray-main">
                  <VIcon name="therm" :size="16" class="shrink-0" aria-hidden="true" />
                  <span class="min-w-0">{{ $t('bms.temperatures.sensor', { n: sensor.index }) }}</span>
                </div>

                <div class="mt-2 text-lg font-bold sm:text-xl">
                  {{ sensor.value }}<span v-if="sensor.raw !== 0"> °C</span>
                </div>
              </div>
            </VCard>
          </div>
        </VCard>
      </section>

      <section class="grid gap-4 lg:grid-cols-[minmax(0,1.35fr)_minmax(0,1fr)]">
        <VCard :title="$t('bms.status.title')" :subtitle="$t('bms.status.subtitle')">
          <ul class="divide-y divide-gray-light-10/70 dark:divide-white/10">
            <li
              v-for="row in statusRows"
              :key="row.key"
              class="flex items-center justify-between gap-4 py-3 first:pt-0 last:pb-0"
            >
              <div class="flex min-w-0 items-center gap-3">
                <span class="grid size-9 shrink-0 place-items-center rounded-lg" :class="row.iconClass">
                  <VIcon :name="row.icon" :size="18" aria-hidden="true" />
                </span>
                <span class="min-w-0 text-sm font-medium">{{ row.label }}</span>
              </div>

              <span
                class="inline-flex shrink-0 items-center gap-2 rounded-lg px-3 py-2 text-xs font-medium"
                :class="row.chipClass"
              >
                <VIcon :name="row.chipIcon" :size="14" aria-hidden="true" />
                {{ row.chipText }}
              </span>
            </li>
          </ul>

          <ul v-if="hasWarnings" class="mt-4 flex flex-wrap gap-2">
            <li
              v-for="code in view.warnings"
              :key="code"
              class="inline-flex items-center gap-2 rounded-lg bg-red-main/10 px-3 py-2 text-xs text-red-dark-25 dark:text-red-main"
            >
              <VIcon name="shield" :size="14" aria-hidden="true" />
              <span>{{ $t(`bms.warnings.${code}`) }}</span>
            </li>
          </ul>
        </VCard>

        <VCard :title="$t('bms.info.title')" :subtitle="$t('bms.info.subtitle')">
          <dl class="grid gap-4 sm:grid-cols-2">
            <div>
              <dt class="text-xs text-gray-dark-25 dark:text-gray-main">{{ $t('bms.info.bms') }}</dt>
              <dd class="mt-2 text-sm font-medium">{{ $t('bms.info.bmsValue') }}</dd>
            </div>

            <div>
              <dt class="text-xs text-gray-dark-25 dark:text-gray-main">{{ $t('bms.info.cells') }}</dt>
              <dd class="mt-2 text-sm font-medium">{{ view.cellCount }}S</dd>
            </div>

            <div class="sm:col-span-2">
              <dt class="text-xs text-gray-dark-25 dark:text-gray-main">{{ $t('bms.info.version') }}</dt>
              <dd class="mt-2 font-mono text-xs break-all">{{ view.version }}</dd>
            </div>

            <div>
              <dt class="text-xs text-gray-dark-25 dark:text-gray-main">
                {{ $t('bms.info.temperatureSensors') }}
              </dt>
              <dd class="mt-2 text-sm font-medium">{{ view.tempCount }} NTC</dd>
            </div>

            <div>
              <dt class="text-xs text-gray-dark-25 dark:text-gray-main">{{ $t('bms.info.chemistry') }}</dt>
              <dd class="mt-2 text-sm font-medium">LiFePO4</dd>
            </div>
          </dl>
        </VCard>
      </section>
    </template>

    <VCard v-else padding="lg">
      <div class="flex flex-col items-center justify-center py-8 text-center">
        <div class="grid size-16 place-items-center rounded-full bg-cyan-main/10 text-blue-dark-25 dark:text-cyan-main">
          <VIcon :name="isInit ? 'battery' : 'refresh'" :size="32" aria-hidden="true" />
        </div>
        <h2 class="mt-4">{{ isInit ? $t('bms.empty.title') : $t('bms.loading') }}</h2>
        <p class="mt-2 max-w-md text-sm text-gray-dark-25 dark:text-gray-main">{{ $t('bms.empty.hint') }}</p>
        <VButton class="mt-6" variant="soft" color="blue" @click="emit('refresh')">
          <VIcon name="refresh" :size="18" aria-hidden="true" />
          {{ $t('bms.refresh') }}
        </VButton>
      </div>
    </VCard>
  </div>
</template>
