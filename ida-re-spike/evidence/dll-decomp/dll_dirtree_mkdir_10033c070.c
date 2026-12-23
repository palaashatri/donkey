// requested: dirtree_mkdir
// resolved: dirtree_mkdir @ 10033c070


/* WARNING: Removing unreachable block (ram,0x00010033859b) */
/* WARNING: Removing unreachable block (ram,0x0001003386ae) */

byte dirtree_mkdir(longlong param_1,char *param_2)

{
  char cVar1;
  byte bVar2;
  int iVar3;
  longlong lVar4;
  ulonglong uVar5;
  ulonglong uVar6;
  longlong lVar7;
  undefined *puVar8;
  undefined8 *puVar9;
  longlong *plVar10;
  ulonglong uVar11;
  longlong lVar12;
  ulonglong uVar13;
  longlong lStackX_20;
  longlong lStack_78;
  ulonglong uStack_70;
  ulonglong uStack_68;
  ulonglong uStack_60;
  longlong lStack_58;
  undefined8 uStack_50;
  
  if ((param_2 == (char *)0x0) || (*param_2 == '\0')) {
    bVar2 = 5;
  }
  else {
    lStack_78 = 0;
    uStack_70 = 0;
    uStack_68 = 0;
    uStack_60 = 0;
    lStack_58 = 0;
    uStack_50 = 0;
    lVar4 = func_0x0001015f0e20(param_2);
    lVar12 = lVar4 + 1;
    uVar5 = 0;
    if (lVar12 != 0) {
      uVar5 = qvector_reserve(&uStack_60,0,lVar12,1);
      uStack_60 = uVar5;
    }
    lStack_58 = lVar12;
    func_0x0001015f0dc6(uVar5,param_2,lVar4);
    *(undefined1 *)(uStack_60 + lVar4) = 0;
    lVar12 = lStack_58 + -1;
    if (lStack_58 == 0) {
      lVar12 = 0;
    }
    uVar13 = lVar12 + uStack_60;
    uVar5 = uStack_60;
    while (uVar5 < uVar13) {
      uVar6 = func_0x0001015f0da8(uVar5,&UNK_101993e34);
      uVar11 = uVar13;
      if (uVar6 != 0) {
        uVar11 = uVar6;
      }
      lVar12 = uVar11 - uVar5;
      if (lVar12 != 0) {
        if (uStack_68 < uStack_70 + 1) {
          lStack_78 = qvector_reserve(&lStack_78,lStack_78,uStack_70 + 1,0x18);
        }
        plVar10 = (longlong *)(lStack_78 + uStack_70 * 0x18);
        *plVar10 = 0;
        plVar10[1] = 0;
        plVar10[2] = 0;
        uStack_70 = uStack_70 + 1;
        lVar4 = plVar10[1] + -1;
        if (plVar10[1] == 0) {
          lVar4 = 0;
        }
        uVar11 = lVar4 + 1 + lVar12;
        if ((ulonglong)plVar10[2] < uVar11) {
          lVar7 = qvector_reserve(plVar10,*plVar10,uVar11,1);
          *plVar10 = lVar7;
        }
        plVar10[1] = uVar11;
        *(undefined1 *)(*plVar10 + lVar4 + lVar12) = 0;
        func_0x0001015f0dc6(*plVar10 + lVar4,uVar5,lVar12);
      }
      uVar5 = uVar6 + 1;
      if (uVar6 == 0) {
        uVar5 = uVar13;
      }
    }
    lVar12 = lStack_58 + -1;
    if (lStack_58 == 0) {
      lVar12 = 0;
    }
    if (lVar12 != 0) {
      strncmp(lVar12 + -1 + uStack_60,&UNK_101993e34,1);
    }
    if (uStack_60 != 0) {
      lStack_58 = 0;
      func_0x0001003afc60(uStack_60);
    }
    if (uStack_70 == 0) {
      bVar2 = 1;
      uVar5 = uStack_70;
    }
    else {
      lVar12 = func_0x0001015f0dd2(param_2,0);
      cVar1 = *(char *)(lVar12 + -1);
      lVar12 = 0;
      if (*param_2 != '/') {
        lVar12 = *(longlong *)(param_1 + 0x60);
      }
      bVar2 = 1;
      uVar13 = 0;
      uVar5 = uStack_70;
      lStackX_20 = lVar12;
      if (uStack_70 != 0) {
        lVar4 = 0;
        do {
          puVar9 = (undefined8 *)(lStack_78 + lVar4);
          lVar7 = puVar9[1];
          puVar8 = &UNK_10198c24b;
          if (lVar7 != 0) {
            puVar8 = (undefined *)*puVar9;
          }
          iVar3 = func_0x0001015f0e32(puVar8,&UNK_10198f588);
          if (iVar3 != 0) {
            puVar8 = &UNK_10198c24b;
            if (lVar7 != 0) {
              puVar8 = (undefined *)*puVar9;
            }
            iVar3 = func_0x0001015f0e32(puVar8,&UNK_1019980a8);
            if (iVar3 == 0) {
              lStackX_20 = *(longlong *)(lVar12 * 0xc0 + 0xb0 + *(longlong *)(param_1 + 0x30));
              lVar12 = lStackX_20;
            }
            else {
              if ((cVar1 == '/') || (uVar13 + 1 < uVar5)) {
                FUN_10002e830(puVar9,0x2f);
              }
              puVar8 = &UNK_10198c24b;
              if (puVar9[1] != 0) {
                puVar8 = (undefined *)*puVar9;
              }
              bVar2 = FUN_100338060(param_1,lVar12,puVar8,&lStackX_20);
              uVar5 = uStack_70;
              lVar12 = lStackX_20;
              if (1 < bVar2) break;
            }
          }
          uVar13 = uVar13 + 1;
          lVar4 = lVar4 + 0x18;
        } while (uVar13 < uVar5);
      }
    }
    if (lStack_78 != 0) {
      if (uVar5 != 0) {
        lVar12 = 0;
        do {
          plVar10 = (longlong *)(lStack_78 + lVar12);
          if (*plVar10 != 0) {
            plVar10[1] = 0;
            func_0x0001003afc60();
            *plVar10 = 0;
            plVar10[2] = 0;
          }
          lVar12 = lVar12 + 0x18;
          uVar5 = uVar5 - 1;
        } while (uVar5 != 0);
      }
      uStack_70 = 0;
      func_0x0001003afc60(lStack_78);
    }
  }
  return bVar2;
}

