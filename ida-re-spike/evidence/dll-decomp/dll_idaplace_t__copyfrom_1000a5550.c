// requested: idaplace_t__copyfrom
// resolved: idaplace_t__copyfrom @ 1000a5550


void idaplace_t__copyfrom(longlong param_1,longlong param_2)

{
                    /* 0xa5550  906  idaplace_t__copyfrom */
  *(undefined4 *)(param_1 + 8) = *(undefined4 *)(param_2 + 8);
  *(undefined8 *)(param_1 + 0x10) = *(undefined8 *)(param_2 + 0x10);
  return;
}

