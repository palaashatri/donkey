// requested: set_jumptable_info
// resolved: set_jumptable_info @ 1001e7d70


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void set_jumptable_info(undefined8 param_1,undefined8 *param_2)

{
  undefined8 uVar1;
  longlong lVar2;
  undefined1 auStack_58 [32];
  undefined4 uStack_38;
  undefined1 auStack_28 [20];
  undefined1 auStack_14 [4];
  ulonglong uStack_10;
  
                    /* 0x1e7d70  1652  set_jumptable_info */
  uStack_10 = _DAT_101fb7140 ^ (ulonglong)auStack_58;
  uVar1 = ea2node(*param_2);
  uVar1 = pack_dq(auStack_28,auStack_14,uVar1);
  lVar2 = pack_dq(uVar1,auStack_14,param_2[1]);
  uVar1 = ea2node(param_1);
  uStack_38 = 0x53;
  netnode_supset(uVar1,4,auStack_28,lVar2 - (longlong)auStack_28);
  FUN_1015efaf0(uStack_10 ^ (ulonglong)auStack_58);
  return;
}

