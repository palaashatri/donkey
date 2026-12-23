// requested: 0x130002dd0
// resolved: FUN_130002dd0 @ 130002dd0


void FUN_130002dd0(longlong param_1,longlong param_2,byte param_3)

{
  byte bVar1;
  
  *(undefined1 *)(param_2 + 2) = *(undefined1 *)(param_1 + 0x1a);
  bVar1 = func_0x000130005378();
  *(undefined1 *)(param_2 + 1) = 8;
  *(ulonglong *)(param_2 + 0x10) = (ulonglong)bVar1 + 0xff00;
  *(ulonglong *)(param_2 + 8) = (ulonglong)(param_3 & 7);
  *(undefined1 *)(param_2 + 0x20) = 0x20;
  return;
}

