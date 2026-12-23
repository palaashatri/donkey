// requested: deref_ptr
// resolved: deref_ptr @ 100270b80


undefined8 deref_ptr(longlong *param_1,undefined8 *param_2,undefined8 *param_3)

{
  longlong lVar1;
  byte bVar2;
  byte bVar3;
  char cVar4;
  uint uVar5;
  uint uVar6;
  longlong lVar7;
  longlong lVar8;
  bool bVar9;
  undefined8 *apuStackX_10 [2];
  undefined4 uStackX_20;
  longlong lStack_48;
  undefined8 uStack_40;
  
                    /* 0x270b80  324  deref_ptr */
  uStackX_20 = 0;
  apuStackX_10[0] = param_2;
  bVar2 = get_tinfo_property(*param_2,2);
  if ((bVar2 & 0xf) != 10) {
    return 0;
  }
  uVar5 = getinf(0x3a);
  lVar8 = 0;
  lVar7 = 0;
  uVar6 = uVar5 & 3;
  if ((uVar5 & 3) == 0) {
    return 0;
  }
  if (uVar6 == 1) {
    bVar3 = getinf(0x3b);
    if (2 < bVar3) {
      lVar7 = func_0x00010007c960(*param_1);
      *param_1 = lVar7;
      return 1;
    }
    lVar8 = 2;
    lVar7 = 1;
  }
  else if (uVar6 == 2) {
    lVar8 = 4;
    lVar7 = 2;
  }
  else if (uVar6 == 3) {
    lVar8 = 6;
    lVar7 = 4;
  }
  bVar9 = false;
  if ((bVar2 & 0x30) == 0) {
    if ((uVar5 & 0xc) != 4) {
      if (((uVar5 & 0xc) - 8 & 0xfffffffb) == 0) {
        uStack_40 = 0;
        uStackX_20 = 1;
        uStack_40 = get_tinfo_property(*apuStackX_10[0],9);
        uVar6 = get_tinfo_property(uStack_40,2);
        bVar9 = (uVar6 & 0xf) == 0xc;
        clear_tinfo_t(&uStack_40);
        if (((byte)uVar5 & 0xc) == 8) {
          bVar9 = (uVar6 & 0xf) != 0xc;
        }
      }
      goto code_r0x000100270ce9;
    }
  }
  else if ((bVar2 & 0x30) != 0x20) {
    if ((bVar2 & 0x30) == 0x30) {
      return 0;
    }
    goto code_r0x000100270ce9;
  }
  bVar9 = true;
code_r0x000100270ce9:
  lStack_48 = 0;
  lVar1 = *param_1;
  cVar4 = func_0x00010007c540(&lStack_48,lVar1,lVar7);
  if (cVar4 == '\0') {
    return 0;
  }
  if (bVar9) {
    cVar4 = func_0x00010007c540(apuStackX_10,lVar7 + lVar1,lVar8 - lVar7);
    lVar7 = lStack_48;
    if (cVar4 == '\0') {
      return 0;
    }
    lVar8 = sel2para(apuStackX_10[0]);
    lStack_48 = lVar8 * 0x10 + lVar7;
  }
  *param_1 = lStack_48;
  if (param_3 != (undefined8 *)0x0) {
    *param_3 = 0xffffffffffffffff;
  }
  return 1;
}

