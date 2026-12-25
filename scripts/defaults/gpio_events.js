// GPIO examples. Change 13 to the output GPIO of your board.
// Events come from ports with "isButton" enabled in the GPIO page.

// Click: toggle GPIO13.
on('btn_c', (gpio, value) => {
  $p13 = $p13 ? 0 : 255;
  log('btn_c', gpio, value, $p13);
});

// Long press: toggle GPIO13.
on('btn_l', (gpio, value) => {
  $p13 = $p13 ? 0 : 255;
  log('btn_l', gpio, value, $p13);
});

// Repeat while held: write the GPIO and value to the log.
on('btn_r', (gpio, value) => {
  log('btn_r', gpio, value);
});
