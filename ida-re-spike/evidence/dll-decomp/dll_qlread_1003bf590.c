// requested: qlread
// resolved: qlread @ 1003bf590


longlong qlread(int *param_1,undefined8 param_2,longlong param_3)

{
  ulonglong uVar1;
  code *pcVar2;
  int iVar3;
  undefined4 *puVar4;
  longlong lVar5;
  longlong lVar6;
  ulonglong uVar7;
  byte *pbVar8;
  undefined4 uVar9;
  uint uVar10;
  ulonglong uVar11;
  int iVar12;
  uint uVar13;
  int iVar14;
  
                    /* 0x3bf590  1389  qlread */
  if (param_1 == (int *)0x0) {
    return -1;
  }
  if (*param_1 < 2) {
    lVar6 = *(longlong *)(param_1 + 2);
    if (param_3 < 0) {
      if (under_debugger == '\0') {
        interr(0x4c9);
        pcVar2 = (code *)swi(3);
        lVar6 = (*pcVar2)();
        return lVar6;
      }
      pcVar2 = (code *)swi(3);
      lVar6 = (*pcVar2)();
      return lVar6;
    }
    if (lVar6 == 0) {
      func_0x0001003b4090(1);
      puVar4 = (undefined4 *)_errno();
      *puVar4 = 9;
      func_0x0001003b4090(1);
      return -1;
    }
    lVar5 = 0;
    if ((param_3 != 0) && (lVar5 = fread(param_2,1,param_3,lVar6), lVar5 != param_3)) {
      iVar3 = feof(lVar6);
      uVar9 = 1;
      if (iVar3 != 0) {
        uVar9 = 3;
      }
      func_0x0001003b4090(uVar9);
    }
    return lVar5;
  }
  if (param_3 < 0) {
    if (under_debugger == '\0') {
      interr(0x4c9);
      pcVar2 = (code *)swi(3);
      lVar6 = (*pcVar2)();
      return lVar6;
    }
    pcVar2 = (code *)swi(3);
    lVar6 = (*pcVar2)();
    return lVar6;
  }
  uVar7 = *(ulonglong *)(param_1 + 6);
  if (((longlong)uVar7 < 0) || (lVar6 = uVar7 + param_3, lVar6 < (longlong)uVar7)) {
code_r0x0001003bef28:
    param_3 = 0;
  }
  else {
    uVar1 = *(ulonglong *)(param_1 + 0xc);
    if (uVar1 == 0) {
      param_3 = (**(code **)**(undefined8 **)(param_1 + 2))
                          (*(undefined8 **)(param_1 + 2),uVar7,param_2,param_3);
      if (param_3 < 0) {
        return param_3;
      }
    }
    else {
      lVar5 = *(longlong *)(param_1 + 4);
      if (lVar5 < lVar6) {
        if (lVar5 <= (longlong)uVar7) goto code_r0x0001003bef28;
        param_3 = lVar5 - uVar7;
        lVar6 = lVar5;
      }
      uVar11 = 0xffffffff;
      uVar7 = uVar7 / uVar1;
      iVar3 = (int)(((uVar1 - 1) + lVar6) / uVar1);
      uVar13 = (uint)uVar7;
      while ((int)uVar13 <= iVar3) {
        iVar12 = (int)uVar7;
        uVar13 = (uint)uVar11;
        if ((iVar12 == iVar3) ||
           ((*(byte *)(((ulonglong)(longlong)iVar12 >> 3) + *(longlong *)(param_1 + 8)) &
            (byte)(1 << ((byte)uVar7 & 7))) != 0)) {
          if (uVar13 != 0xffffffff) {
            lVar6 = (longlong)(int)uVar13 * *(longlong *)(param_1 + 0xc);
            uVar7 = *(longlong *)(param_1 + 0xc) * (longlong)iVar12;
            iVar14 = (int)*(ulonglong *)(param_1 + 4);
            if (uVar7 <= *(ulonglong *)(param_1 + 4)) {
              iVar14 = (int)uVar7;
            }
            iVar14 = iVar14 - (int)lVar6;
            if ((iVar14 < 0) ||
               (lVar6 = (**(code **)**(undefined8 **)(param_1 + 2))
                                  (*(undefined8 **)(param_1 + 2),lVar6,
                                   *(longlong *)(param_1 + 10) + lVar6,(longlong)iVar14),
               lVar6 != iVar14)) {
              return -1;
            }
            while ((int)uVar13 < iVar12) {
              uVar10 = (uint)uVar11;
              pbVar8 = (byte *)(((ulonglong)(longlong)(int)uVar10 >> 3) + *(longlong *)(param_1 + 8)
                               );
              uVar13 = uVar10 + 1;
              uVar11 = (ulonglong)uVar13;
              *pbVar8 = *pbVar8 | (byte)(1 << (uVar10 & 7));
            }
            uVar11 = 0xffffffff;
          }
        }
        else if (uVar13 == 0xffffffff) {
          uVar11 = uVar7 & 0xffffffff;
        }
        uVar13 = iVar12 + 1;
        uVar7 = (ulonglong)uVar13;
      }
      func_0x0001015f0de4(param_2,*(longlong *)(param_1 + 10) + *(longlong *)(param_1 + 6),param_3);
    }
    *(longlong *)(param_1 + 6) = *(longlong *)(param_1 + 6) + param_3;
  }
  return param_3;
}

