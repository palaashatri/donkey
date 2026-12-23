// requested: find_sp_value
// resolved: find_sp_value @ 101603c90


undefined4 find_sp_value(undefined8 *param_1,undefined8 param_2,uint param_3)

{
  longlong *plVar1;
  int iVar2;
  longlong *plVar3;
  longlong lVar4;
  uint uVar5;
  longlong *plVar6;
  undefined4 uVar7;
  uint uVar8;
  longlong alStack_28 [4];
  
                    /* 0x1603c90  466  find_sp_value */
  plVar6 = *(longlong **)(lRam0000000101fddb40 + 0x120);
  if (plVar6 == (longlong *)0x0) {
    return 0xffffffff;
  }
  if ((param_3 == 0xffffffff) &&
     (param_3 = (**(code **)(*plVar6 + 0x28))(plVar6), param_3 == 0xffffffff)) {
    return 0;
  }
  iVar2 = *(int *)(*(longlong *)(plVar6[1] + 0x20) + 0x18);
  uVar8 = 0x10000;
  if (iVar2 == 1) {
    uVar5 = 0;
code_r0x000101603d24:
    if ((-1 < (int)param_3) && (param_3 < 0x10000)) {
      uVar8 = param_3 & 0xffff | uVar5;
    }
  }
  else {
    if (iVar2 == 2) {
      uVar5 = 0x20000000;
      goto code_r0x000101603d24;
    }
    if (iVar2 == 4) {
      uVar5 = 0x40000000;
      goto code_r0x000101603d24;
    }
    if (iVar2 == 8) {
      uVar5 = 0x60000000;
      goto code_r0x000101603d24;
    }
  }
  plVar6 = (longlong *)FUN_1015ff740(plVar6,alStack_28,param_2,uVar8,0xffffffff,0);
  if (((char)plVar6[3] == '\f') || ((char)plVar6[3] == '\r')) {
    if (plVar6[1] == 1) {
code_r0x000101603d90:
      *param_1 = *(undefined8 *)*plVar6;
      uVar7 = 1;
      goto code_r0x000101603d9e;
    }
    plVar3 = (longlong *)*plVar6;
    lVar4 = *plVar3;
    plVar1 = plVar3 + plVar6[1] * 3;
    do {
      plVar3 = plVar3 + 3;
      if (plVar3 == plVar1) goto code_r0x000101603d90;
    } while (*plVar3 == lVar4);
  }
  uVar7 = 0;
code_r0x000101603d9e:
  if (alStack_28[0] != 0) {
    alStack_28[1] = 0;
    func_0x0001003afc60();
  }
  return uVar7;
}

