// requested: get_sourcefile
// resolved: get_sourcefile @ 10007ca90


undefined8 get_sourcefile(undefined8 param_1,undefined8 *param_2)

{
  undefined8 uVar1;
  undefined8 *puVar2;
  
                    /* 0x7ca90  785  get_sourcefile */
  puVar2 = (undefined8 *)FUN_10013ab00(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x448,param_1);
  if (puVar2 == (undefined8 *)0x0) {
    return 0;
  }
  if (param_2 != (undefined8 *)0x0) {
    uVar1 = puVar2[1];
    *param_2 = *puVar2;
    param_2[1] = uVar1;
  }
  return puVar2[2];
}

