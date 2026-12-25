import { defineStore } from 'pinia';
import { useWebSocket } from '@/stores/WebSocket';
import { KEY } from '@/generated/protocol';
import type { IVars, TKey } from '@/generated/protocol';
import { useAppStore } from './AppStore.ts';

import type { TMessage } from '@/types';
import type { IWebSocketStore, IPort, IDallas, IProgress, IMessage, IDiscovery, IInfo, IDevice, IBuffer, IEvent, ISettings } from '@/types';

type TMessageListener = (message: TMessage) => void;

/** Non-reactive listener registry: transport consumers subscribe here instead of the event bus. */
const messageListeners = new Set<TMessageListener>();

const initialState = (): IWebSocketStore => ({
  main: {
    ports: {},
    info: {
      id: 0,
      firmware: [],
      totalBytes: 0,
      usedBytes: 0,
      uptime: 0,
      date: 0,
      name: '',
      board: 0,
      freeHeap: 0,
      minFreeHeap: 0,
      maxBlock: 0,
      stackFree: 0,
      fragmentation: 0,
      loopLastUs: 0,
      loopMaxUs: 0,
      loopP95Us: 0,
      loopCount: 0,
      clients: 0,
      scripts: 0,
      peers: 0,
      wifi: 0,
      diagnostics: 0,
      ethernet: 0,
      ethSpeed: 0,
      ethIp: [0, 0, 0, 0],
    },
    device: {
      key: 0,
      command: 0,
      voltage: 0,
      current: 0,
      capacity: 0,
      fccRaw: 0,
      cycle: 0,
      lastTime: 0,
      dccRaw: 0,
      SOC: 0,
      protectionStatus: 0,
      cell1: 0,
      cell2: 0,
      cell3: 0,
      cell4: 0,
      temp1: 0,
      temp2: 0,
      temp3: 0,
      temp4: 0,
      cellStatus1: 0,
      cellStatus2: 0,
      cellStatus3: 0,
      cellStatus4: 0,
      tempStatus1: 0,
      tempStatus2: 0,
      tempStatus3: 0,
      tempStatus4: 0,
      chgCurrStatus: 0,
      totalVoltStatus: 0,
      dsgCurrStatus: 0,
      cellCount: 0,
      status1: 0,
      status2: 0,
      status3: 0,
      status4: 0,
      status5: 0,
      status6: 0,
      status7: 0,
      status8: 0,
      status9: 0,
      tempCount: 0,
      version: '',
      analog: 0,
      now: 0,
      list: 0,
      message: '',
    },
    buffer: { empty: 0, head: 0, tail: 0, count: 0, data: [] },
    event: { command: 0, subCommand: 0, value1: 0, value2: 0, name: '' },
    scriptVars: {
      command: 0,
      u0: 0,
      u1: 0,
      u2: 0,
      u3: 0,
      u4: 0,
      u5: 0,
      u6: 0,
      u7: 0,
      u8: 0,
      u9: 0,
      i0: 0,
      i1: 0,
      i2: 0,
      i3: 0,
      i4: 0,
      i5: 0,
      i6: 0,
      i7: 0,
      i8: 0,
      i9: 0,
      f0: 0,
      f1: 0,
      f2: 0,
      f3: 0,
      f4: 0,
      s0: '',
      s1: '',
    },
    dallas: {},
    discovery: {},
    slots: {},
  },
  settings: {
    wifiDhcp: 1,
    wifiMode: 1,
    authMode: 1,
    version: 1,
    device: 0,
    wifiIp: [],
    wifiSubnet: [],
    wifiGateway: [],
    wifiDns: [],
    wifiSsid: '',
    wifiPass: '',
    authLogin: '',
    authPass: '',
    ethEnabled: 0,
    ethDhcp: 1,
    ethIp: [],
    ethSubnet: [],
    ethGateway: [],
    ethDns: [],
    discovery: 0,
    discoveryInterval: 5,
    discoveryPort: 0,
  },
  progress: { status: 0, empty: 0, size: 0, length: 0 },
  message: { type: 0, active: 0, handler: 0, date: 0, index: 0, id: 0, len: 0, text: '' },
});

export const useWebSocketStore = defineStore('webSocketStore', {
  state: initialState,
  actions: {
    SET_SETTINGS(value: ISettings) {
      this.settings = value;
    },
    SET_PROGRESS(value: IProgress) {
      this.progress = value;
    },
    CLEAR_PROGRESS() {
      this.progress = { status: 0, empty: 0, size: 0, length: 0 };
    },
    SET_PORT(port: IPort) {
      const gpio = port.gpio.toString();
      this.main.ports[gpio] = port;
    },
    SET_DALLAS(data: IDallas) {
      const name = (data.address || []).map((i) => (i < 16 ? `0${i.toString(16)}` : i.toString(16))).join('');
      this.main.dallas[name] = data;
    },
    SET_DISCOVERY(data: IDiscovery) {
      const id = data.id.toString(16);
      this.main.discovery[id] = data;
    },
    SET_INFO(value: IInfo) {
      this.main.info = value;
    },
    SET_DEVICE(value: IDevice) {
      this.main.device = value;
    },
    SET_SCRIPTVARS(value: IVars) {
      this.main.scriptVars = value;
    },
    SET_BUFFER(value: IBuffer) {
      this.main.buffer = value;
    },
    SET_EVENT(value: IEvent) {
      this.main.event = value;
    },
    SET_MESSAGE(message: IMessage) {
      this.message = message;
      const { type } = message;
      if (type === 1) {
        const appStore = useAppStore();
        appStore.setNotification(message);
      }
      if (type === 2) {
        const index = message.index;
        this.main.slots[index || 0] = message;
      }
    },
    onMessage(data: TMessage) {
      switch (data.key) {
        case KEY.SETTINGS:
          this.SET_SETTINGS(data.object);
          break;
        case KEY.PROGRESS:
          this.SET_PROGRESS(data.object);
          break;
        case KEY.PORT:
          this.SET_PORT(data.object);
          break;
        case KEY.DALLAS:
          this.SET_DALLAS(data.object);
          break;
        case KEY.DISCOVERY:
          this.SET_DISCOVERY(data.object);
          break;
        case KEY.MESSAGE:
          this.SET_MESSAGE(data.object);
          break;
        case KEY.INFO:
          this.SET_INFO(data.object);
          break;
        case KEY.DEVICE:
          this.SET_DEVICE(data.object);
          break;
        case KEY.VARS:
          this.SET_SCRIPTVARS(data.object);
          break;
        case KEY.BUFFER:
          this.SET_BUFFER(data.object);
          break;
        case KEY.EVENT:
          this.SET_EVENT(data.object);
          break;
        default:
          break;
      }
      this.notify(data);
    },
    subscribe(listener: TMessageListener): () => void {
      messageListeners.add(listener);
      return () => {
        messageListeners.delete(listener);
      };
    },
    notify(data: TMessage) {
      for (const listener of messageListeners) listener(data);
    },
    onSend(key: TKey | number, object?: object) {
      const store = useWebSocket();
      store.onSend(key, object);
    },
  },
});
