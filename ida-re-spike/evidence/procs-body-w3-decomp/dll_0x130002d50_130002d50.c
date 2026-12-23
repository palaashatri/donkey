// requested: 0x130002d50
// resolved: FUN_130002d50 @ 130002d50


undefined8 FUN_130002d50(undefined8 param_1,int param_2)

{
  undefined8 *puVar1;
  undefined8 uVar2;
  
  if (param_2 != 0x59) {
    return 0;
  }
  puVar1 = (undefined8 *)qalloc_or_throw();
  if (puVar1 == (undefined8 *)0x0) {
    puVar1 = (undefined8 *)0x0;
  }
  else {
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
    *puVar1 = &PTR_FUN_1300087c0;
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
    puVar1[0x10] = &PTR_FUN_130008760;
    puVar1[0x1c] = puVar1;
    puVar1[0x1e] = 0;
    puVar1[0x1d] = &PTR_FUN_1300087b0;
    puVar1[0x1f] = puVar1;
    *(undefined4 *)(puVar1 + 0x20) = 0x38;
    puVar1[0x21] = "AVR16";
    *(undefined4 *)(puVar1 + 0x22) = 0;
    *(undefined4 *)((longlong)puVar1 + 0x114) = 0x1002;
    *(undefined4 *)(puVar1 + 0x23) = 0x40;
    puVar1[0x24] = 0;
    puVar1[0x25] = 0;
    puVar1[0x26] = 0;
    *(undefined2 *)(puVar1 + 0x27) = 0;
    *(undefined8 *)((longlong)puVar1 + 0x13c) = 0;
    puVar1[0x29] = 0xffffffffffffffff;
    puVar1[0x2a] = 0;
    *(undefined4 *)(puVar1 + 0x2b) = 0;
    *(undefined2 *)((longlong)puVar1 + 0x15c) = 0;
    *(undefined1 *)((longlong)puVar1 + 0x15e) = 0;
  }
  uVar2 = set_module_data(&DAT_13000b180,puVar1);
  return uVar2;
}

