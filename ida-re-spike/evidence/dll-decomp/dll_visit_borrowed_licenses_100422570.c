// requested: visit_borrowed_licenses
// resolved: visit_borrowed_licenses @ 100422570


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int visit_borrowed_licenses(undefined8 *param_1)

{
  char cVar1;
  int iVar2;
  longlong lVar3;
  longlong *plVar4;
  longlong lVar5;
  longlong lVar6;
  longlong *plVar7;
  longlong *plStack_58;
  longlong lStack_50;
  undefined8 uStack_48;
  longlong lStack_40;
  undefined8 uStack_38;
  undefined8 uStack_30;
  
                    /* 0x422570  1874  visit_borrowed_licenses */
  plStack_58 = (longlong *)0x0;
  lStack_50 = 0;
  uStack_48 = 0;
  lStack_40 = 0;
  uStack_38 = 0;
  uStack_30 = 0;
  cVar1 = reg_bin_op(&UNK_1019cda20,0,&lStack_40,0,0,2);
  if (cVar1 == '\0') {
    if (lStack_40 != 0) {
      uStack_38 = 0;
      func_0x0001003afc60();
    }
    iVar2 = 0;
  }
  else {
    cVar1 = FUN_100420c10(&plStack_58,&lStack_40);
    if ((cVar1 == '\0') && ((_debug & 0x200) != 0)) {
      FUN_10004bc80(&UNK_1019cda28);
    }
    if (lStack_40 != 0) {
      uStack_38 = 0;
      func_0x0001003afc60();
    }
    if (cVar1 == '\0') {
      iVar2 = 0;
    }
    else {
      plVar7 = plStack_58 + lStack_50 * 0x23;
      for (plVar4 = plStack_58; plVar4 != plVar7; plVar4 = plVar4 + 0x23) {
        lVar6 = *plVar4;
        lVar5 = plVar4[1] * 0x70 + lVar6;
        for (; lVar6 != lVar5; lVar6 = lVar6 + 0x70) {
          iVar2 = (**(code **)*param_1)(param_1,lVar6,plVar4 + 3);
          if (iVar2 != 0) goto code_r0x0001004226a2;
        }
      }
      iVar2 = 0;
    }
  }
code_r0x0001004226a2:
  if (plStack_58 != (longlong *)0x0) {
    if (lStack_50 != 0) {
      lVar5 = 0;
      lVar6 = lStack_50;
      do {
        lVar3 = (longlong)plStack_58 + lVar5;
        if (*(longlong *)(lVar3 + 0x100) != 0) {
          *(undefined8 *)(lVar3 + 0x108) = 0;
          func_0x0001003afc60();
          *(undefined8 *)(lVar3 + 0x100) = 0;
          *(undefined8 *)(lVar3 + 0x110) = 0;
        }
        FUN_10041e790(lVar3);
        lVar5 = lVar5 + 0x118;
        lVar6 = lVar6 + -1;
      } while (lVar6 != 0);
    }
    lStack_50 = 0;
    func_0x0001003afc60(plStack_58);
  }
  return iVar2;
}

