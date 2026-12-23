// requested: get_sreg_range
// resolved: get_sreg_range @ 100106c80


bool get_sreg_range(undefined8 *param_1)

{
  undefined8 uVar1;
  undefined8 *puVar2;
  
                    /* 0x106c80  791  get_sreg_range */
  puVar2 = (undefined8 *)
           FUN_100101a70(*(undefined8 *)(**(longlong **)(lRam0000000101fc2c48 + 0x5a8) + 0x608));
  if ((puVar2 != (undefined8 *)0x0) && (param_1 != (undefined8 *)0x0)) {
    uVar1 = puVar2[1];
    *param_1 = *puVar2;
    param_1[1] = uVar1;
  }
  return puVar2 != (undefined8 *)0x0;
}

