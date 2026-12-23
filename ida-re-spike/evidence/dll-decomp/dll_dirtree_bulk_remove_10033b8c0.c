// requested: dirtree_bulk_remove
// resolved: dirtree_bulk_remove @ 10033b8c0


ulonglong dirtree_bulk_remove(longlong param_1,longlong *param_2,ulonglong *param_3)

{
  undefined4 *puVar1;
  undefined8 uVar2;
  ulonglong uVar3;
  ulonglong uVar4;
  longlong lVar5;
  undefined4 uVar6;
  undefined4 uVar7;
  ulonglong uVar8;
  ulonglong in_RAX;
  ulonglong *puVar9;
  undefined8 *puVar10;
  longlong lVar11;
  longlong lVar12;
  int iVar13;
  longlong lVar14;
  undefined4 uVar15;
  undefined4 uVar16;
  ulonglong uStack_78;
  ulonglong uStack_70;
  ulonglong uStack_68;
  ulonglong uStack_60;
  longlong lStack_58;
  undefined8 uStack_50;
  undefined8 uStack_48;
  undefined8 uStack_40;
  undefined1 uStack_38;
  undefined1 uStack_37;
  undefined2 uStack_36;
  int iStack_34;
  
  uStack_78 = 0;
  uStack_70 = 0;
  uStack_68 = 0;
  uStack_60 = 0;
  lStack_58 = 0;
  uStack_50 = 0;
  if (param_2[1] != 0) {
    in_RAX = qvector_reserve(&uStack_60,0,param_2[1],0x18);
    uStack_60 = in_RAX;
  }
  iVar13 = 0;
  if (param_2[1] != 0) {
    lVar11 = 0;
    do {
      uStack_48 = *(ulonglong *)(lVar11 + *param_2);
      lVar12 = lVar11 + *param_2;
      if ((uStack_48 == 0xffffffffffffffff) && (*(longlong *)(lVar12 + 8) == 0)) {
        uStack_40 = lRam0000000101f6ccd0;
        uStack_38 = uRam0000000101f6ccd8;
      }
      else {
        uVar15 = (undefined4)uRam0000000101f6ccf0;
        uVar16 = (undefined4)((ulonglong)uRam0000000101f6ccf0 >> 0x20);
        uStack_38 = uRam0000000101f6ccf8;
        if (uStack_48 < *(ulonglong *)(param_1 + 0x38)) {
          lVar14 = uStack_48 * 0xc0 + *(longlong *)(param_1 + 0x30);
          uVar8 = *(ulonglong *)(lVar12 + 8);
          if (uVar8 < *(ulonglong *)(lVar14 + 0x20)) {
            lVar5 = uVar8 * 9;
            lVar12 = *(longlong *)(lVar14 + 0x18);
            uVar2 = *(undefined8 *)(lVar5 + lVar12);
            uVar15 = (undefined4)uVar2;
            uVar16 = (undefined4)((ulonglong)uVar2 >> 0x20);
            uStack_38 = *(undefined1 *)(lVar5 + 8 + lVar12);
          }
        }
        uStack_40 = CONCAT44(uVar16,uVar15);
      }
      puVar9 = &uStack_60;
      if (uStack_40 == -1) {
        puVar9 = &uStack_78;
      }
      uStack_37 = 2;
      if (uStack_40 != -1) {
        uStack_37 = 0;
      }
      uVar8 = *puVar9;
      iStack_34 = iVar13;
      if (puVar9[2] < puVar9[1] + 1) {
        uVar8 = qvector_reserve(puVar9,uVar8,puVar9[1] + 1,0x18);
        *puVar9 = uVar8;
      }
      uVar3 = puVar9[1];
      puVar1 = (undefined4 *)(uVar8 + uVar3 * 0x18);
      *puVar1 = (undefined4)uStack_48;
      puVar1[1] = uStack_48._4_4_;
      puVar1[2] = (undefined4)uStack_40;
      puVar1[3] = uStack_40._4_4_;
      *(ulonglong *)(uVar8 + (uVar3 * 3 + 2) * 8) =
           CONCAT44(iStack_34,CONCAT22(uStack_36,CONCAT11(uStack_37,uStack_38)));
      puVar9[1] = puVar9[1] + 1;
      iVar13 = iVar13 + 1;
      lVar11 = lVar11 + 0x10;
      in_RAX = (ulonglong)iVar13;
    } while (in_RAX < (ulonglong)param_2[1]);
  }
  lVar11 = lStack_58 + -1;
  if (-1 < lVar11) {
    lVar12 = lVar11 * 0x18;
    do {
      puVar10 = (undefined8 *)(uStack_60 + lVar12);
      if (*(char *)((longlong)puVar10 + 0x11) == '\0') {
        in_RAX = FUN_1003396f0(param_1,*puVar10,puVar10 + 1);
        *(char *)((longlong)puVar10 + 0x11) = (char)in_RAX;
        if ((char)in_RAX != '\0') {
          uVar15 = *(undefined4 *)puVar10;
          uVar16 = *(undefined4 *)((longlong)puVar10 + 4);
          uVar6 = *(undefined4 *)(puVar10 + 1);
          uVar7 = *(undefined4 *)((longlong)puVar10 + 0xc);
          uVar2 = puVar10[2];
          if (uStack_68 < uStack_70 + 1) {
            uStack_78 = qvector_reserve(&uStack_78,uStack_78,uStack_70 + 1,0x18);
          }
          in_RAX = uStack_70 * 3;
          puVar1 = (undefined4 *)(uStack_78 + uStack_70 * 0x18);
          *puVar1 = uVar15;
          puVar1[1] = uVar16;
          puVar1[2] = uVar6;
          puVar1[3] = uVar7;
          *(undefined8 *)(uStack_78 + 0x10 + uStack_70 * 0x18) = uVar2;
          uStack_70 = uStack_70 + 1;
        }
      }
      lVar12 = lVar12 + -0x18;
      lVar11 = lVar11 + -1;
    } while (-1 < lVar11);
  }
  if (param_3 != (ulonglong *)0x0) {
    uVar8 = *param_3;
    uVar3 = param_3[1];
    uVar4 = param_3[2];
    *param_3 = uStack_78;
    param_3[1] = uStack_70;
    param_3[2] = uStack_68;
    in_RAX = uStack_68;
    uStack_78 = uVar8;
    uStack_70 = uVar3;
    uStack_68 = uVar4;
  }
  if (uStack_60 != 0) {
    lStack_58 = 0;
    in_RAX = func_0x0001003afc60();
    uStack_60 = 0;
    uStack_50 = 0;
  }
  if (uStack_78 != 0) {
    uStack_70 = 0;
    in_RAX = func_0x0001003afc60();
  }
  return in_RAX & 0xffffffffffffff00;
}

