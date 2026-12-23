// requested: find_reg_value_info
// resolved: find_reg_value_info @ 101603bb0


undefined8 find_reg_value_info(longlong param_1,undefined8 param_2,uint param_3,undefined4 param_4)

{
  int iVar1;
  uint uVar2;
  longlong lVar3;
  uint uVar4;
  longlong alStack_28 [4];
  
                    /* 0x1603bb0  463  find_reg_value_info */
  lVar3 = *(longlong *)(lRam0000000101fddb40 + 0x120);
  if (lVar3 == 0) {
    return 0;
  }
  iVar1 = *(int *)(*(longlong *)(*(longlong *)(lVar3 + 8) + 0x20) + 0x18);
  uVar4 = 0x10000;
  if (iVar1 == 1) {
    uVar2 = 0;
  }
  else if (iVar1 == 2) {
    uVar2 = 0x20000000;
  }
  else if (iVar1 == 4) {
    uVar2 = 0x40000000;
  }
  else {
    if (iVar1 != 8) goto code_r0x000101603c30;
    uVar2 = 0x60000000;
  }
  if ((-1 < (int)param_3) && (param_3 < 0x10000)) {
    uVar4 = param_3 & 0xffff | uVar2;
  }
code_r0x000101603c30:
  lVar3 = FUN_1015ff740(lVar3,alStack_28,param_2,uVar4,param_4,0);
  FUN_1000a6130(param_1,lVar3);
  *(undefined1 *)(param_1 + 0x18) = *(undefined1 *)(lVar3 + 0x18);
  if (alStack_28[0] != 0) {
    alStack_28[1] = 0;
    func_0x0001003afc60();
  }
  return 1;
}

