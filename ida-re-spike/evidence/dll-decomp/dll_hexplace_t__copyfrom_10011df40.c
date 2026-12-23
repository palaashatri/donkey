// requested: hexplace_t__copyfrom
// resolved: hexplace_t__copyfrom @ 10011df40


void hexplace_t__copyfrom(longlong param_1,longlong param_2)

{
                    /* 0x11df40  873  hexplace_t__copyfrom */
  *(undefined4 *)(param_1 + 8) = *(undefined4 *)(param_2 + 8);
  *(undefined8 *)(param_1 + 0x10) = *(undefined8 *)(param_2 + 0x10);
  *(undefined8 *)(param_1 + 0x18) = *(undefined8 *)(param_2 + 0x18);
  return;
}

