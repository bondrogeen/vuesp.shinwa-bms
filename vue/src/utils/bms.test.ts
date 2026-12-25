import test from 'node:test';
import assert from 'node:assert/strict';

import { createBmsView, getBmsState, hasBmsData } from './bms.ts';
import type { IDevice } from '../generated/protocol.ts';

const makeDevice = (overrides: Partial<IDevice> = {}): IDevice => ({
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
  ...overrides,
});

test('current device fixture produces an idle 100% view', () => {
  const device = makeDevice({
    voltage: 13327,
    current: 0,
    capacity: 10000,
    fccRaw: 10000,
    SOC: 100,
    cycle: 1,
    cell1: 3336,
    cell2: 3336,
    cell3: 3331,
    cell4: 3324,
    temp1: 231,
    temp2: 233,
    temp3: 231,
    temp4: 250,
    status3: 6,
    cellCount: 4,
    tempCount: 4,
    version: '0973-003V1.00-0000-F04100',
  });

  assert.equal(hasBmsData(device), true);
  assert.equal(getBmsState(device), 'idle');

  const view = createBmsView(device);

  assert.equal(view.hasData, true);
  assert.equal(view.state, 'idle');
  assert.equal(view.soc, 100);
  assert.equal(view.voltage, '13.33');
  assert.equal(view.current, '0.00');
  assert.equal(view.power, '0');
  assert.equal(view.capacity, '100.0');
  assert.equal(view.fullCapacity, '100.0');
  assert.equal(view.cycles, 1);
  assert.equal(view.cellCount, 4);
  assert.equal(view.tempCount, 4);
  assert.equal(view.deltaMv, 12);
  assert.equal(view.deltaBalanced, true);

  assert.deepEqual(
    view.cells.map((cell) => ({
      voltage: cell.voltage,
      isMax: cell.isMax,
      isMin: cell.isMin,
    })),
    [
      { voltage: '3.336', isMax: true, isMin: false },
      { voltage: '3.336', isMax: true, isMin: false },
      { voltage: '3.331', isMax: false, isMin: false },
      { voltage: '3.324', isMax: false, isMin: true },
    ],
  );

  assert.deepEqual(
    view.temperatures.map((temperature) => temperature.value),
    ['23.1', '23.3', '23.1', '25.0'],
  );

  assert.equal(view.chargeMosfet, true);
  assert.equal(view.dischargeMosfet, true);
  assert.deepEqual(view.warnings, []);
  assert.equal(view.timeDirection, null);
  assert.equal(view.remainingMinutes, null);
  assert.equal(view.version, '0973-003V1.00-0000-F04100');
});

test('zeroed device is offline without data', () => {
  const device = makeDevice();

  assert.equal(hasBmsData(device), false);
  assert.equal(getBmsState(device), 'offline');

  const view = createBmsView(device);

  assert.equal(view.hasData, false);
  assert.equal(view.state, 'offline');
  assert.deepEqual(view.warnings, []);
  assert.equal(view.cells.length, 4);
  assert.deepEqual(
    view.cells.map((cell) => cell.voltage),
    ['—', '—', '—', '—'],
  );
  assert.equal(view.deltaMv, 0);
  assert.equal(view.temperatures.length, 4);
  assert.deepEqual(
    view.temperatures.map((temperature) => temperature.value),
    ['—', '—', '—', '—'],
  );
  assert.equal(view.version, '—');
});

test('positive current reports charging time to full', () => {
  const device = makeDevice({
    voltage: 13200,
    current: 1000,
    capacity: 5000,
    fccRaw: 10000,
    SOC: 50,
    status3: 2,
  });

  assert.equal(hasBmsData(device), true);
  assert.equal(getBmsState(device), 'charge');

  const view = createBmsView(device);

  assert.equal(view.state, 'charge');
  assert.equal(view.timeDirection, 'full');
  assert.equal(view.remainingMinutes, 300);
  assert.equal(view.chargeMosfet, true);
  assert.equal(view.dischargeMosfet, false);
  assert.equal(view.power, '132');
  assert.equal(view.voltage, '13.20');
  assert.equal(view.current, '10.00');
  assert.equal(view.capacity, '50.0');
  assert.equal(view.fullCapacity, '100.0');
  assert.equal(view.soc, 50);
});

test('negative current reports discharging time to empty', () => {
  const device = makeDevice({
    voltage: 13200,
    current: -1000,
    capacity: 5000,
    fccRaw: 10000,
    SOC: 50,
  });

  assert.equal(getBmsState(device), 'discharge');

  const view = createBmsView(device);

  assert.equal(view.state, 'discharge');
  assert.equal(view.timeDirection, 'empty');
  assert.equal(view.remainingMinutes, 300);
  assert.equal(view.power, '-132');
  assert.equal(view.current, '-10.00');
});

test('status bit masks map to ordered warning codes', () => {
  const device = makeDevice({
    voltage: 13200,
    status1: 0x80 | 0x08 | 0x04 | 0x02,
    status2: 0x01,
  });

  const view = createBmsView(device);

  assert.deepEqual(view.warnings, [
    'chargeHighVoltage',
    'overVoltage',
    'lowVoltage',
    'cellLowVoltage',
    'chargeHighTemp',
  ]);

  const lowVoltageView = createBmsView(makeDevice({ voltage: 13200, status1: 0x04 }));
  assert.deepEqual(lowVoltageView.warnings, ['lowVoltage']);
});

test('delta balance threshold is 30 mV inclusive', () => {
  const balanced = createBmsView(
    makeDevice({ voltage: 13200, cellCount: 2, cell1: 3330, cell2: 3300 }),
  );
  assert.equal(balanced.deltaMv, 30);
  assert.equal(balanced.deltaBalanced, true);

  const unbalanced = createBmsView(
    makeDevice({ voltage: 13200, cellCount: 2, cell1: 3331, cell2: 3300 }),
  );
  assert.equal(unbalanced.deltaMv, 31);
  assert.equal(unbalanced.deltaBalanced, false);
});

test('cellCount and tempCount limit returned items and zero temperature is a dash', () => {
  const device = makeDevice({
    voltage: 13200,
    cellCount: 2,
    tempCount: 1,
    cell1: 3300,
    cell2: 3310,
    cell3: 3400,
    cell4: 3500,
    temp1: 0,
    temp2: 250,
  });

  const view = createBmsView(device);

  assert.equal(view.cells.length, 2);
  assert.deepEqual(
    view.cells.map((cell) => cell.voltage),
    ['3.300', '3.310'],
  );
  assert.equal(view.temperatures.length, 1);
  assert.equal(view.temperatures[0].raw, 0);
  assert.equal(view.temperatures[0].value, '—');
});
