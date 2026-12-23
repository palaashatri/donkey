// requested: hexplace_t__ea2str
// resolved: hexplace_t__ea2str @ 10011e070


undefined1 *
hexplace_t__ea2str(undefined1 *param_1,longlong param_2,longlong *param_3,longlong param_4)

{
  code *pcVar1;
  int iVar2;
  longlong lVar3;
  longlong lVar4;
  ulonglong uVar5;
  longlong lVar6;
  undefined1 *puVar7;
  ulonglong uVar8;
  undefined1 *puVar9;
  ulonglong uVar10;
  
                    /* 0x11e070  875  hexplace_t__ea2str */
  puVar7 = param_1 + param_2;
  lVar6 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  if (puVar7 <= param_1) {
    return (undefined1 *)0x0;
  }
  lVar4 = lVar6 + 0x538;
  lVar3 = FUN_10013ab00(lVar4,param_4);
  puVar9 = param_1;
  if ((lVar3 == 0) && (lVar3 = FUN_10013b240(lVar4,param_4), lVar3 == 0)) {
    iVar2 = (**(code **)(*param_3 + 0x90))(param_3);
  }
  else {
    lVar4 = get_segm_para(lVar3);
    if (lVar4 != 0) {
      uVar8 = lVar4 * 0x10;
      uVar10 = *(ulonglong *)(*(longlong *)(lVar6 + 0x18) + 0x10);
      uVar5 = uVar8;
      if (uVar8 == uVar10) {
        uVar5 = 0xffffffffffffffff;
      }
      uVar10 = uVar10 & uVar8;
      if (uVar5 == 0xffffffffffffffff) {
        uVar10 = uVar8;
      }
      lVar6 = b2a64(param_1,param_2,lVar4,2,0);
      puVar9 = param_1 + lVar6;
      if (puVar7 <= puVar9) {
        if (under_debugger == '\0') {
          interr(0x206);
          pcVar1 = (code *)swi(3);
          puVar7 = (undefined1 *)(*pcVar1)();
          return puVar7;
        }
        pcVar1 = (code *)swi(3);
        puVar7 = (undefined1 *)(*pcVar1)();
        return puVar7;
      }
      *puVar9 = 0x3a;
      puVar9 = puVar9 + 1;
      if (puVar7 <= puVar9) {
        puVar9 = puVar7 + -1;
        *puVar9 = 0;
      }
      param_4 = param_4 - uVar10;
    }
    iVar2 = 1 << (*(char *)(lVar3 + 0x2b) + 4U & 0x1f);
    iVar2 = (int)(iVar2 + (iVar2 >> 0x1f & 7U)) >> 3;
  }
  lVar6 = b2a64(puVar9,(longlong)puVar7 - (longlong)puVar9,param_4,iVar2,0);
  return puVar9 + (lVar6 - (longlong)param_1);
}

