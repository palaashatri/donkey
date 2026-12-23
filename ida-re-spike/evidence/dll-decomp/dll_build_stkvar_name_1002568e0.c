// requested: build_stkvar_name
// resolved: build_stkvar_name @ 1002568e0


longlong build_stkvar_name(longlong param_1,longlong param_2,longlong param_3)

{
  char cVar1;
  int iVar2;
  longlong lVar3;
  longlong lVar4;
  ulonglong uVar5;
  ulonglong uVar6;
  longlong lVar7;
  ulonglong uVar8;
  undefined *puVar9;
  undefined *puVar10;
  uint uVar11;
  undefined8 uStackX_8;
  
                    /* 0x2568e0  118  build_stkvar_name */
  lVar4 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  lVar3 = *(longlong *)(lVar4 + 0x10);
  uVar11 = *(uint *)(lVar3 + 8) & 0x8000;
  cVar1 = FUN_100253a00(lVar3,param_2,param_3);
  if (cVar1 == '\0') {
    lVar3 = *(longlong *)(lVar4 + 0x10);
    lVar4 = 0;
    lVar7 = 0;
    if (param_2 != 0) {
      lVar4 = get_ph();
      lVar7 = FUN_10004bce0(0x3c,&uStackX_8,param_2);
      if (lVar7 < 1) {
        cVar1 = get_func_bitness(param_2);
        iVar2 = 1 << (cVar1 + 4U & 0x1f);
        iVar2 = (int)(iVar2 + (iVar2 >> 0x1f & 7U)) >> 3;
      }
      else {
        iVar2 = (int)uStackX_8;
      }
      if ((*(uint *)(lVar4 + 8) & 0x8000) == 0) {
        lVar4 = 0;
      }
      else {
        lVar4 = (ulonglong)*(ushort *)(param_2 + 0x28) + *(longlong *)(param_2 + 0x30) +
                (longlong)iVar2;
      }
      lVar7 = *(longlong *)(param_2 + 0x20) + lVar4;
    }
    lVar4 = param_3 - lVar4;
    if ((*(uint *)(lVar3 + 8) & 0x8000) == 0) {
      lVar4 = lVar7 - param_3;
    }
    puVar9 = &UNK_1019b0328;
    cVar1 = 'v';
  }
  else {
    lVar3 = 0;
    uVar8 = 0;
    if (param_2 != 0) {
      lVar3 = get_ph();
      lVar4 = FUN_10004bce0(0x3c,&uStackX_8,param_2);
      if (lVar4 < 1) {
        cVar1 = get_func_bitness(param_2);
        iVar2 = 1 << (cVar1 + 4U & 0x1f);
        iVar2 = (int)((iVar2 >> 0x1f & 7U) + iVar2) >> 3;
      }
      else {
        iVar2 = (int)uStackX_8;
      }
      uStackX_8 = 0;
      get_func_frame(&uStackX_8,param_2);
      uVar5 = func_0x0001000e1ea0(0,uStackX_8,0);
      uVar8 = (ulonglong)*(ushort *)(param_2 + 0x28) + *(longlong *)(param_2 + 0x20) +
              (longlong)iVar2;
      if (uVar8 < uVar5) {
        uVar5 = uVar5 - uVar8;
      }
      else {
        uVar5 = *(ulonglong *)(param_2 + 0x30);
      }
      if ((*(uint *)(lVar3 + 8) & 0x8000) != 0) {
        uVar8 = 0;
      }
      uVar6 = *(ulonglong *)(param_2 + 0x30);
      if (*(ulonglong *)(param_2 + 0x30) <= uVar5) {
        uVar6 = uVar5;
      }
      lVar3 = uVar6 + uVar8;
      clear_tinfo_t(&uStackX_8);
    }
    puVar9 = &UNK_1019b1da4;
    cVar1 = 'a';
    lVar4 = lVar3 - param_3;
    if (uVar11 == 0) {
      lVar4 = param_3 - uVar8;
    }
  }
  puVar10 = &UNK_10198f3cf;
  if (((lVar4 < 0) || ((uVar11 == 0 && (lVar4 == 0)))) && (cVar1 == 'v')) {
    puVar10 = &UNK_10199cde0;
    lVar4 = -lVar4;
  }
  FUN_10002cc20(param_1,&UNK_1019b1da8,puVar9,puVar10,lVar4);
  lVar3 = *(longlong *)(param_1 + 8) + -1;
  if (*(longlong *)(param_1 + 8) == 0) {
    lVar3 = 0;
  }
  return lVar3;
}

