// requested: get_sreg_range
// resolved: get_sreg_range @ 10010cbd0


bool get_sreg_range(undefined8 *param_1)

{
  undefined8 uVar1;
  undefined8 *puVar2;
  
                    /* 0x10cbd0  792  get_sreg_range */
  puVar2 = (undefined8 *)
           FUN_100107820(*(undefined8 *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x6c8));
  if ((puVar2 != (undefined8 *)0x0) && (param_1 != (undefined8 *)0x0)) {
    uVar1 = puVar2[1];
    *param_1 = *puVar2;
    param_1[1] = uVar1;
    uVar1 = puVar2[3];
    param_1[2] = puVar2[2];
    param_1[3] = uVar1;
  }
  return puVar2 != (undefined8 *)0x0;
}

