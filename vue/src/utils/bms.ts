import type { IDevice } from '@/generated/protocol';
import type {
  IBmsCellView,
  IBmsTemperatureView,
  IBmsView,
  TBmsState,
  TBmsWarningCode,
} from '@/types';

export const BMS_CELL_MIN_MV = 2500;
export const BMS_CELL_MAX_MV = 3650;
export const BMS_BALANCE_WARN_MV = 30;

const BMS_STATE_CURRENT_EPSILON = 0.005;
const BMS_TIME_CURRENT_MIN = 0.01;

const clamp = (value: number, min: number, max: number): number => Math.min(max, Math.max(min, value));

export const hasBmsData = (device: IDevice): boolean =>
  device.voltage > 0 || device.SOC > 0 || device.cell1 > 0 || device.temp1 > 0;

export const getBmsState = (device: IDevice): TBmsState => {
  if (!hasBmsData(device)) return 'offline';

  const current = device.current / 100;
  if (current > BMS_STATE_CURRENT_EPSILON) return 'charge';
  if (current < -BMS_STATE_CURRENT_EPSILON) return 'discharge';
  return 'idle';
};

const getWarnings = (device: IDevice): TBmsWarningCode[] => {
  const warnings: TBmsWarningCode[] = [];
  if (device.status1 & 0x80) warnings.push('chargeHighVoltage');
  if (device.status1 & 0x08) warnings.push('overVoltage');
  if (device.status1 & 0x04) warnings.push('lowVoltage');
  if (device.status1 & 0x02) warnings.push('cellLowVoltage');
  if (device.status2 & 0x01) warnings.push('chargeHighTemp');
  return warnings;
};

const createCells = (device: IDevice, count: number): { cells: IBmsCellView[]; deltaMv: number } => {
  const rawCells = [device.cell1, device.cell2, device.cell3, device.cell4].slice(0, count);
  const valid = rawCells.filter((raw) => raw > 0);
  const min = valid.length ? Math.min(...valid) : 0;
  const max = valid.length ? Math.max(...valid) : 0;
  const deltaMv = valid.length ? max - min : 0;
  const hasSpread = valid.length > 1 && max !== min;

  const cells = rawCells.map<IBmsCellView>((rawMv, index) => ({
    index: index + 1,
    rawMv,
    voltage: rawMv > 0 ? (rawMv / 1000).toFixed(3) : '—',
    percent: clamp(((rawMv - BMS_CELL_MIN_MV) / (BMS_CELL_MAX_MV - BMS_CELL_MIN_MV)) * 100, 0, 100),
    isMin: hasSpread && rawMv === min,
    isMax: hasSpread && rawMv === max,
  }));

  return { cells, deltaMv };
};

const createTemperatures = (device: IDevice, count: number): IBmsTemperatureView[] => {
  const rawTemperatures = [device.temp1, device.temp2, device.temp3, device.temp4].slice(0, count);
  return rawTemperatures.map((raw, index) => ({
    index: index + 1,
    raw,
    value: raw === 0 ? '—' : (raw / 10).toFixed(1),
  }));
};

export const createBmsView = (device: IDevice): IBmsView => {
  const hasData = hasBmsData(device);
  const state = getBmsState(device);
  const currentA = device.current / 100;
  const cellCount = device.cellCount > 0 ? Math.min(4, device.cellCount) : 4;
  const tempCount = device.tempCount > 0 ? Math.min(4, device.tempCount) : 4;
  const { cells, deltaMv } = createCells(device, cellCount);
  const temperatures = createTemperatures(device, tempCount);
  const warnings = getWarnings(device);

  let timeDirection: IBmsView['timeDirection'] = null;
  let remainingMinutes: number | null = null;

  if (hasData && Math.abs(currentA) >= BMS_TIME_CURRENT_MIN) {
    const capacityAh = device.capacity / 100;
    const fullCapacityAh = device.fccRaw / 100;
    const remainingAh = state === 'charge' ? Math.max(0, fullCapacityAh - capacityAh) : Math.max(0, capacityAh);
    timeDirection = state === 'charge' ? 'full' : 'empty';

    if (remainingAh > 0) {
      const minutes = (remainingAh / Math.abs(currentA)) * 60;
      if (Number.isFinite(minutes)) remainingMinutes = Math.round(minutes);
    }
  }

  return {
    hasData,
    state,
    soc: clamp(Math.round(device.SOC), 0, 100),
    voltage: (device.voltage / 1000).toFixed(2),
    current: currentA.toFixed(2),
    power: String(Math.round((device.voltage / 1000) * currentA)),
    capacity: (device.capacity / 100).toFixed(1),
    fullCapacity: (device.fccRaw / 100).toFixed(1),
    cycles: device.cycle,
    cellCount,
    tempCount,
    cells,
    deltaMv,
    deltaBalanced: deltaMv <= BMS_BALANCE_WARN_MV,
    temperatures,
    chargeMosfet: Boolean(device.status3 & 2),
    dischargeMosfet: Boolean(device.status3 & 4),
    warnings,
    timeDirection,
    remainingMinutes,
    version: device.version.trim() || '—',
  };
};
