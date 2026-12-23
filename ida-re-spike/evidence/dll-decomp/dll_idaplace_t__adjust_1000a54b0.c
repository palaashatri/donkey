// requested: idaplace_t__adjust
// resolved: idaplace_t__adjust @ 1000a54b0


void idaplace_t__adjust(longlong param_1)

{
  undefined8 uVar1;
  
                    /* 0xa54b0  901  idaplace_t__adjust */
  uVar1 = FUN_1000655b0(*(undefined8 *)(param_1 + 0x10));
  *(undefined8 *)(param_1 + 0x10) = uVar1;
  return;
}

