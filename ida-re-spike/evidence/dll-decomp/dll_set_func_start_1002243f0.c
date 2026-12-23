// requested: set_func_start
// resolved: set_func_start @ 1002243f0


undefined8 set_func_start(ulonglong param_1,ulonglong param_2)

{
  ulonglong uVar1;
  longlong *plVar2;
  ulonglong uVar3;
  char cVar4;
  uint uVar5;
  undefined4 uVar6;
  ulonglong *puVar7;
  longlong *plVar8;
  longlong *plVar9;
  ulonglong *puVar10;
  ulonglong *puVar11;
  longlong lVar12;
  undefined8 uVar13;
  longlong lVar14;
  int iVar15;
  byte bVar16;
  ulonglong uVar17;
  ulonglong uVar18;
  byte bStackX_8;
  ulonglong *puVar19;
  ulonglong *puStack_50;
  undefined8 uStack_48;
  undefined8 uStack_40;
  
                    /* 0x2243f0  1635  set_func_start */
  plVar2 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  puVar7 = (ulonglong *)FUN_10013ab00(plVar2 + 0xb1);
  if (puVar7 == (ulonglong *)0x0) {
    return 3;
  }
  uVar5 = FUN_10006d8f0(plVar2,param_2,4);
  if ((((uint)puVar7[2] >> 0xf & 1) == 0) && ((uVar5 & 0x600) != 0x600)) {
    return 1;
  }
  if ((uVar5 & 0x600) == 0x200) {
    return 2;
  }
  plVar8 = (longlong *)FUN_10013ab00(plVar2 + 0xa7,param_1);
  plVar9 = (longlong *)FUN_10013ab00(plVar2 + 0xa7,param_2);
  if (plVar8 == (longlong *)0x0) {
    return 2;
  }
  if (plVar9 == (longlong *)0x0) {
    return 2;
  }
  if (*plVar8 != *plVar9) {
    return 2;
  }
  FUN_10013af10(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x588,puVar7);
  FUN_10006c370(0x22,puVar7,param_2);
  FUN_10013bc10(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x588,puVar7);
  uVar1 = *puVar7;
  uVar18 = param_2;
  if (((uint)puVar7[2] >> 0xf & 1) == 0) {
    bVar16 = 0;
    bStackX_8 = 0;
    puVar10 = puVar7;
  }
  else {
    bStackX_8 = 1;
    puVar10 = (ulonglong *)FUN_10021b5c0(plVar2,puVar7[3]);
    FUN_10021f490(plVar2,puVar7);
    puVar19 = puVar7;
    FUN_10013af10(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x588,puVar7);
    puVar11 = (ulonglong *)FUN_10021a110(plVar2,puVar10,param_2 - 1);
    if ((((puVar11 != (ulonglong *)0x0) && (puVar11[1] == param_2)) &&
        (cVar4 = FUN_100216aa0(param_2 - 1,puVar10), cVar4 != '\0')) &&
       (cVar4 = FUN_100216b80(plVar2,*puVar11,param_2), cVar4 != '\0')) {
      uVar18 = *puVar11;
      cVar4 = FUN_100214de0(plVar2,puVar10,puVar11,0,puVar19);
      if (cVar4 == '\0') {
        FUN_10013bc10(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x588,puVar7);
        return 2;
      }
    }
    FUN_10013bc10(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x588,puVar7);
    bVar16 = 1;
  }
  FUN_1002551a0(plVar2,puVar10);
  FUN_100257c00(plVar2,puVar10);
  FUN_1002b49d0(plVar2,puVar10);
  FUN_10021f660(plVar2,puVar10,1);
  uVar6 = FUN_10013ae20(plVar2 + 0xb1,param_1);
  cVar4 = FUN_10013b730(plVar2 + 0xb1,uVar6,uVar18);
  if (cVar4 == '\0') {
    return 2;
  }
  puVar10 = puVar7;
  if (bVar16 != 0) {
    lVar12 = *(longlong *)(lRam0000000101fddb40 + 0x668);
    FUN_10013af10(lVar12 + 0x588,puVar7);
    puStack_50 = puVar7;
    FUN_10021f490(lVar12,puVar7);
    uStack_48 = (ulonglong)uStack_48._4_4_ << 0x20;
    FUN_10013af10(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x588,puVar7);
    iVar15 = 0;
    uStack_48 = uStack_48 & 0xffffffff00000000;
    if ((((uint)puVar7[2] >> 0xf & 1) != 0) && (0 < (int)puVar7[4])) {
      while( true ) {
        lVar12 = FUN_10013ab00(plVar2 + 0xb1,*(undefined8 *)(puVar7[5] + (longlong)iVar15 * 8));
        if ((lVar12 != 0) && ((*(uint *)(lVar12 + 0x10) >> 0xf & 1) != 0)) {
          lVar12 = FUN_10013ab00(plVar2 + 0xb1,*(undefined8 *)(lVar12 + 0x18));
        }
        puVar10 = (ulonglong *)FUN_10021a110(plVar2,lVar12,param_1);
        if (puVar10 != (ulonglong *)0x0) {
          *puVar10 = uVar18;
          FUN_100222ef0(plVar2,lVar12,1);
        }
        iVar15 = iVar15 + 1;
        if ((int)puVar7[4] <= iVar15) break;
        uStack_48 = CONCAT44(uStack_48._4_4_,iVar15);
      }
      bVar16 = bStackX_8;
    }
    FUN_10013bc10(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x588,puVar7);
    FUN_100218ee0(plVar2,param_1);
    FUN_100222df0(plVar2,puVar7,1);
    puVar10 = (ulonglong *)FUN_10021b5c0(plVar2,puVar7[3]);
    if (param_2 < uVar1) {
      FUN_10021e1d0(param_2,uVar1);
      FUN_100254ba0(plVar2,puVar10,uVar1,param_2);
    }
    if (puVar7 != (ulonglong *)0x0) {
      FUN_10013bc10(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x588,puVar7);
    }
    if (bVar16 != 0) goto code_r0x000100221954;
  }
  puStack_50 = (ulonglong *)0x0;
  uStack_48 = 0;
  uStack_40 = 0;
  uVar5 = FUN_10006d8f0(plVar2,param_1,4);
  if ((uVar5 & 0xc000) != 0x8000) {
    get_ea_name(&puStack_50,param_1,0,0);
  }
  FUN_1002205b0(*(undefined8 *)(*plVar2 + 0x630),param_1,uVar18);
  FUN_100067210(*plVar2,param_1,0x10000000);
  FUN_100308700(plVar2,param_1);
  FUN_100094aa0(plVar2,param_1,&UNK_10198f3cf,0x100);
  uVar13 = FUN_10006ac40(plVar2,*puVar10);
  netnode_delblob(uVar13,0x1000,0x53);
  FUN_1002b4840(plVar2,param_1);
  FUN_100257ae0(plVar2,param_1);
  FUN_100218ee0(plVar2,param_1);
  uVar17 = puVar10[0xf];
  if (uVar17 != 0) {
    iVar15 = 0;
    if (0 < (int)puVar10[0xe]) {
      do {
        free_regarg(uVar17);
        iVar15 = iVar15 + 1;
        uVar17 = uVar17 + 0x18;
      } while (iVar15 < (int)puVar10[0xe]);
    }
    qfree(puVar10[0xf]);
    puVar10[0xf] = 0;
  }
  *(undefined4 *)(puVar10 + 0xe) = 0;
  FUN_100077190(*plVar2,uVar18,0x10000000);
  FUN_1000d79d0(plVar2,uVar1,uVar18);
  puVar10[3] = uVar18;
  if ((uVar5 & 0xc000) == 0x8000) {
    FUN_100094850(plVar2,0xffffffffffffffff,uVar18);
  }
  else {
    FUN_100094aa0(plVar2,uVar18,puStack_50,0);
  }
  iVar15 = 0;
  if (0 < (int)puVar10[0x10]) {
    lVar12 = 0;
    do {
      lVar14 = FUN_10013ab00(plVar2 + 0xb1,*(undefined8 *)(puVar10[0x11] + lVar12));
      if (lVar14 != 0) {
        *(ulonglong *)(lVar14 + 0x18) = *puVar10;
        FUN_10021f490(plVar2,lVar14);
        puVar7 = *(ulonglong **)(lVar14 + 0x28);
        puVar19 = puVar7 + *(int *)(lVar14 + 0x20);
        uVar17 = (longlong)*(int *)(lVar14 + 0x20);
        while (uVar3 = uVar17, 0 < (longlong)uVar3) {
          uVar17 = uVar3 >> 1;
          if (puVar7[uVar17] < param_1) {
            puVar7 = puVar7 + uVar17 + 1;
            uVar17 = uVar3 + (-1 - uVar17);
          }
        }
        if ((puVar7 != puVar19) && (*puVar7 == param_1)) {
          *puVar7 = *puVar10;
        }
      }
      iVar15 = iVar15 + 1;
      lVar12 = lVar12 + 0x10;
    } while (iVar15 < (int)puVar10[0x10]);
  }
  FUN_100222ef0(plVar2,puVar10,1);
  FUN_100250970(plVar2,puVar10,0);
  if (puStack_50 != (ulonglong *)0x0) {
    uStack_48 = 0;
    qfree();
  }
  bVar16 = bStackX_8;
code_r0x000100221954:
  if ((puVar10 != (ulonglong *)0x0) && ((puVar10[2] >> 10 & 1) != 0)) {
    puVar10[2] = puVar10[2] & 0xfffffffffffffbff;
    FUN_1002220a0(plVar2,puVar10,0);
    uVar5 = FUN_1001da070(*plVar2,10);
    if ((uVar5 >> 0xd & 1) != 0) {
      FUN_10021f970(plVar2,puVar10);
    }
  }
  FUN_100218050(plVar2,puVar10);
  FUN_1002514d0(plVar2,puVar10,uVar1,uVar18);
  cVar4 = FUN_1002b4dc0(plVar2,puVar10,1);
  if (cVar4 == '\0') {
    return 2;
  }
  FUN_100258070(plVar2,puVar10,1);
  FUN_100222130(plVar2,puVar10,bVar16 ^ 1);
  func_0x000100141080(*plVar2,uVar1);
  func_0x000100141080(*plVar2,uVar18);
  FUN_100111790(1,0,uVar1);
  FUN_100111790(1,1,uVar18);
  return 0;
}

