// requested: 0x13000b320
// resolved: FUN_13000b320 @ 13000b320


undefined8 FUN_13000b320(undefined8 param_1,int param_2)

{
  undefined8 *puVar1;
  undefined8 uVar2;
  
  if (param_2 != 0x59) {
    return 0;
  }
  puVar1 = (undefined8 *)qalloc_or_throw(0xd8);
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
    *puVar1 = &PTR_FUN_130012428;
    puVar1[0xf] = 0xffffffffffffffff;
    puVar1[0x10] = 0xffffffffffffffff;
    puVar1[0x12] = 0;
    puVar1[0x11] = &PTR_FUN_130012418;
    puVar1[0x13] = puVar1;
    puVar1[0x14] = 0;
    puVar1[0x15] = 0;
    puVar1[0x16] = 0;
    *(undefined2 *)(puVar1 + 0x17) = 1;
    *(undefined4 *)((longlong)puVar1 + 0xbc) = 0;
    puVar1[0x18] = 0xffffffffffffffff;
    puVar1[0x19] = 0xffffffffffffffff;
    *(undefined1 *)(puVar1 + 0x1a) = 0;
  }
  uVar2 = set_module_data(&DAT_130016230,puVar1);
  return uVar2;
}

