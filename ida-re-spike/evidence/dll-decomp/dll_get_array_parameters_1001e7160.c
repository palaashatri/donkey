// requested: get_array_parameters
// resolved: get_array_parameters @ 1001e7160


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void get_array_parameters(undefined4 *param_1,undefined8 param_2)

{
  undefined4 uVar1;
  undefined8 uVar2;
  longlong lVar3;
  undefined1 auStack_68 [32];
  undefined4 uStack_48;
  undefined1 *puStack_38;
  undefined1 *puStack_30;
  undefined1 auStack_28 [16];
  ulonglong uStack_18;
  
                    /* 0x1e7160  531  get_array_parameters */
  uStack_18 = _DAT_101fb7140 ^ (ulonglong)auStack_68;
  uVar2 = ea2node(param_2);
  uStack_48 = 0x53;
  lVar3 = netnode_supval(uVar2,5,auStack_28,0xf);
  if (lVar3 < 3) {
    FUN_1015efaf0(uStack_18 ^ (ulonglong)auStack_68);
    return;
  }
  if (param_1 != (undefined4 *)0x0) {
    puStack_38 = auStack_28;
    puStack_30 = auStack_28 + lVar3;
    uVar1 = unpack_dd(&puStack_38);
    *param_1 = uVar1;
    uVar1 = unpack_dd(&puStack_38,puStack_30);
    param_1[1] = uVar1;
    uVar1 = unpack_dd(&puStack_38,puStack_30);
    param_1[2] = uVar1;
  }
  FUN_1015efaf0(uStack_18 ^ (ulonglong)auStack_68);
  return;
}

