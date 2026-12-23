// requested: get_xrefpos
// resolved: get_xrefpos @ 1001e7660


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void get_xrefpos(undefined8 *param_1,undefined8 param_2)

{
  char cVar1;
  undefined1 uVar2;
  uint uVar3;
  undefined8 uVar4;
  longlong lVar5;
  ulonglong uVar6;
  undefined1 auStack_68 [32];
  undefined4 uStack_48;
  undefined1 *puStack_38;
  undefined1 *puStack_30;
  undefined1 auStack_28 [16];
  ulonglong uStack_18;
  
                    /* 0x1e7660  846  get_xrefpos */
  uStack_18 = _DAT_101fb7140 ^ (ulonglong)auStack_68;
  uVar4 = ea2node(param_2);
  uStack_48 = 0x53;
  lVar5 = netnode_supval(uVar4,0x1b,auStack_28,0xb);
  if (lVar5 < 2) {
    FUN_1015efaf0(uStack_18 ^ (ulonglong)auStack_68);
    return;
  }
  if (param_1 != (undefined8 *)0x0) {
    puStack_38 = auStack_28;
    puStack_30 = auStack_28 + lVar5;
    cVar1 = func_0x0001003b6bc0();
    if (cVar1 == '\0') {
      uVar6 = unpack_dq(&puStack_38,puStack_30);
    }
    else {
      uVar3 = unpack_dd();
      uVar6 = (ulonglong)uVar3;
      if (uVar3 == 0xffffffff) {
        uVar6 = 0xffffffffffffffff;
      }
    }
    uVar4 = node2ea(uVar6);
    *param_1 = uVar4;
    uVar2 = 0;
    if (puStack_38 < puStack_30) {
      uVar2 = *puStack_38;
    }
    *(undefined1 *)(param_1 + 1) = uVar2;
  }
  FUN_1015efaf0(uStack_18 ^ (ulonglong)auStack_68);
  return;
}

