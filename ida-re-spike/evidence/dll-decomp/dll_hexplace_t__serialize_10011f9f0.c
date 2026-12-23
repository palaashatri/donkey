// requested: hexplace_t__serialize
// resolved: hexplace_t__serialize @ 10011f9f0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void hexplace_t__serialize(longlong param_1,longlong *param_2)

{
  ulonglong uVar1;
  longlong lVar2;
  ulonglong uVar3;
  undefined1 auStack_48 [32];
  undefined1 auStack_28 [10];
  undefined1 auStack_1e [6];
  ulonglong uStack_18;
  
                    /* 0x11f9f0  889  hexplace_t__serialize */
  uStack_18 = _DAT_101fb7140 ^ (ulonglong)auStack_48;
  idaplace_t__serialize();
  lVar2 = pack_dq(auStack_28,auStack_1e,*(undefined8 *)(param_1 + 0x18));
  lVar2 = lVar2 - (longlong)auStack_28;
  if (lVar2 != 0) {
    uVar1 = param_2[1];
    uVar3 = uVar1 + lVar2;
    if (uVar3 < uVar1) {
      uVar3 = 0x7fffffffffffffff;
    }
    FUN_10002c830(param_2,uVar3);
    func_0x0001015f0de4(*param_2 + uVar1,auStack_28,lVar2);
  }
  FUN_1015efaf0(uStack_18 ^ (ulonglong)auStack_48);
  return;
}

