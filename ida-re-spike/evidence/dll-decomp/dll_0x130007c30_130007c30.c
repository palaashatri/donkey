// requested: 0x130007c30
// resolved: FUN_130007c30 @ 130007c30


undefined8 FUN_130007c30(undefined8 param_1,int param_2)

{
  undefined8 *puVar1;
  undefined8 uVar2;
  
  if (param_2 != 0x59) {
    return 0;
  }
  puVar1 = (undefined8 *)func_0x0001300090d0(200);
  if (puVar1 != (undefined8 *)0x0) {
    uVar2 = func_0x00013000910c();
    puVar1[2] = uVar2;
    uVar2 = func_0x000130009112();
    puVar1[3] = uVar2;
    uVar2 = func_0x000130009118();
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
    *puVar1 = &UNK_13000e3e0;
    puVar1[0xf] = 0xffffffffffffffff;
    puVar1[0x10] = 0;
    puVar1[0x11] = 0;
    puVar1[0x12] = 0;
    *(undefined2 *)(puVar1 + 0x13) = 1;
    *(undefined4 *)((longlong)puVar1 + 0x9c) = 0;
    puVar1[0x14] = 0xffffffffffffffff;
    puVar1[0x15] = 0;
    *(undefined1 *)(puVar1 + 0x16) = 0;
    puVar1[0x17] = 0xffffffffffffffff;
    *(undefined4 *)(puVar1 + 0x18) = 0xffffffff;
  }
                    /* WARNING: Could not recover jumptable at 0x00013000911e. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  uVar2 = set_module_data(0x1300111e0,puVar1);
  return uVar2;
}

