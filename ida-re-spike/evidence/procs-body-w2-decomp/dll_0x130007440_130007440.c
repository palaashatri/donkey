// requested: 0x130007440
// resolved: FUN_130007440 @ 130007440


undefined8 FUN_130007440(undefined8 param_1,int param_2)

{
  undefined8 *puVar1;
  undefined8 uVar2;
  
  if (param_2 != 0x59) {
    return 0;
  }
  puVar1 = (undefined8 *)qalloc_or_throw(0x260);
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
    *puVar1 = &PTR_FUN_130010558;
    puVar1[0xf] = 0xffffffffffffffff;
    puVar1[0x49] = 0xffffffffffffffff;
    *(undefined4 *)(puVar1 + 0x4a) = 0;
    *(undefined4 *)((longlong)puVar1 + 0x254) = 0x3f7fb7ff;
    *(undefined2 *)(puVar1 + 0x4b) = 0x100;
    *(undefined1 *)((longlong)puVar1 + 0x25a) = 1;
  }
  uVar2 = set_module_data(&DAT_130013180,puVar1);
  return uVar2;
}

