// requested: fc_calc_block_type
// resolved: fc_calc_block_type @ 10024b730


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void fc_calc_block_type(longlong *param_1,ulonglong param_2)

{
  undefined8 uVar1;
  longlong lVar2;
  char cVar3;
  uint uVar4;
  int iVar5;
  longlong lVar6;
  ulonglong uVar7;
  ulonglong uVar8;
  longlong lVar9;
  bool bVar10;
  undefined1 auStack_358 [32];
  ulonglong uStack_338;
  undefined1 auStack_328 [16];
  undefined8 uStack_318;
  undefined1 auStack_1b8 [16];
  undefined8 uStack_1a8;
  ulonglong uStack_48;
  
                    /* 0x24b730  430  fc_calc_block_type */
  lVar2 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  uStack_48 = _DAT_101fb7140 ^ (ulonglong)auStack_358;
  lVar9 = param_2 * 0x40;
  uStack_338 = param_2;
  if ((ulonglong)(longlong)(int)param_1[0xc] <= param_2) {
    uVar1 = *(undefined8 *)(param_1[9] + lVar9);
    uVar4 = func_0x00010007c440(uVar1);
    if ((uVar4 >> 0x16 & 1) == 0) {
      FUN_10021a9c0(lVar2,uVar1);
    }
    goto DAT_1002482c3;
  }
  uVar7 = *(ulonglong *)(param_1[9] + 8 + lVar9);
  lVar6 = uVar7 - 1;
  uVar4 = FUN_10006d8f0(lVar2,lVar6,4);
  if ((uVar4 & 0x600) == 0x200) {
    lVar6 = FUN_100075170(lVar2,lVar6);
  }
  func_0x000100048a90(auStack_328);
  func_0x000100048a90(auStack_1b8);
  uStack_318 = 0xffffffffffffffff;
  uStack_1a8 = 0xffffffffffffffff;
  decode_insn(auStack_328,lVar6);
  uVar8 = 0xffffffffffffffff;
  bVar10 = (*(uint *)(*(longlong *)(lVar2 + 0x10) + 8) & 0x800000) != 0;
  if ((*(uint *)(*(longlong *)(lVar2 + 0x10) + 8) & 0x800000) != 0) {
    uVar8 = lVar6 - 1;
    uVar4 = FUN_10006d8f0(lVar2,uVar8,4);
    if ((uVar4 & 0x600) == 0x200) {
      uVar8 = FUN_100075170(lVar2,uVar8);
    }
    decode_insn(auStack_1b8,uVar8);
    if (uVar8 < *(ulonglong *)(lVar9 + param_1[9])) {
      bVar10 = false;
    }
  }
  iVar5 = (**(code **)(*param_1 + 0x58))(param_1,uStack_338 & 0xffffffff);
  if (iVar5 == 0) {
    uVar4 = func_0x00010007c440(lVar6);
    if (((uVar4 >> 0x16 & 1) != 0) ||
       ((bVar10 && (uVar4 = func_0x00010007c440(uVar8), (uVar4 >> 0x16 & 1) != 0))))
    goto DAT_1002482c3;
    uVar8 = 0x100000000;
    if (*(int *)(*(longlong *)(lVar2 + 0x18) + 0x18) == 8) {
      uVar8 = 0xffffffffffffffff;
    }
    if ((uVar7 < uVar8) && (uVar7 = FUN_10006d8f0(lVar2,uVar7,4), (uVar7 >> 0x10 & 1) != 0))
    goto DAT_1002482c3;
  }
  else {
    cVar3 = FUN_100091170(lVar2,auStack_328,1);
    if ((cVar3 != '\0') || ((bVar10 && (cVar3 = FUN_100091170(lVar2,auStack_1b8,1), cVar3 != '\0')))
       ) goto DAT_1002482c3;
  }
  cVar3 = FUN_100091170(lVar2,auStack_328,1);
  if ((cVar3 == '\0') &&
     ((((!bVar10 || (cVar3 = FUN_100091170(lVar2,auStack_1b8,1), cVar3 == '\0')) &&
       ((cVar3 = is_indirect_jump_insn(auStack_328), cVar3 == '\0' ||
        (cVar3 = is_call_insn(auStack_328), cVar3 != '\0')))) &&
      ((bVar10 && (cVar3 = is_indirect_jump_insn(auStack_1b8), cVar3 != '\0')))))) {
    is_call_insn(auStack_1b8);
  }
DAT_1002482c3:
  FUN_1015efaf0(uStack_48 ^ (ulonglong)auStack_358);
  return;
}

