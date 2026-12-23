// requested: 0x130003b40
// resolved: FUN_130003b40 @ 130003b40


undefined8 FUN_130003b40(undefined8 param_1,int param_2)

{
  undefined8 *puVar1;
  undefined8 uVar2;
  
  if (param_2 != 0x59) {
    return 0;
  }
  puVar1 = (undefined8 *)func_0x00013000493d(0xa0);
  if (puVar1 != (undefined8 *)0x0) {
    uVar2 = func_0x000130004967();
    puVar1[2] = uVar2;
    uVar2 = func_0x00013000496d();
    puVar1[3] = uVar2;
    uVar2 = func_0x000130004973();
    puVar1[4] = uVar2;
    puVar1[5] = 0;
    puVar1[6] = 0;
    puVar1[7] = 0;
    puVar1[8] = 0;
    puVar1[9] = 0;
    puVar1[10] = 0;
    puVar1[0xb] = 0;
    puVar1[0xc] = 0;
    puVar1[1] = 0;
    puVar1[0xd] = 0xffffffffffffffff;
    puVar1[0xe] = 0;
    *puVar1 = &UNK_1300073b0;
    puVar1[0xf] = 0xffffffffffffffff;
    puVar1[0x10] = 0;
    puVar1[0x11] = 0;
    puVar1[0x12] = 0;
    *(undefined4 *)(puVar1 + 0x13) = 0xff000000;
  }
                    /* WARNING: Could not recover jumptable at 0x000130004979. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  uVar2 = set_module_data(0x13000a140,puVar1);
  return uVar2;
}

