// Demo sequence: blink GPIO13 three times, then turn it on and off.
// Change 13 to the output GPIO of your board.

$u0 = 0;
while ($u0 < 3) {
  $p13 = 255;
  wait(300);
  $p13 = 0;
  wait(300);
  $u0 = $u0 + 1;
}

$p13 = 255;
wait(500);
$p13 = 0;
log('gpio_demo done');
