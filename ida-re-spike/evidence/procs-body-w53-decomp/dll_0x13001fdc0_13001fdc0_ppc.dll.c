// requested: 0x13001fdc0
// resolved: FUN_13001fdc0 @ 13001fdc0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_13001fdc0(undefined8 param_1,undefined8 param_2,longlong *param_3,undefined8 param_4)

{
  undefined8 uVar1;
  int iVar2;
  longlong lVar3;
  longlong lVar4;
  longlong lVar5;
  undefined1 auStack_218 [32];
  undefined8 uStack_1f8;
  undefined8 uStack_1f0;
  undefined8 uStack_1e8;
  undefined8 uStack_1e0;
  longlong lStack_1d8;
  longlong lStack_1d0;
  undefined8 uStack_1c8;
  undefined1 auStack_1b8 [24];
  short sStack_1a0;
  undefined1 auStack_168 [288];
  ulonglong uStack_48;
  
  uStack_48 = _DAT_130067140 ^ (ulonglong)auStack_218;
  func_0x000130005e30(auStack_1b8);
  iVar2 = func_0x0001300316fb(auStack_1b8,param_2);
  if (iVar2 != 0) {
    lStack_1d8 = 0;
    lStack_1d0 = 0;
    uStack_1c8 = 0;
    iVar2 = (int)param_3[1];
    lVar4 = (longlong)iVar2;
    if (iVar2 != 0) {
      lStack_1d8 = func_0x000130031503(&lStack_1d8,0,lVar4,4);
      func_0x000130032db4(lStack_1d8 + lStack_1d0 * 4,0,(lVar4 - lStack_1d0) * 4);
      lStack_1d0 = lVar4;
      if (0 < iVar2) {
        lVar3 = 0;
        lVar5 = 0;
        do {
          *(uint *)(lStack_1d8 + lVar3 * 4) = (uint)*(ushort *)(*param_3 + 8 + lVar5);
          lVar3 = lVar3 + 1;
          lVar5 = lVar5 + 0x50;
        } while (lVar3 < lVar4);
      }
    }
    iVar2 = FUN_13001f3a0(param_1,auStack_1b8,lStack_1d8,iVar2);
    if (-1 < iVar2) {
      uStack_1e0 = 0;
      func_0x00013003179d(&uStack_1e0,*param_3 + 0x40 + (longlong)iVar2 * 0x50);
      uVar1 = *(undefined8 *)(*param_3 + 0x10 + (longlong)iVar2 * 0x50);
      uStack_1e8 = 0;
      func_0x00013003179d(&uStack_1e8,&uStack_1e0);
      if ((sStack_1a0 == 0x119) || (sStack_1a0 == 0x11d)) {
        uStack_1f8 = uVar1;
        uStack_1f0 = param_4;
        FUN_13001d960(param_1,auStack_1b8,auStack_168,&uStack_1e8);
      }
      func_0x0001300317a3(&uStack_1e8);
      func_0x0001300317a3(&uStack_1e0);
    }
    if (lStack_1d8 != 0) {
      lStack_1d0 = 0;
      func_0x000130031551();
    }
  }
  FUN_130032010(uStack_48 ^ (ulonglong)auStack_218);
  return;
}

