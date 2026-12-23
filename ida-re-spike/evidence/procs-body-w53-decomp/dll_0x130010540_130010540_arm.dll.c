// requested: 0x130010540
// resolved: FUN_130010540 @ 130010540


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_130010540(longlong param_1,longlong *param_2,longlong param_3)

{
  undefined2 uVar1;
  int iVar2;
  longlong lVar3;
  undefined1 *puVar4;
  undefined1 auStack_78 [32];
  undefined4 uStack_58;
  undefined1 *puStack_48;
  undefined1 auStack_40 [24];
  ulonglong uStack_28;
  
  uStack_28 = _DAT_130078d00 ^ (ulonglong)auStack_78;
  uStack_58 = 0x146;
  lVar3 = func_0x000130055bb0(*(undefined8 *)(param_1 + 0xb0),param_3,auStack_40,0x12);
  if (0 < lVar3) {
    puStack_48 = auStack_40;
    puVar4 = auStack_40 + lVar3;
    iVar2 = func_0x000130055b98(&puStack_48,puVar4);
    if ((iVar2 == 1) && (param_2 != (longlong *)0x0)) {
      uVar1 = func_0x000130055b92(&puStack_48,puVar4);
      *(undefined2 *)(param_2 + 1) = uVar1;
      lVar3 = func_0x000130055b9e(&puStack_48,puVar4);
      *param_2 = lVar3 + param_3;
    }
  }
  FUN_1300563e0(uStack_28 ^ (ulonglong)auStack_78);
  return;
}

