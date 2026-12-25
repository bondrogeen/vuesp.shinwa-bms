<script setup lang="ts">
import BmsDashboard from '@/components/bms/BmsDashboard.vue';
import { useConnection } from '@/composables/useConnection';
import { KEY } from '@/utils/const';

const { main, isInit, onSend } = useConnection((send) => {
  send(KEY.DEVICE);
  send(KEY.INFO);
});

const onRefresh = () => {
  onSend(KEY.DEVICE);
  onSend(KEY.INFO);
};
</script>

<template>
  <BmsDashboard :device="main.device" :is-init="isInit" @refresh="onRefresh" />
</template>
