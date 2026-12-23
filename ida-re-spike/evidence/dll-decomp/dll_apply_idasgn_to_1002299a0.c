// requested: apply_idasgn_to
// resolved: apply_idasgn_to @ 1002299a0


undefined8 apply_idasgn_to(longlong param_1,undefined8 param_2,undefined1 param_3)

{
  longlong lVar1;
  longlong *plVar2;
  char cVar3;
  int iVar4;
  uint uVar5;
  longlong lVar6;
  undefined8 uVar7;
  undefined *puVar8;
  undefined *puVar9;
  longlong lVar10;
  int iVar11;
  undefined *puStack_48;
  longlong lStack_40;
  undefined8 uStack_38;
  
                    /* 0x2299a0  56  apply_idasgn_to */
  plVar2 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  lVar1 = *(longlong *)(*plVar2 + 0x6d0);
  lVar6 = 0;
  iVar11 = -1;
  if (param_1 == 0) {
code_r0x0001002251fa:
    uVar7 = 1;
  }
  else {
    puVar8 = &UNK_10198c24b;
    if (*(longlong *)(lVar1 + 0x38) != 0) {
      puVar8 = *(undefined **)(lVar1 + 0x30);
    }
    iVar4 = func_0x0001015f0e32(puVar8,param_1,param_2,param_3);
    if (iVar4 == 0) {
      lVar6 = *(longlong *)(lVar1 + 0x20);
      iVar11 = 0;
code_r0x000100225103:
      if (lVar6 == 0) goto code_r0x00010022510c;
    }
    else {
      puVar8 = &UNK_10198c24b;
      if (*(longlong *)(lVar1 + 0x50) != 0) {
        puVar8 = *(undefined **)(lVar1 + 0x48);
      }
      iVar4 = func_0x0001015f0e32(puVar8,param_1);
      if (iVar4 == 0) {
        lVar6 = *(longlong *)(lVar1 + 0x28);
        iVar11 = 1;
        goto code_r0x000100225103;
      }
code_r0x00010022510c:
      puStack_48 = (undefined *)0x0;
      lStack_40 = 0;
      uStack_38 = 0;
      cVar3 = FUN_100227ce0(&puStack_48,param_1);
      puVar8 = puStack_48;
      if (cVar3 == '\0') {
        FUN_10004c210(&UNK_1019add58,param_1);
      }
      else {
        puVar9 = &UNK_10198c24b;
        if (lStack_40 != 0) {
          puVar9 = puStack_48;
        }
        lVar6 = FUN_10039f390(puVar9);
        if (lVar6 != 0) {
          FUN_100309200(puVar9);
          *(code **)(lVar6 + 0x58) = FUN_100309460;
          if (iVar11 == -1) {
            uVar5 = (uint)(*(longlong *)(lVar1 + 0x20) != 0);
          }
          else {
            uVar5 = 1 - iVar11;
          }
          lVar10 = (longlong)(int)uVar5;
          free_idasgn(*(undefined8 *)(lVar1 + 0x20 + lVar10 * 8));
          *(longlong *)(lVar1 + 0x20 + lVar10 * 8) = lVar6;
          lVar1 = lVar1 + (lVar10 + 2) * 0x18;
          lVar10 = func_0x0001015f0e20(param_1);
          if (lVar10 == 0) {
            *(undefined8 *)(lVar1 + 8) = 0;
          }
          else {
            FUN_10002b4d0(lVar1,param_1,lVar10);
          }
        }
      }
      if (puVar8 != (undefined *)0x0) {
        func_0x0001003afc60(puVar8);
      }
      if (lVar6 == 0) goto code_r0x0001002251fa;
    }
    uVar7 = FUN_100226020(plVar2,lVar6,param_2,param_3);
  }
  return uVar7;
}

