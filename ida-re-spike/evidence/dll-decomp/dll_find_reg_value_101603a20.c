// requested: find_reg_value
// resolved: find_reg_value @ 101603a20


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void find_reg_value(undefined8 *param_1,undefined8 param_2,uint param_3)

{
  longlong *plVar1;
  longlong *plVar2;
  int iVar3;
  uint uVar4;
  longlong lVar5;
  longlong *plVar6;
  uint uVar7;
  undefined1 auStack_1e8 [32];
  undefined4 uStack_1c8;
  undefined8 uStack_1c0;
  longlong alStack_1b8 [4];
  undefined1 auStack_198 [368];
  ulonglong uStack_28;
  
                    /* 0x1603a20  462  find_reg_value */
  uStack_28 = _DAT_101fb7140 ^ (ulonglong)auStack_1e8;
  func_0x000100048a90(auStack_198);
  iVar3 = decode_insn(auStack_198,param_2);
  if (((iVar3 < 1) || (lVar5 = FUN_10004bce0(0x53,param_1,auStack_198,param_3), lVar5 != 0)) ||
     (lVar5 = *(longlong *)(lRam0000000101fddb40 + 0x120), lVar5 == 0)) goto code_r0x000101603b83;
  iVar3 = *(int *)(*(longlong *)(*(longlong *)(lVar5 + 8) + 0x20) + 0x18);
  uVar7 = 0x10000;
  if (iVar3 == 1) {
    uVar4 = 0;
code_r0x000101603af1:
    if ((-1 < (int)param_3) && (param_3 < 0x10000)) {
      uVar7 = param_3 & 0xffff | uVar4;
    }
  }
  else {
    if (iVar3 == 2) {
      uVar4 = 0x20000000;
      goto code_r0x000101603af1;
    }
    if (iVar3 == 4) {
      uVar4 = 0x40000000;
      goto code_r0x000101603af1;
    }
    if (iVar3 == 8) {
      uVar4 = 0x60000000;
      goto code_r0x000101603af1;
    }
  }
  uStack_1c0 = 0;
  uStack_1c8 = 0;
  plVar6 = (longlong *)FUN_1015ff740(lVar5,alStack_1b8,param_2,uVar7);
  if (((char)plVar6[3] == '\n') || ((char)plVar6[3] == '\v')) {
    if (plVar6[1] == 1) {
code_r0x000101603b5e:
      *param_1 = *(undefined8 *)*plVar6;
    }
    else {
      plVar2 = (longlong *)*plVar6;
      lVar5 = *plVar2;
      plVar1 = plVar2 + plVar6[1] * 3;
      do {
        plVar2 = plVar2 + 3;
        if (plVar2 == plVar1) goto code_r0x000101603b5e;
      } while (*plVar2 == lVar5);
    }
  }
  if (alStack_1b8[0] != 0) {
    alStack_1b8[1] = 0;
    func_0x0001003afc60();
  }
code_r0x000101603b83:
  FUN_1015efaf0(uStack_28 ^ (ulonglong)auStack_1e8);
  return;
}

