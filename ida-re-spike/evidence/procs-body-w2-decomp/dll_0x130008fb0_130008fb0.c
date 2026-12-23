// requested: 0x130008fb0
// resolved: FUN_130008fb0 @ 130008fb0


undefined8 FUN_130008fb0(undefined8 param_1,int param_2)

{
  undefined8 *puVar1;
  undefined8 uVar2;
  undefined4 uStack_44;
  undefined4 uStack_2c;
  
  if (param_2 != 0x59) {
    return 0;
  }
  puVar1 = (undefined8 *)qalloc_or_throw(0x130);
  if (puVar1 != (undefined8 *)0x0) {
    uVar2 = get_ph();
    puVar1[2] = uVar2;
    uVar2 = get_ash();
    puVar1[3] = uVar2;
    uVar2 = get_eah();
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
    *puVar1 = &PTR_FUN_130010008;
    puVar1[0xf] = 0xffffffffffffffff;
    puVar1[0x10] = 0;
    puVar1[0x11] = 0;
    puVar1[0x12] = 0;
    puVar1[0x13] = 0;
    *(undefined2 *)(puVar1 + 0x14) = 2;
    *(undefined4 *)((longlong)puVar1 + 0xa4) = 0;
    puVar1[0x15] = 1;
    puVar1[0x24] = 0;
    *(undefined4 *)(puVar1 + 0x25) = 0;
    *(undefined1 *)((longlong)puVar1 + 300) = 0;
    puVar1[0x16] = CONCAT44(uStack_44,0x38);
    puVar1[0x17] = &DAT_13000ff58;
    puVar1[0x18] = 0xd0400000006;
    puVar1[0x19] = CONCAT44(uStack_2c,0x40);
    puVar1[0x1a] = 0;
    puVar1[0x1b] = 0;
    puVar1[0x1c] = FUN_130009470;
    puVar1[0x1d] = CONCAT44(uStack_44,0x38);
    puVar1[0x1e] = &DAT_13000fef0;
    puVar1[0x1f] = 0xa200400000006;
    puVar1[0x20] = CONCAT44(uStack_2c,0x40);
    *(undefined4 *)(puVar1 + 0x21) = 0x30009360;
    *(undefined4 *)((longlong)puVar1 + 0x10c) = 1;
    *(undefined4 *)(puVar1 + 0x22) = 0;
    *(undefined4 *)((longlong)puVar1 + 0x114) = 0;
    puVar1[0x23] = 0;
  }
  uVar2 = set_module_data(&DAT_1300131e0,puVar1);
  return uVar2;
}

