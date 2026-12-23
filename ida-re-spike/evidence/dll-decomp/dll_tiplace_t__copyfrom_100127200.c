// requested: tiplace_t__copyfrom
// resolved: tiplace_t__copyfrom @ 100127200


void tiplace_t__copyfrom(longlong param_1,longlong param_2)

{
                    /* 0x127200  1784  tiplace_t__copyfrom */
  *(undefined4 *)(param_1 + 8) = *(undefined4 *)(param_2 + 8);
  *(undefined4 *)(param_1 + 0x10) = *(undefined4 *)(param_2 + 0x10);
  *(undefined8 *)(param_1 + 0x18) = *(undefined8 *)(param_2 + 0x18);
  return;
}

