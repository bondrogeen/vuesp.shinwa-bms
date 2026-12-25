import type { IDevice } from '@/generated/protocol';

export type TBmsState = 'offline' | 'idle' | 'charge' | 'discharge';

export type TBmsWarningCode = 'chargeHighVoltage' | 'overVoltage' | 'lowVoltage' | 'cellLowVoltage' | 'chargeHighTemp';

export interface IBmsCellView {
  index: number;
  rawMv: number;
  voltage: string;
  percent: number;
  isMin: boolean;
  isMax: boolean;
}

export interface IBmsTemperatureView {
  index: number;
  raw: number;
  value: string;
}

export interface IBmsView {
  hasData: boolean;
  state: TBmsState;
  soc: number;
  voltage: string;
  current: string;
  power: string;
  capacity: string;
  fullCapacity: string;
  cycles: number;
  cellCount: number;
  tempCount: number;
  cells: IBmsCellView[];
  deltaMv: number;
  deltaBalanced: boolean;
  temperatures: IBmsTemperatureView[];
  chargeMosfet: boolean;
  dischargeMosfet: boolean;
  warnings: TBmsWarningCode[];
  timeDirection: 'empty' | 'full' | null;
  remainingMinutes: number | null;
  version: string;
}

export interface IBmsProps {
  device: IDevice;
  isInit: boolean;
}

export interface IBmsEmits {
  refresh: [];
}
