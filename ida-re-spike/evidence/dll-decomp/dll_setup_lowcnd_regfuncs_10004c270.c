// requested: setup_lowcnd_regfuncs
// resolved: setup_lowcnd_regfuncs @ 10004c270


void setup_lowcnd_regfuncs(undefined8 param_1,undefined8 param_2)

{
  undefined8 *puVar1;
  
                    /* 0x4c270  1710  setup_lowcnd_regfuncs */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x628);
  *puVar1 = param_1;
  puVar1[1] = param_2;
  return;
}

