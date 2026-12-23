// requested: set_xrefpos
// resolved: set_xrefpos @ 1001e8580


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void set_xrefpos(undefined8 param_1,undefined8 *param_2)

{
  undefined8 uVar1;
  undefined1 *puVar2;
  undefined1 auStack_58 [32];
  undefined4 uStack_38;
  undefined1 auStack_28 [11];
  undefined1 auStack_1d [5];
  ulonglong uStack_18;
  
                    /* 0x1e8580  1705  set_xrefpos */
  uStack_18 = _DAT_101fb7140 ^ (ulonglong)auStack_58;
  uVar1 = ea2node(*param_2);
  puVar2 = (undefined1 *)pack_dq(auStack_28,auStack_1d,uVar1);
  if (puVar2 < auStack_1d) {
    *puVar2 = *(undefined1 *)(param_2 + 1);
    puVar2 = puVar2 + 1;
  }
  uVar1 = ea2node(param_1);
  uStack_38 = 0x53;
  netnode_supset(uVar1,0x1b,auStack_28,(longlong)puVar2 - (longlong)auStack_28);
  FUN_1015efaf0(uStack_18 ^ (ulonglong)auStack_58);
  return;
}

