// requested: gen_use_arg_tinfos
// resolved: gen_use_arg_tinfos @ 100270d90


void gen_use_arg_tinfos(longlong param_1,undefined8 param_2,undefined8 *param_3,longlong param_4)

{
  undefined8 *puVar1;
  int iVar2;
  undefined8 uVar3;
  int *piVar4;
  int iVar5;
  undefined8 *puStack_48;
  longlong lStack_40;
  undefined8 *puStack_38;
  longlong lStack_30;
  undefined8 uStack_28;
  undefined8 uStack_20;
  longlong lStack_18;
  int iStack_10;
  
                    /* 0x270d90  520  gen_use_arg_tinfos */
  if (((param_1 != 0) && (param_3 != (undefined8 *)0x0)) && (param_4 != 0)) {
    puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x650);
    puStack_48 = puVar1;
    lStack_40 = param_1;
    puStack_38 = param_3;
    lStack_30 = param_4;
    uVar3 = get_func(param_2);
    uStack_28 = uVar3;
    uStack_20 = uVar3;
    func_0x0001002242a0(uVar3);
    iStack_10 = 0;
    iVar5 = 0;
    if (param_3[1] != 0) {
      piVar4 = (int *)*param_3;
      do {
        iVar2 = iStack_10 + 1;
        if (*piVar4 == 1) {
          iVar2 = iStack_10;
        }
        iStack_10 = iVar2;
        iVar5 = iVar5 + 1;
        piVar4 = piVar4 + 0x14;
      } while ((ulonglong)(longlong)iVar5 < (ulonglong)param_3[1]);
    }
    iVar5 = FUN_1002664e0(*puVar1,param_2);
    lStack_18 = get_spd(uVar3,param_2);
    lStack_18 = lStack_18 + iVar5;
    FUN_10026f830(&puStack_48,param_2);
    func_0x0001002242a0(uStack_20,0);
  }
  return;
}

