// requested: 0x1300226d0
// resolved: FUN_1300226d0 @ 1300226d0


undefined8 FUN_1300226d0(undefined8 param_1,int param_2)

{
  undefined8 *puVar1;
  undefined8 uVar2;
  
  if (param_2 != 0x59) {
    return 0;
  }
  puVar1 = (undefined8 *)func_0x00013003155d();
  if (puVar1 == (undefined8 *)0x0) {
    puVar1 = (undefined8 *)0x0;
  }
  else {
    uVar2 = func_0x00013003170d();
    puVar1[2] = uVar2;
    uVar2 = func_0x0001300318ff();
    puVar1[3] = uVar2;
    uVar2 = func_0x000130031905();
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
    *puVar1 = &UNK_13005eeb8;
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
    puVar1[0x10] = &UNK_13005ee58;
    puVar1[0x1c] = puVar1;
    puVar1[0x1e] = 0;
    puVar1[0x1d] = &UNK_13005eea8;
    puVar1[0x1f] = puVar1;
    puVar1[0x20] = 0;
    puVar1[0x21] = 0;
    puVar1[0x22] = 0;
    puVar1[0x23] = 0;
    *(undefined4 *)(puVar1 + 0x24) = 0;
    puVar1[0x25] = 0;
    *(undefined1 *)(puVar1 + 0x26) = 0;
    puVar1[0x27] = 0;
    puVar1[0x28] = 0;
    puVar1[0x29] = 0;
    puVar1[0x2a] = 0;
    puVar1[0x2b] = 0xffffffffffffffff;
    puVar1[0x2c] = 0xffffffffffffffff;
    puVar1[0x2d] = 0xffffffffffffffff;
    puVar1[0x2e] = 0xffffffffffffffff;
    puVar1[0x2f] = 0;
    puVar1[0x30] = 0;
    puVar1[0x31] = 0;
    puVar1[0x32] = 0;
    puVar1[0x33] = 0;
    puVar1[0x34] = 0;
    puVar1[0x35] = 0xffffffffffffffff;
    puVar1[0x36] = 0xffffffffffffffff;
    puVar1[0x37] = 0xffffffffffffffff;
    puVar1[0x38] = 0;
    *(undefined4 *)(puVar1 + 0x39) = 7;
    *(undefined4 *)((longlong)puVar1 + 0x1cc) = 0x8000;
    *(undefined2 *)(puVar1 + 0x3a) = 0xffff;
    *(undefined4 *)((longlong)puVar1 + 0x1d4) = 0;
    *(undefined2 *)(puVar1 + 0x3b) = 0;
    *(undefined2 *)(puVar1 + 0x43) = 0;
    *(undefined4 *)((longlong)puVar1 + 0x21c) = 0xffffffff;
    puVar1[0x44] = 0xffffffffffffffff;
    *(undefined4 *)(puVar1 + 0x45) = 0xffffffff;
    *(undefined1 *)((longlong)puVar1 + 0x22c) = 0;
  }
                    /* WARNING: Could not recover jumptable at 0x000130031911. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  uVar2 = set_module_data(0x1300672bc,puVar1);
  return uVar2;
}

