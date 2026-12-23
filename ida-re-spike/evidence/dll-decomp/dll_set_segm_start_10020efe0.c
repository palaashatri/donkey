// requested: set_segm_start
// resolved: set_segm_start @ 10020efe0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined8 set_segm_start(undefined8 param_1,undefined *param_2,uint param_3)

{
  ushort uVar1;
  undefined8 *puVar2;
  code *pcVar3;
  char cVar4;
  undefined4 uVar5;
  uint uVar6;
  int iVar7;
  ulonglong *puVar8;
  undefined8 uVar9;
  undefined *puVar10;
  undefined8 *puVar11;
  longlong lVar12;
  undefined *puVar13;
  uint uVar14;
  undefined *puVar15;
  undefined4 uVar17;
  undefined8 uVar16;
  ulonglong *in_stack_ffffffffffffffa8;
  undefined *puStack_40;
  undefined *puStack_38;
  undefined8 uStack_30;
  
                    /* 0x20efe0  1681  set_segm_start */
  puVar2 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  puVar11 = puVar2 + 0xa7;
  puVar8 = (ulonglong *)FUN_10013ab00(puVar11);
  if (puVar8 == (ulonglong *)0x0) {
    return 0;
  }
  puVar13 = (undefined *)*puVar8;
  if (puVar13 == param_2) {
    return 1;
  }
  if ((undefined *)puVar8[1] <= param_2) {
    uVar9 = FUN_10020cb90(puVar2,param_1,param_3);
    return uVar9;
  }
  puVar10 = (undefined *)get_segm_base(puVar8);
  if (param_2 < puVar10) {
    puStack_40 = (undefined *)0x0;
    puStack_38 = (undefined *)0x0;
    uStack_30 = 0;
    FUN_100081510(puVar2,&puStack_40,puVar8,0);
    iVar7 = *(int *)(puVar2[3] + 0x18) * 2;
    puVar13 = &UNK_10198c24b;
    if (puStack_38 != (undefined *)0x0) {
      puVar13 = puStack_40;
    }
    FUN_100052510(0x4fd,puVar13,iVar7,*puVar8,iVar7,param_2);
    if (puStack_40 == (undefined *)0x0) {
      return 0;
    }
    puStack_38 = (undefined *)0x0;
    qfree();
    return 0;
  }
  uVar5 = FUN_10013ae20(puVar11,param_1);
  cVar4 = func_0x00010013b1d0(puVar11,uVar5,param_2);
  if (cVar4 == '\0') {
    puVar13 = &UNK_1019acd90;
code_r0x00010020e433:
    FUN_10004c210(puVar13,param_1,param_2);
    return 0;
  }
  uVar1 = *(ushort *)((longlong)puVar8 + 0x2c);
  uVar6 = param_3 >> 4 & 4;
  if (param_2 < puVar13) {
    uVar9 = 0xffffffff;
    if (uVar6 != 0) {
      uVar9 = 1;
    }
    puStack_40 = param_2;
    puStack_38 = puVar13;
    iVar7 = FUN_10006aca0(puVar2,&puStack_40,uVar9,puVar8);
    if (iVar7 != 0) {
      puVar13 = &UNK_1019acdc0;
      goto code_r0x00010020e433;
    }
  }
  FUN_10006c370(0x15,puVar8,param_2,param_3);
  uVar14 = param_3 & 2;
  if (uVar14 == 0) {
    while (cVar4 = FUN_10020d1d0(puVar2,puVar13,param_2), cVar4 != '\0') {
      if ((param_3 & 4) == 0) {
        puVar10 = puVar13;
        puVar15 = param_2;
        if (param_2 < puVar13) {
          puVar10 = param_2;
          puVar15 = puVar13;
        }
        iVar7 = FUN_100049950(1,&UNK_1019acc30,puVar10,puVar15);
        if (iVar7 < 1) {
          return 0;
        }
      }
      puVar10 = param_2;
      puVar15 = puVar13;
      if (param_2 < puVar13) {
        puVar10 = puVar13;
        puVar15 = param_2;
      }
      in_stack_ffffffffffffffa8 =
           (ulonglong *)((ulonglong)in_stack_ffffffffffffffa8 & 0xffffffffffffff00);
      FUN_10020ce00(puVar2,puVar15,puVar10,0,in_stack_ffffffffffffffa8);
      FUN_10021c6e0(puVar2,puVar15,puVar10);
      if ((*(byte *)(puVar2[2] + 8) & 1) != 0) {
        FUN_100108e40(*puVar2,puVar15,puVar10);
      }
    }
  }
  if ((param_3 & 0x20) == 0) {
    FUN_100212aa0(puVar13,param_2,1000);
    FUN_100212aa0(puVar13,param_2,2000);
    FUN_100212d70(puVar2,puVar13,1000);
    FUN_100212d70(puVar2,puVar13,2000);
  }
  FUN_10020cd80(puVar2,param_2);
  if (param_2 < puVar13) {
    cVar4 = FUN_10020d930(puVar2,param_2,puVar13,~(uint)(uVar1 >> 2) & 2 | uVar6,puVar8);
    in_stack_ffffffffffffffa8 = puVar8;
    if (cVar4 == '\0') {
      return 0;
    }
  }
  else if (uVar14 == 0) {
    in_stack_ffffffffffffffa8 =
         (ulonglong *)((ulonglong)in_stack_ffffffffffffffa8 & 0xffffffffffffff00);
    FUN_10020d090(puVar2,puVar13,param_2,(byte)param_3 & 1,in_stack_ffffffffffffffa8);
  }
  uVar17 = (undefined4)((ulonglong)in_stack_ffffffffffffffa8 >> 0x20);
  puVar11 = (undefined8 *)FUN_10013ab00(puVar2 + 0xa7,puVar13);
  if (puVar11 != (undefined8 *)0x0) {
    uVar9 = ea2node(*puVar11);
    uVar16 = CONCAT44(uVar17,0x41);
    lVar12 = netnode_supval(uVar9,10,&puStack_40,8,uVar16);
    puVar10 = puStack_40;
    uVar17 = (undefined4)((ulonglong)uVar16 >> 0x20);
    if ((0 < lVar12) && (puStack_40 != (undefined *)0x0)) {
      uVar9 = ea2node(*puVar11);
      func_0x000100364590(uVar9,10,0x41);
      puStack_40 = puVar10;
      uVar9 = ea2node(param_2);
      netnode_supset(uVar9,10,&puStack_40,8,CONCAT44(uVar17,0x41));
    }
  }
  FUN_10013b730(puVar2 + 0xa7,uVar5,param_2);
  FUN_10010b270(*puVar2,puVar13,param_2,uVar14 != 0);
  FUN_10020d280(puVar2,puVar13,param_2);
  lVar12 = FUN_10013aea0(puVar2 + 0xa7,uVar5);
  if (lVar12 == 0) {
    if (under_debugger == '\0') {
      interr(0x99);
      pcVar3 = (code *)swi(3);
      uVar9 = (*pcVar3)();
      return uVar9;
    }
    pcVar3 = (code *)swi(3);
    uVar9 = (*pcVar3)();
    return uVar9;
  }
  if ((*(byte *)(lVar12 + 0x2c) & 8) == 0) {
    iVar7 = getinf(4);
    setinf(4,iVar7 + 1);
  }
  FUN_100082940(*puVar2,lVar12,puVar13);
  if (((param_3 & 8) != 0) || (cVar4 = FUN_10020ca80(puVar2,lVar12), cVar4 != '\0')) {
    FUN_10006c370(0x16,lVar12,puVar13);
    (*_callui)(1);
    return 1;
  }
  if (under_debugger == '\0') {
    interr(0x4e4);
    pcVar3 = (code *)swi(3);
    uVar9 = (*pcVar3)();
    return uVar9;
  }
  pcVar3 = (code *)swi(3);
  uVar9 = (*pcVar3)();
  return uVar9;
}

