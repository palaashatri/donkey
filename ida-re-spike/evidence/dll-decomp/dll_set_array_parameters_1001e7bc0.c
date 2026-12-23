// requested: set_array_parameters
// resolved: set_array_parameters @ 1001e7bc0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void set_array_parameters(undefined8 param_1,undefined4 *param_2)

{
  undefined8 uVar1;
  longlong lVar2;
  undefined1 auStack_58 [32];
  undefined4 uStack_38;
  undefined1 auStack_28 [15];
  undefined1 uStack_19;
  ulonglong uStack_18;
  
                    /* 0x1e7bc0  1604  set_array_parameters */
  if (param_2 != (undefined4 *)0x0) {
    uStack_18 = _DAT_101fb7140 ^ (ulonglong)auStack_58;
    uVar1 = pack_dd(auStack_28,&uStack_19,*param_2);
    uVar1 = pack_dd(uVar1,&uStack_19,param_2[1]);
    lVar2 = pack_dd(uVar1,&uStack_19,param_2[2]);
    uVar1 = ea2node(param_1);
    uStack_38 = 0x53;
    netnode_supset(uVar1,5,auStack_28,lVar2 - (longlong)auStack_28);
    FUN_1015efaf0(uStack_18 ^ (ulonglong)auStack_58);
  }
  return;
}

