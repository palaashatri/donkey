// requested: set_segm_end
// resolved: set_segm_end @ 10020efa0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined8 set_segm_end(undefined8 param_1,ulonglong param_2,uint param_3)

{
  undefined8 *puVar1;
  ushort uVar2;
  ulonglong uVar3;
  undefined8 *puVar4;
  code *pcVar5;
  char cVar6;
  undefined4 uVar7;
  uint uVar8;
  int iVar9;
  ulonglong *puVar10;
  undefined8 uVar11;
  longlong lVar12;
  undefined *puVar13;
  ulonglong uVar14;
  ulonglong uVar15;
  uint uVar16;
  ulonglong in_stack_ffffffffffffffa8;
  ulonglong uStack_40;
  ulonglong uStack_38;
  
                    /* 0x20efa0  1679  set_segm_end */
  puVar4 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  puVar1 = puVar4 + 0xa7;
  puVar10 = (ulonglong *)FUN_10013ab00(puVar1);
  if (puVar10 == (ulonglong *)0x0) {
    return 0;
  }
  uVar14 = 0x100000000;
  uVar3 = puVar10[1];
  if (*(int *)(puVar4[3] + 0x18) == 8) {
    uVar14 = 0xffffffffffffffff;
  }
  if (uVar14 < param_2) {
    param_2 = uVar14;
  }
  if (uVar3 == param_2) {
    return 1;
  }
  if (param_2 <= *puVar10) {
    uVar11 = FUN_10020cb90(puVar4,param_1,param_3);
    return uVar11;
  }
  uVar7 = FUN_10013ae20(puVar1,param_1);
  cVar6 = func_0x00010013b110(puVar1,uVar7,param_2);
  if (cVar6 == '\0') {
    puVar13 = &UNK_1019ace08;
code_r0x00010020dde0:
    FUN_10004c210(puVar13,param_1,param_2);
    return 0;
  }
  uVar2 = *(ushort *)((longlong)puVar10 + 0x2c);
  uVar8 = param_3 >> 4 & 4;
  if (uVar3 < param_2) {
    uVar11 = 0xffffffff;
    if (uVar8 != 0) {
      uVar11 = 1;
    }
    uStack_40 = uVar3;
    uStack_38 = param_2;
    iVar9 = FUN_10006aca0(puVar4,&uStack_40,uVar11,puVar10);
    if (iVar9 != 0) {
      puVar13 = &UNK_1019ace30;
      goto code_r0x00010020dde0;
    }
  }
  FUN_10006c370(0x17,puVar10,param_2,param_3);
  uVar16 = param_3 & 2;
  if (uVar16 == 0) {
    while (cVar6 = FUN_10020d1d0(puVar4,uVar3,param_2), cVar6 != '\0') {
      if ((param_3 & 4) == 0) {
        uVar15 = param_2;
        uVar14 = uVar3;
        if (uVar3 <= param_2) {
          uVar15 = uVar3;
          uVar14 = param_2;
        }
        iVar9 = FUN_100049950(1,&UNK_1019acc30,uVar15,uVar14);
        if (iVar9 < 1) {
          return 0;
        }
      }
      in_stack_ffffffffffffffa8 = in_stack_ffffffffffffffa8 & 0xffffffffffffff00;
      uVar15 = uVar3;
      uVar14 = param_2;
      if (uVar3 <= param_2) {
        uVar15 = param_2;
        uVar14 = uVar3;
      }
      FUN_10020ce00(puVar4,uVar14,uVar15,0,in_stack_ffffffffffffffa8);
      FUN_10021c6e0(puVar4,uVar14,uVar15);
      if ((*(byte *)(puVar4[2] + 8) & 1) != 0) {
        FUN_100108e40(*puVar4,uVar14,uVar15);
      }
    }
  }
  uVar14 = 0x100000000;
  if (*(int *)(puVar4[3] + 0x18) == 8) {
    uVar14 = 0xffffffffffffffff;
  }
  if (param_2 < uVar14) {
    FUN_10020cd80(puVar4,param_2);
  }
  if (uVar3 < param_2) {
    cVar6 = FUN_10020d930(puVar4,uVar3,param_2,~(uint)(uVar2 >> 2) & 2 | uVar8,puVar10);
    if (cVar6 == '\0') {
      return 0;
    }
  }
  else if (uVar16 == 0) {
    FUN_10020d090(puVar4,param_2,uVar3,(byte)param_3 & 1,
                  in_stack_ffffffffffffffa8 & 0xffffffffffffff00);
  }
  FUN_10013b600(puVar4 + 0xa7,uVar7,param_2);
  FUN_10010b1e0(*puVar4,uVar3,param_2,uVar16 != 0);
  (*_callui)(1);
  lVar12 = FUN_10013aea0(puVar4 + 0xa7,uVar7);
  if (lVar12 == 0) {
    if (under_debugger == '\0') {
      interr(0x9a);
      pcVar5 = (code *)swi(3);
      uVar11 = (*pcVar5)();
      return uVar11;
    }
    pcVar5 = (code *)swi(3);
    uVar11 = (*pcVar5)();
    return uVar11;
  }
  if ((*(byte *)(lVar12 + 0x2c) & 8) == 0) {
    iVar9 = getinf(4);
    setinf(4,iVar9 + 1);
  }
  if (((param_3 & 8) != 0) || (cVar6 = FUN_10020ca80(puVar4,lVar12), cVar6 != '\0')) {
    FUN_10006c370(0x18,lVar12,uVar3);
    return 1;
  }
  if (under_debugger == '\0') {
    interr(0x4e5);
    pcVar5 = (code *)swi(3);
    uVar11 = (*pcVar5)();
    return uVar11;
  }
  pcVar5 = (code *)swi(3);
  uVar11 = (*pcVar5)();
  return uVar11;
}

