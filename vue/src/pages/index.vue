<script setup lang="ts">
import { computed } from 'vue';

import { deviceBlockStorage, useBlock } from 'vuesp-components/components';
import { bmsWidgetDefinition, WidgetHost } from 'vuesp-components/widgets';

import { useConnection } from '@/composables/useConnection';
import { useLocale } from '@/composables/useLocale';
import { KEY } from '@/utils/const';

const { main } = useConnection((send) => {
  send(KEY.DEVICE);
});

const { $t, i18n } = useLocale();

const block = useBlock(bmsWidgetDefinition, main, { storage: deviceBlockStorage });

const widgetConfig = computed(() => ({
  locale: i18n.state.locale,
}));
</script>

<template>
  <div class="pb-10">
    <div class="h-96">
      <WidgetHost
        :definition="bmsWidgetDefinition"
        :config="block.config"
        :context="block.context"
        :widget-config="widgetConfig"
        :t="$t"
        :locale="i18n.state.locale"
        editable
        @update:config="block.update"
      />
    </div>
  </div>
</template>
