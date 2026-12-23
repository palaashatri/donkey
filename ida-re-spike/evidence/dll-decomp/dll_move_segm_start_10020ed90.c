// requested: move_segm_start
// resolved: move_segm_start @ 10020ed90


undefined8 move_segm_start(undefined8 param_1,ulonglong param_2,int param_3)

{
  ulonglong uVar1;
  undefined8 *puVar2;
  char cVar3;
  int iVar4;
  ulonglong *puVar5;
  ulonglong uVar6;
  ulonglong *puVar7;
  longlong lVar8;
  undefined8 uVar9;
  longlong lVar10;
  undefined *puVar11;
  uint uVar12;
  ulonglong uVar13;
  int iVar14;
  ulonglong in_stack_ffffffffffffff98;
  undefined *puStack_58;
  longlong lStack_50;
  undefined8 uStack_48;
  
                    /* 0x20ed90  1133  move_segm_start */
  puVar2 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  puVar5 = (ulonglong *)FUN_10013ab00(puVar2 + 0xa7);
  if (puVar5 == (ulonglong *)0x0) {
    return 0;
  }
  uVar1 = *puVar5;
  if (uVar1 == param_2) {
    return 1;
  }
  iVar14 = *(int *)(puVar2[3] + 0x18) * 2;
  uVar6 = get_segm_base(puVar5);
  if (param_2 < uVar6) {
    puStack_58 = (undefined *)0x0;
    lStack_50 = 0;
    uStack_48 = 0;
    FUN_100081510(puVar2,&puStack_58,puVar5,0);
    puVar11 = &UNK_10198c24b;
    if (lStack_50 != 0) {
      puVar11 = puStack_58;
    }
    FUN_100052510(0x4fd,puVar11,iVar14,*puVar5,iVar14,param_2);
    if (puStack_58 == (undefined *)0x0) {
      return 0;
    }
    lStack_50 = 0;
    func_0x0001003afc60();
    return 0;
  }
  puVar7 = (ulonglong *)FUN_10013b2c0(puVar2 + 0xa7,uVar1);
  if (puVar7 == (ulonglong *)0x0) {
code_r0x00010020d755:
    uVar9 = FUN_10020e320(puVar2,param_1,param_2,0);
    return uVar9;
  }
  if (param_2 < *puVar7) {
    lVar8 = FUN_10013b2c0(puVar2 + 0xa7);
    if ((lVar8 != 0) && (param_2 < *(ulonglong *)(lVar8 + 8))) {
      FUN_100052510(0x4ff,iVar14,uVar1,iVar14,param_2);
      return 0;
    }
  }
  else if ((puVar7[1] <= param_2) && (param_2 < *puVar5)) goto code_r0x00010020d755;
  if (param_3 == -2) {
code_r0x00010020d863:
    iVar14 = 1;
  }
  else {
    if (*(char *)((longlong)puVar5 + 0x2b) == *(char *)((longlong)puVar7 + 0x2b)) {
      lVar8 = get_segm_para();
      lVar10 = get_segm_para(puVar5);
      if (lVar10 == lVar8) goto code_r0x00010020d863;
    }
    iVar14 = 0;
    cVar3 = FUN_10020d1d0(puVar2,uVar1,param_2);
    if (cVar3 != '\0') {
      if (param_3 == -1) {
        return 0;
      }
      do {
        if (param_3 == 0) {
          uVar6 = uVar1;
          uVar13 = param_2;
          if (param_2 < uVar1) {
            uVar6 = param_2;
            uVar13 = uVar1;
          }
          iVar4 = FUN_100049950(1,&UNK_1019acc30,uVar6,uVar13);
          if (iVar4 < 1) {
            return 0;
          }
        }
        else if (param_3 != 1) {
          return 0;
        }
        uVar6 = param_2;
        uVar13 = uVar1;
        if (param_2 < uVar1) {
          uVar6 = uVar1;
          uVar13 = param_2;
        }
        in_stack_ffffffffffffff98 = in_stack_ffffffffffffff98 & 0xffffffffffffff00;
        FUN_10020ce00(puVar2,uVar13,uVar6,0,in_stack_ffffffffffffff98);
        FUN_10021c6e0(puVar2,uVar13,uVar6);
        if ((*(byte *)(puVar2[2] + 8) & 1) != 0) {
          FUN_100108e40(*puVar2,uVar13,uVar6);
        }
        cVar3 = FUN_10020d1d0(puVar2,uVar1,param_2);
      } while (cVar3 != '\0');
    }
  }
  uVar6 = get_merge_state();
  uVar12 = iVar14 * 2 | 0x10;
  if ((uVar6 & 2) == 0) {
    uVar12 = iVar14 * 2;
  }
  uVar6 = *puVar7;
  if (param_2 < uVar1) {
    cVar3 = FUN_10020dd30(puVar2,uVar6);
    if (cVar3 != '\0') {
      cVar3 = FUN_10020e320(puVar2,param_1,param_2,uVar12);
      if (cVar3 != '\0') {
        return 1;
      }
      FUN_10020dd30(puVar2,param_2 - 1,uVar1,uVar12);
    }
  }
  else {
    cVar3 = FUN_10020e320(puVar2,param_1,param_2,uVar12);
    if (cVar3 != '\0') {
      cVar3 = FUN_10020dd30(puVar2,uVar6,param_2,uVar12);
      if (cVar3 != '\0') {
        return 1;
      }
      FUN_10020e320(puVar2,param_2,uVar1,uVar12);
    }
  }
  return 0;
}

