// requested: plan_to_apply_idasgn
// resolved: plan_to_apply_idasgn @ 100229dc0


int plan_to_apply_idasgn(longlong param_1)

{
  undefined8 *puVar1;
  undefined8 uVar2;
  undefined8 *puVar3;
  char cVar4;
  int iVar5;
  longlong lVar6;
  char *pcVar7;
  undefined *puVar8;
  undefined *puVar9;
  char *pcVar10;
  char *pcVar11;
  longlong lVar12;
  ulonglong uVar13;
  int iVar14;
  longlong lStackX_10;
  undefined4 uVar15;
  undefined8 in_stack_ffffffffffffff48;
  char *pcStack_a8;
  longlong lStack_a0;
  undefined8 uStack_98;
  longlong lStack_90;
  ulonglong uStack_88;
  undefined8 uStack_80;
  undefined *puStack_78;
  longlong lStack_70;
  undefined8 uStack_68;
  undefined *puStack_58;
  longlong lStack_50;
  longlong lStack_48;
  undefined8 uStack_40;
  undefined8 uStack_38;
  
  uVar15 = (undefined4)((ulonglong)in_stack_ffffffffffffff48 >> 0x20);
                    /* 0x229dc0  1296  plan_to_apply_idasgn */
  puVar3 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  pcStack_a8 = (char *)0x0;
  lStack_a0 = 0;
  uStack_98 = 0;
  lStack_48 = 0;
  uStack_40 = 0;
  uStack_38 = 0;
  if ((param_1 == 0) || (cVar4 = FUN_100227ce0(&lStack_48), cVar4 == '\0')) {
    FUN_10004c210(&UNK_1019add58,param_1);
    iVar14 = 0;
  }
  else {
    puVar1 = puVar3 + 0x119;
    lVar6 = func_0x0001003638f0(puVar1,*puVar3,&pcStack_a8,0xffffffffffffffff,CONCAT44(uVar15,0x53))
    ;
    pcVar10 = pcStack_a8;
    if (0 < lVar6) {
      lVar6 = func_0x0001015f0e20(param_1);
      for (pcVar7 = (char *)stristr(pcVar10,param_1); pcVar7 != (char *)0x0;
          pcVar7 = (char *)stristr(pcVar7 + 1,param_1)) {
        if ((pcVar7 == pcVar10) || (pcVar7[-1] == '/')) {
          pcVar11 = pcVar7 + lVar6;
          cVar4 = *pcVar11;
          if ((cVar4 == '\0') || (cVar4 == '/')) {
            if (pcVar7 == pcVar10) {
              if (cVar4 == '/') {
                pcVar11 = pcVar11 + 1;
              }
            }
            else {
              pcVar7 = pcVar7 + -1;
            }
            lVar6 = func_0x0001015f0e20(pcVar11);
            func_0x0001015f0dc6(pcVar7,pcVar11,lVar6 + 1);
            if (*pcVar10 == '\0') {
              func_0x000100363930(puVar1,*puVar3,0xffffffffffffffff,0x53);
            }
            else {
              func_0x0001003639d0();
            }
            break;
          }
        }
      }
    }
    puStack_78 = (undefined *)0x0;
    lStack_70 = 0;
    uStack_68 = 0;
    cVar4 = FUN_100227ce0(&puStack_78,param_1);
    puVar9 = puStack_78;
    if (cVar4 != '\0') {
      puVar8 = &UNK_10198c24b;
      if (lStack_70 != 0) {
        puVar8 = puStack_78;
      }
      lVar6 = FUN_10039f310(puVar8);
      if (lVar6 != 0) {
        pcVar10 = *(char **)(lVar6 + 0x38);
        lVar12 = *(longlong *)(lVar6 + 0x40);
        uVar2 = *(undefined8 *)(lVar6 + 0x48);
        *(char **)(lVar6 + 0x38) = pcStack_a8;
        *(longlong *)(lVar6 + 0x40) = lStack_a0;
        *(undefined8 *)(lVar6 + 0x48) = uStack_98;
        pcStack_a8 = pcVar10;
        lStack_a0 = lVar12;
        uStack_98 = uVar2;
        free_idasgn(lVar6);
      }
    }
    if (puVar9 != (undefined *)0x0) {
      func_0x0001003afc60(puVar9);
    }
    pcVar10 = "";
    if (lStack_a0 != 0) {
      pcVar10 = pcStack_a8;
    }
    FUN_10004bc80(&UNK_1019ae568,pcVar10);
    iVar5 = func_0x000100363820(puVar1,*puVar3,0xfffffffffffffffe,0x41);
    iVar14 = iVar5 + 1;
    lVar12 = (longlong)iVar5;
    func_0x0001003639d0(puVar1,*puVar3,lVar12,param_1,0,0x53);
    lVar6 = (longlong)iVar14;
    lStackX_10 = lVar6;
    func_0x0001003639d0(puVar1,*puVar3,0xfffffffffffffffe,&lStackX_10,8,0x41);
    FUN_1000edaf0(puVar3,lVar12,lVar12 + 1,0x5a);
    FUN_1000edaf0(puVar3,lVar6,lVar6 + 1,0x5a);
    lStack_90 = 0;
    uStack_88 = 0;
    uStack_80 = 0;
    cVar4 = FUN_100227910(&lStack_90,&UNK_1019ae588,&UNK_101998ba8,0);
    if ((cVar4 != '\0') && (uVar13 = 0, uStack_88 != 0)) {
      lVar6 = 0;
      do {
        puVar9 = &UNK_10198c24b;
        if (*(longlong *)(lVar6 + 8 + lStack_90) != 0) {
          puVar9 = *(undefined **)(lVar6 + lStack_90);
        }
        FUN_100264d70(puVar9,param_1);
        uVar13 = uVar13 + 1;
        lVar6 = lVar6 + 0x18;
      } while (uVar13 < uStack_88);
    }
    puStack_58 = (undefined *)0x1;
    lStack_50 = 0;
    FUN_1003aea00(&puStack_78,&puStack_58,8);
    puStack_58 = puStack_78;
    lStack_50 = lStack_70;
    mark_builtin_widgets(&puStack_58,1);
    if (lStack_90 != 0) {
      lVar6 = lStack_90;
      if (uStack_88 != 0) {
        lVar12 = 0;
        uVar13 = uStack_88;
        do {
          if (*(longlong *)(lVar12 + lVar6) != 0) {
            *(undefined8 *)(lVar12 + 8 + lVar6) = 0;
            func_0x0001003afc60();
            *(undefined8 *)(lVar12 + lVar6) = 0;
            *(undefined8 *)(lVar12 + 0x10 + lVar6) = 0;
            lVar6 = lStack_90;
          }
          lVar12 = lVar12 + 0x18;
          uVar13 = uVar13 - 1;
        } while (uVar13 != 0);
      }
      uStack_88 = 0;
      func_0x0001003afc60(lVar6);
      lStack_90 = 0;
      uStack_80 = 0;
    }
  }
  if (lStack_48 != 0) {
    func_0x0001003afc60();
  }
  if (pcStack_a8 != (char *)0x0) {
    lStack_a0 = 0;
    func_0x0001003afc60();
  }
  return iVar14;
}

