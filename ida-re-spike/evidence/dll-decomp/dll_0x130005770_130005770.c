// requested: 0x130005770
// resolved: FUN_130005770 @ 130005770


undefined8 FUN_130005770(undefined8 param_1,int param_2)

{
  undefined8 *puVar1;
  undefined8 uVar2;
  
  if (param_2 != 0x59) {
    return 0;
  }
  puVar1 = (undefined8 *)func_0x00013000730e();
  if (puVar1 == (undefined8 *)0x0) {
    puVar1 = (undefined8 *)0x0;
  }
  else {
    uVar2 = func_0x00013000737a();
    puVar1[2] = uVar2;
    uVar2 = func_0x000130007380();
    puVar1[3] = uVar2;
    uVar2 = func_0x000130007386();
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
    *puVar1 = &UNK_13000dce8;
    puVar1[0xf] = 0xffffffffffffffff;
    puVar1[0x11] = 0;
    puVar1[0x12] = 0;
    puVar1[0x13] = 0;
    puVar1[0x14] = 0;
    puVar1[0x15] = 0;
    puVar1[0x16] = 0;
    puVar1[0x17] = 0;
    puVar1[0x18] = 0;
    puVar1[0x19] = 0;
    *(undefined4 *)(puVar1 + 0x1a) = 0;
    puVar1[0x1b] = puVar1 + 0xf;
    puVar1[0x10] = &UNK_13000dbc0;
    *(undefined4 *)(puVar1 + 0x1c) = 0;
    *(undefined2 *)(puVar1 + 0x1d) = 0;
    *(undefined1 *)((longlong)puVar1 + 0xea) = 0;
  }
                    /* WARNING: Could not recover jumptable at 0x00013000738c. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  uVar2 = set_module_data(0x130010140,puVar1);
  return uVar2;
}

