// requested: 0x13001c8e0
// resolved: FUN_13001c8e0 @ 13001c8e0


undefined8 FUN_13001c8e0(undefined8 param_1,int param_2)

{
  undefined8 *puVar1;
  undefined8 uVar2;
  
  if (param_2 != 0x59) {
    return 0;
  }
  puVar1 = (undefined8 *)func_0x00013002bb95(0x278);
  if (puVar1 != (undefined8 *)0x0) {
    uVar2 = func_0x00013002bccd();
    puVar1[2] = uVar2;
    uVar2 = func_0x00013002be41();
    puVar1[3] = uVar2;
    uVar2 = func_0x00013002be47();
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
    *(undefined4 *)(puVar1 + 0xf) = 6;
    *puVar1 = &UNK_1300451a0;
    puVar1[0x11] = 0;
    puVar1[0x10] = &UNK_130045190;
    puVar1[0x12] = puVar1;
    puVar1[0x13] = 0xffffffffffffffff;
    puVar1[0x14] = 0;
    puVar1[0x15] = 0;
    puVar1[0x16] = 0;
    *(undefined4 *)(puVar1 + 0x17) = 0;
    *(undefined2 *)((longlong)puVar1 + 0xbc) = 0x75;
    puVar1[0x18] = 0;
    puVar1[0x19] = 0;
    puVar1[0x1a] = 0;
    puVar1[0x1b] = 0;
    puVar1[0x1c] = 0;
    puVar1[0x1d] = 0;
    puVar1[0x1e] = 0;
    puVar1[0x1f] = 0;
    puVar1[0x20] = 0;
    puVar1[0x21] = 0;
    puVar1[0x22] = 0;
    puVar1[0x23] = 0;
    puVar1[0x24] = 0;
    puVar1[0x25] = 0;
    puVar1[0x26] = 0;
    *(undefined1 *)(puVar1 + 0x27) = 0;
    puVar1[0x28] = 0;
    puVar1[0x29] = 0;
    puVar1[0x2a] = 0;
    *(undefined4 *)(puVar1 + 0x2b) = 0;
    puVar1[0x2c] = 0xffffffffffffffff;
    puVar1[0x2d] = 0xffffffffffffffff;
    puVar1[0x2e] = 0xffffffffffffffff;
    puVar1[0x2f] = 0;
    *(undefined4 *)(puVar1 + 0x30) = 0xffffffff;
    *(undefined1 *)((longlong)puVar1 + 0x184) = 0;
    puVar1[0x31] = 0xffffffffffffffff;
    puVar1[0x32] = 0xffffffffffffffff;
    puVar1[0x48] = 0xffffffffffffffff;
    puVar1[0x49] = 0xffffffffffffffff;
    puVar1[0x4a] = 0xffffffffffffffff;
    *(undefined4 *)(puVar1 + 0x4b) = 0xffffffff;
    *(undefined2 *)((longlong)puVar1 + 0x25c) = 0xffff;
    *(undefined4 *)(puVar1 + 0x4c) = 0xffffffff;
    puVar1[0x4d] = 0;
    puVar1[0x4e] = 0;
  }
                    /* WARNING: Could not recover jumptable at 0x00013002be4d. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  uVar2 = set_module_data(0x130052310,puVar1);
  return uVar2;
}

