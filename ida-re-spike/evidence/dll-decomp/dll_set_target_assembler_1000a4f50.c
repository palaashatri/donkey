// requested: set_target_assembler
// resolved: set_target_assembler @ 1000a4f50


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

ulonglong set_target_assembler(int param_1)

{
  longlong lVar1;
  longlong lVar2;
  undefined8 uVar3;
  undefined8 uVar4;
  undefined8 uVar5;
  undefined8 *puVar6;
  code *pcVar7;
  undefined4 uVar8;
  undefined4 uVar9;
  undefined4 uVar10;
  undefined8 *puVar11;
  undefined8 *puVar12;
  byte bVar13;
  undefined1 uVar14;
  int iVar15;
  ulonglong uVar16;
  undefined8 uVar17;
  undefined8 *puVar18;
  longlong *plVar19;
  undefined8 *puVar20;
  longlong lVar21;
  ulonglong uVar22;
  
                    /* 0xa4f50  1692  set_target_assembler */
  puVar6 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  uVar22 = 0;
  plVar19 = *(longlong **)(puVar6[2] + 0x28);
  do {
    if (*plVar19 == 0) {
      return puVar6[2] & 0xffffffffffffff00;
    }
    uVar22 = uVar22 + 1;
    plVar19 = plVar19 + 1;
  } while (uVar22 <= (ulonglong)(longlong)param_1);
  lVar21 = 3;
  FUN_10004bce0(3,param_1);
  FUN_1001dea50(*puVar6,8,(char)param_1);
  lVar1 = *(longlong *)(puVar6[4] + 0x30);
  lVar2 = *(longlong *)(puVar6[2] + 0x28);
  bVar13 = FUN_1001da070(*puVar6,8);
  uVar3 = *(undefined8 *)(*(longlong *)(lVar2 + (ulonglong)bVar13 * 8) + 0x30);
  uVar4 = *(undefined8 *)(puVar6[4] + 0x150);
  lVar2 = *(longlong *)(puVar6[2] + 0x28);
  bVar13 = FUN_1001da070(*puVar6,8);
  uVar5 = *(undefined8 *)(*(longlong *)(lVar2 + (ulonglong)bVar13 * 8) + 0x150);
  if (lVar1 != 0) {
    iVar15 = func_0x0001015f0e32(lVar1,uVar3);
    if (iVar15 != 0) {
      FUN_100056c60(&UNK_101995158);
      uVar22 = FUN_1001da070(*puVar6,0x13);
      uVar16 = FUN_1001da070(*puVar6,0x14);
      if (uVar22 < uVar16) {
        do {
          show_auto(uVar22,0);
          FUN_1000a0a20(*puVar6,uVar22,1000,lVar1,uVar3,uVar4,uVar5);
          FUN_1000a0a20(*puVar6,uVar22,2000,lVar1,uVar3,uVar4,uVar5);
          uVar17 = FUN_1001da070(*puVar6,0x14);
          uVar22 = FUN_100073da0(puVar6,uVar22,uVar17,&UNK_1000a1330,0);
          uVar16 = FUN_1001da070(*puVar6);
        } while (uVar22 < uVar16);
      }
      (*_callui)(0x18,10,0,&callui);
    }
  }
  lVar1 = *(longlong *)(puVar6[2] + 0x28);
  bVar13 = FUN_1001da070(*puVar6,8);
  puVar11 = *(undefined8 **)(lVar1 + (ulonglong)bVar13 * 8);
  puVar12 = (undefined8 *)puVar6[4];
  do {
    puVar20 = puVar12;
    puVar18 = puVar11;
    uVar3 = puVar18[1];
    *puVar20 = *puVar18;
    puVar20[1] = uVar3;
    uVar3 = puVar18[3];
    puVar20[2] = puVar18[2];
    puVar20[3] = uVar3;
    uVar3 = puVar18[5];
    puVar20[4] = puVar18[4];
    puVar20[5] = uVar3;
    uVar3 = puVar18[7];
    puVar20[6] = puVar18[6];
    puVar20[7] = uVar3;
    uVar3 = puVar18[9];
    puVar20[8] = puVar18[8];
    puVar20[9] = uVar3;
    uVar3 = puVar18[0xb];
    puVar20[10] = puVar18[10];
    puVar20[0xb] = uVar3;
    uVar3 = puVar18[0xd];
    puVar20[0xc] = puVar18[0xc];
    puVar20[0xd] = uVar3;
    uVar8 = *(undefined4 *)((longlong)puVar18 + 0x74);
    uVar9 = *(undefined4 *)(puVar18 + 0xf);
    uVar10 = *(undefined4 *)((longlong)puVar18 + 0x7c);
    *(undefined4 *)(puVar20 + 0xe) = *(undefined4 *)(puVar18 + 0xe);
    *(undefined4 *)((longlong)puVar20 + 0x74) = uVar8;
    *(undefined4 *)(puVar20 + 0xf) = uVar9;
    *(undefined4 *)((longlong)puVar20 + 0x7c) = uVar10;
    lVar21 = lVar21 + -1;
    puVar11 = puVar18 + 0x10;
    puVar12 = puVar20 + 0x10;
  } while (lVar21 != 0);
  uVar8 = *(undefined4 *)((longlong)puVar18 + 0x84);
  uVar9 = *(undefined4 *)(puVar18 + 0x11);
  uVar10 = *(undefined4 *)((longlong)puVar18 + 0x8c);
  *(undefined4 *)(puVar20 + 0x10) = *(undefined4 *)(puVar18 + 0x10);
  *(undefined4 *)((longlong)puVar20 + 0x84) = uVar8;
  *(undefined4 *)(puVar20 + 0x11) = uVar9;
  *(undefined4 *)((longlong)puVar20 + 0x8c) = uVar10;
  puVar20[0x12] = puVar18[0x12];
  if ((*(byte *)(puVar6[4] + 0x148) & 0x40) == 0) {
    *(undefined8 *)(puVar6[4] + 400) = 0;
  }
  else {
    lVar1 = *(longlong *)(puVar6[2] + 0x28);
    bVar13 = FUN_1001da070(*puVar6,8);
    *(undefined8 *)(puVar6[4] + 400) =
         *(undefined8 *)(*(longlong *)(lVar1 + (ulonglong)bVar13 * 8) + 400);
  }
  if ((*(byte *)(puVar6[4] + 0x148) & 0x80) == 0) {
    *(undefined8 *)(puVar6[4] + 0x198) = 0;
  }
  else {
    lVar1 = *(longlong *)(puVar6[2] + 0x28);
    bVar13 = FUN_1001da070(*puVar6,8);
    *(undefined8 *)(puVar6[4] + 0x198) =
         *(undefined8 *)(*(longlong *)(lVar1 + (ulonglong)bVar13 * 8) + 0x198);
  }
  uVar14 = FUN_1001da070(*puVar6,8);
  FUN_10004bce0(0x5a,uVar14);
  lVar1 = puVar6[4];
  if (*(longlong *)(lVar1 + 8) == 0) {
    FUN_1000a0a00(&UNK_10198f664);
    pcVar7 = (code *)swi(3);
    uVar22 = (*pcVar7)();
    return uVar22;
  }
  if (*(longlong *)(lVar1 + 0x30) == 0) {
    FUN_1000a0a00(&UNK_101995180);
    pcVar7 = (code *)swi(3);
    uVar22 = (*pcVar7)();
    return uVar22;
  }
  if (*(longlong *)(lVar1 + 0x40) == 0) {
    FUN_1000a0a00(&UNK_101995188);
    pcVar7 = (code *)swi(3);
    uVar22 = (*pcVar7)();
    return uVar22;
  }
  if (*(longlong *)(lVar1 + 0x48) == 0) {
    FUN_1000a0a00(&UNK_101995198);
    pcVar7 = (code *)swi(3);
    uVar22 = (*pcVar7)();
    return uVar22;
  }
  if (*(longlong *)(lVar1 + 0x50) == 0) {
    FUN_1000a0a00(&UNK_1019951a0);
    pcVar7 = (code *)swi(3);
    uVar22 = (*pcVar7)();
    return uVar22;
  }
  return CONCAT71((int7)((ulonglong)lVar1 >> 8),1);
}

