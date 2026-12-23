// requested: simpleline_place_t__serialize
// resolved: simpleline_place_t__serialize @ 10011db10


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void simpleline_place_t__serialize(longlong param_1,undefined8 param_2)

{
  longlong lVar1;
  undefined1 auStack_38 [32];
  undefined1 auStack_18 [5];
  undefined1 auStack_13 [3];
  ulonglong uStack_10;
  
                    /* 0x11db10  1736  simpleline_place_t__serialize */
  uStack_10 = _DAT_101fb7140 ^ (ulonglong)auStack_38;
  lVar1 = pack_dd(auStack_18,auStack_13,*(undefined4 *)(param_1 + 8));
  FUN_1000497a0(param_2,auStack_18,lVar1 - (longlong)auStack_18);
  lVar1 = pack_dd(auStack_18,auStack_13,*(undefined4 *)(param_1 + 0x10));
  FUN_1000497a0(param_2,auStack_18,lVar1 - (longlong)auStack_18);
  FUN_1015efaf0(uStack_10 ^ (ulonglong)auStack_38);
  return;
}

