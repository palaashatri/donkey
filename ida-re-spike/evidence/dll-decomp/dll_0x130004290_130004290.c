// requested: 0x130004290
// resolved: FUN_130004290 @ 130004290


undefined8 * FUN_130004290(undefined8 param_1,int param_2)

{
  undefined8 *puVar1;
  undefined8 uVar2;
  
  if (param_2 != 0x59) {
    return (undefined8 *)0x0;
  }
  puVar1 = (undefined8 *)func_0x0001300046d4(0x80);
  if (puVar1 == (undefined8 *)0x0) {
    puVar1 = (undefined8 *)0x0;
  }
  else {
    uVar2 = func_0x000130004698();
    puVar1[2] = uVar2;
    uVar2 = func_0x0001300046ec();
    puVar1[3] = uVar2;
    uVar2 = func_0x0001300046f2();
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
    *puVar1 = &UNK_13001dff0;
    *(undefined4 *)(puVar1 + 0xf) = 0xffffffff;
    *(undefined1 *)((longlong)puVar1 + 0x7c) = 0;
  }
  return puVar1;
}

