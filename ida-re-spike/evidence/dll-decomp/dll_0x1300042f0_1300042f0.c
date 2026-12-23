// requested: 0x1300042f0
// resolved: FUN_1300042f0 @ 1300042f0


undefined8 FUN_1300042f0(undefined8 param_1,int param_2)

{
  undefined8 *puVar1;
  undefined8 uVar2;
  
  if (param_2 != 0x59) {
    return 0;
  }
  puVar1 = (undefined8 *)func_0x00013000673c();
  if (puVar1 == (undefined8 *)0x0) {
    puVar1 = (undefined8 *)0x0;
  }
  else {
    uVar2 = func_0x000130006838();
    puVar1[2] = uVar2;
    uVar2 = func_0x00013000683e();
    puVar1[3] = uVar2;
    uVar2 = func_0x000130006844();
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
    *puVar1 = &UNK_13000a1a8;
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
    puVar1[0x10] = &UNK_13000a148;
    puVar1[0x1c] = puVar1;
    puVar1[0x1e] = 0;
    puVar1[0x1d] = &UNK_13000a198;
    puVar1[0x1f] = puVar1;
    *(undefined4 *)(puVar1 + 0x20) = 0;
    puVar1[0x21] = 0;
    puVar1[0x22] = 0;
    *(undefined2 *)(puVar1 + 0x23) = 0x100;
  }
                    /* WARNING: Could not recover jumptable at 0x000130006850. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  uVar2 = set_module_data(0x13000c140,puVar1);
  return uVar2;
}

