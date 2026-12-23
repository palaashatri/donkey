// requested: idaplace_t__serialize
// resolved: idaplace_t__serialize @ 1000a5c10


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void idaplace_t__serialize(longlong param_1,longlong *param_2)

{
  ulonglong uVar1;
  longlong lVar2;
  ulonglong uVar3;
  undefined1 auStack_48 [32];
  undefined1 auStack_28 [10];
  undefined1 auStack_1e [6];
  ulonglong uStack_18;
  
                    /* 0xa5c10  920  idaplace_t__serialize */
  uStack_18 = _DAT_101fb7140 ^ (ulonglong)auStack_48;
  FUN_10004bdc0(param_2,*(undefined4 *)(param_1 + 8));
  lVar2 = pack_dq(auStack_28,auStack_1e,*(undefined8 *)(param_1 + 0x10));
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

