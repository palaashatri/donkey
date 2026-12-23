// requested: get_jumptable_info
// resolved: get_jumptable_info @ 1001e7300


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void get_jumptable_info(undefined8 *param_1,undefined8 param_2)

{
  char cVar1;
  uint uVar2;
  undefined8 uVar3;
  longlong lVar4;
  ulonglong uVar5;
  undefined1 auStack_68 [32];
  undefined4 uStack_48;
  undefined1 *puStack_38;
  undefined1 *puStack_30;
  undefined1 auStack_28 [24];
  ulonglong uStack_10;
  
                    /* 0x1e7300  673  get_jumptable_info */
  uStack_10 = _DAT_101fb7140 ^ (ulonglong)auStack_68;
  uVar3 = ea2node(param_2);
  uStack_48 = 0x53;
  lVar4 = netnode_supval(uVar3,4,auStack_28,0x14);
  if ((1 < lVar4) && (param_1 != (undefined8 *)0x0)) {
    puStack_38 = auStack_28;
    puStack_30 = auStack_28 + lVar4;
    cVar1 = func_0x0001003b6bc0();
    if (cVar1 == '\0') {
      uVar5 = unpack_dq(&puStack_38,puStack_30);
    }
    else {
      uVar2 = unpack_dd();
      uVar5 = (ulonglong)uVar2;
      if (uVar2 == 0xffffffff) {
        uVar5 = 0xffffffffffffffff;
      }
    }
    uVar3 = node2ea(uVar5);
    *param_1 = uVar3;
    cVar1 = func_0x0001003b6bc0();
    if (cVar1 == '\0') {
      uVar5 = unpack_dq(&puStack_38,puStack_30);
    }
    else {
      uVar2 = unpack_dd();
      uVar5 = (ulonglong)uVar2;
      if (uVar2 == 0xffffffff) {
        uVar5 = 0xffffffffffffffff;
      }
    }
    param_1[1] = uVar5;
  }
  FUN_1015efaf0(uStack_10 ^ (ulonglong)auStack_68);
  return;
}

