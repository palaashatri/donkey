// requested: gen_use_arg_tinfos
// resolved: gen_use_arg_tinfos @ 100265270


void gen_use_arg_tinfos(longlong param_1,undefined4 param_2,undefined8 *param_3,longlong param_4)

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
  int iStack_18;
  int iStack_14;
  
                    /* 0x265270  519  gen_use_arg_tinfos */
  if (((param_1 != 0) && (param_3 != (undefined8 *)0x0)) && (param_4 != 0)) {
    puVar1 = *(undefined8 **)(lRam0000000101fc2c48 + 0x590);
    puStack_48 = puVar1;
    lStack_40 = param_1;
    puStack_38 = param_3;
    lStack_30 = param_4;
    uVar3 = get_func(param_2);
    uStack_28 = uVar3;
    uStack_20 = uVar3;
    func_0x0001002191d0(uVar3);
    iStack_14 = 0;
    iVar5 = 0;
    if (param_3[1] != 0) {
      piVar4 = (int *)*param_3;
      do {
        iVar2 = iStack_14 + 1;
        if (*piVar4 == 1) {
          iVar2 = iStack_14;
        }
        iStack_14 = iVar2;
        iVar5 = iVar5 + 1;
        piVar4 = piVar4 + 0x14;
      } while ((ulonglong)(longlong)iVar5 < (ulonglong)param_3[1]);
    }
    iVar5 = FUN_10025acf0(*puVar1,param_2);
    iStack_18 = get_spd(uVar3,param_2);
    iStack_18 = iVar5 + iStack_18;
    FUN_100263cb0(&puStack_48,param_2);
    func_0x0001002191d0(uStack_20,0);
  }
  return;
}

