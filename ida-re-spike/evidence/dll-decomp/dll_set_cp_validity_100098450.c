// requested: set_cp_validity
// resolved: set_cp_validity @ 100098450


void set_cp_validity(undefined4 param_1,int param_2,int param_3,char param_4)

{
  ulonglong uVar1;
  undefined4 uVar2;
  undefined4 uVar3;
  undefined4 uVar4;
  undefined8 *puVar5;
  undefined8 *puVar6;
  undefined1 uVar7;
  undefined8 *puVar8;
  undefined8 uVar9;
  undefined8 *puVar10;
  longlong lVar11;
  undefined8 *puVar12;
  undefined8 *puVar13;
  undefined8 *puVar14;
  longlong lVar15;
  undefined8 *puVar16;
  longlong lStack_38;
  undefined *puStack_30;
  ulonglong uStack_28;
  
                    /* 0x98450  1611  set_cp_validity */
  if (param_3 == -1) {
    param_3 = param_2 + 1;
  }
  puStack_30 = &UNK_10009848a;
  puVar8 = (undefined8 *)FUN_1001d24a0(uRam0000000101fddb40,param_1);
  if ((ulonglong)puVar8[5] < puVar8[4] + 1) {
    puStack_30 = &UNK_1000984ad;
    uVar9 = qvector_reserve(puVar8 + 3,puVar8[3]);
    puVar8[3] = uVar9;
  }
  puVar13 = (undefined8 *)(puVar8[3] + puVar8[4] * 0x10c);
  *puVar13 = 0;
  puVar13[1] = 0;
  puVar13[2] = 0;
  puVar13[3] = 0;
  puVar13[4] = 0;
  puVar13[5] = 0;
  puVar13[6] = 0;
  puVar13[7] = 0;
  puVar13[8] = 0;
  puVar13[9] = 0;
  puVar13[10] = 0;
  puVar13[0xb] = 0;
  puVar13[0xc] = 0;
  puVar13[0xd] = 0;
  puVar13[0xe] = 0;
  puVar13[0xf] = 0;
  *(undefined4 *)(puVar13 + 0x10) = 0;
  *(undefined8 *)((longlong)puVar13 + 0x84) = 0;
  *(undefined8 *)((longlong)puVar13 + 0x8c) = 0;
  *(undefined8 *)((longlong)puVar13 + 0x94) = 0;
  *(undefined8 *)((longlong)puVar13 + 0x9c) = 0;
  *(undefined8 *)((longlong)puVar13 + 0xa4) = 0;
  *(undefined8 *)((longlong)puVar13 + 0xac) = 0;
  *(undefined8 *)((longlong)puVar13 + 0xb4) = 0;
  *(undefined8 *)((longlong)puVar13 + 0xbc) = 0;
  *(undefined8 *)((longlong)puVar13 + 0xc4) = 0;
  *(undefined8 *)((longlong)puVar13 + 0xcc) = 0;
  *(undefined8 *)((longlong)puVar13 + 0xd4) = 0;
  *(undefined8 *)((longlong)puVar13 + 0xdc) = 0;
  *(undefined8 *)((longlong)puVar13 + 0xe4) = 0;
  *(undefined8 *)((longlong)puVar13 + 0xec) = 0;
  *(undefined8 *)((longlong)puVar13 + 0xf4) = 0;
  *(undefined8 *)((longlong)puVar13 + 0xfc) = 0;
  *(undefined4 *)((longlong)puVar13 + 0x104) = 0;
  *(undefined2 *)(puVar13 + 0x21) = 0;
  puVar8[4] = puVar8[4] + 1;
  if (param_4 == '\0') {
    puStack_30 = &UNK_100098540;
    func_0x00010035dcc0(puVar13);
  }
  puStack_30 = &UNK_10009854a;
  func_0x00010035d940(puVar13,param_2);
  puStack_30 = &UNK_100098552;
  func_0x00010035dce0(puVar13);
  if (param_3 != -1) {
    param_2 = param_3 + -1;
  }
  puStack_30 = &UNK_100098564;
  func_0x00010035d940(puVar13,param_2);
  lStack_38 = 0;
  puStack_30 = (undefined *)0x0;
  uStack_28 = 0;
  uVar1 = puVar8[1];
  if (uVar1 != 0) {
    lStack_38 = qalloc_or_throw(uVar1 * 0x10c);
    uStack_28 = uVar1;
    func_0x0001015f0de4(lStack_38,*puVar8,uVar1 * 0x10c);
    puStack_30 = (undefined *)uVar1;
  }
  if (puVar8[4] != 0) {
    puVar14 = (undefined8 *)puVar8[3];
    lVar11 = puVar8[4] * 0x10c;
    puVar13 = (undefined8 *)(lVar11 + (longlong)puVar14);
    lVar15 = (longlong)puStack_30 * 0x10c;
    lVar11 = lVar11 / 0x10c;
    if (lVar11 != 0) {
      if (uStack_28 < (ulonglong)((longlong)puStack_30 + lVar11)) {
        lStack_38 = qvector_reserve(&lStack_38,lStack_38,(longlong)puStack_30 + lVar11,0x10c);
      }
      puVar16 = (undefined8 *)((lVar15 / 0x10c) * 0x10c + lStack_38);
      func_0x0001015f0dc6(lVar11 * 0x10c + (longlong)puVar16,puVar16,
                          ((((longlong)puStack_30 * 0x10c - (longlong)puVar16) + lStack_38) / 0x10c)
                          * 0x10c);
      for (; puVar14 != puVar13; puVar14 = (undefined8 *)((longlong)puVar14 + 0x10c)) {
        lVar15 = 2;
        puVar5 = puVar14;
        puVar6 = puVar16;
        do {
          puVar12 = puVar6;
          puVar10 = puVar5;
          uVar9 = puVar10[1];
          *puVar12 = *puVar10;
          puVar12[1] = uVar9;
          uVar9 = puVar10[3];
          puVar12[2] = puVar10[2];
          puVar12[3] = uVar9;
          uVar9 = puVar10[5];
          puVar12[4] = puVar10[4];
          puVar12[5] = uVar9;
          uVar9 = puVar10[7];
          puVar12[6] = puVar10[6];
          puVar12[7] = uVar9;
          uVar9 = puVar10[9];
          puVar12[8] = puVar10[8];
          puVar12[9] = uVar9;
          uVar9 = puVar10[0xb];
          puVar12[10] = puVar10[10];
          puVar12[0xb] = uVar9;
          uVar2 = *(undefined4 *)((longlong)puVar10 + 100);
          uVar3 = *(undefined4 *)(puVar10 + 0xd);
          uVar4 = *(undefined4 *)((longlong)puVar10 + 0x6c);
          *(undefined4 *)(puVar12 + 0xc) = *(undefined4 *)(puVar10 + 0xc);
          *(undefined4 *)((longlong)puVar12 + 100) = uVar2;
          *(undefined4 *)(puVar12 + 0xd) = uVar3;
          *(undefined4 *)((longlong)puVar12 + 0x6c) = uVar4;
          uVar9 = puVar10[0xf];
          puVar12[0xe] = puVar10[0xe];
          puVar12[0xf] = uVar9;
          lVar15 = lVar15 + -1;
          puVar5 = puVar10 + 0x10;
          puVar6 = puVar12 + 0x10;
        } while (lVar15 != 0);
        puVar12[0x10] = puVar10[0x10];
        *(undefined4 *)(puVar12 + 0x11) = *(undefined4 *)(puVar10 + 0x11);
        puVar16 = (undefined8 *)((longlong)puVar16 + 0x10c);
      }
      puStack_30 = (undefined *)((longlong)puStack_30 + lVar11);
    }
  }
  uVar7 = FUN_10035d190(&lStack_38,puVar8 + 6);
  *(undefined1 *)(puVar8 + 0xb) = uVar7;
  if (lStack_38 != 0) {
    puStack_30 = (undefined *)0x0;
    qfree();
  }
  return;
}

