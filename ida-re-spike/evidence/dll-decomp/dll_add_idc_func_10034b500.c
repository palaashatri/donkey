// requested: add_idc_func
// resolved: add_idc_func @ 10034b500


undefined8 add_idc_func(longlong *param_1)

{
  longlong *plVar1;
  uint uVar2;
  code *pcVar3;
  undefined1 auVar4 [16];
  int iVar5;
  longlong lVar6;
  undefined8 *puVar7;
  undefined8 uVar8;
  longlong lVar9;
  ulonglong *puVar10;
  undefined8 uVar11;
  undefined8 *puVar12;
  ulonglong uVar13;
  ulonglong uVar14;
  ulonglong uVar15;
  longlong lVar16;
  
                    /* 0x34b500  18  add_idc_func */
  uVar11 = uRam0000000101fe5a88;
  if (((*param_1 == 0) || (param_1[1] == 0)) || (param_1[2] == 0)) {
code_r0x00010034b771:
    uVar11 = 0;
  }
  else {
    qmutex_lock(uRam0000000101fe5a88);
    lVar6 = FUN_10034a670();
    puVar7 = puRam0000000101f6c2b8;
    uVar15 = uRam0000000101f6c2b0;
    lVar9 = *param_1;
    lVar16 = 0;
    if ((lVar9 != 0) && (uVar13 = 0, uRam0000000101f6c2b0 != 0)) {
      puVar12 = puRam0000000101f6c2b8;
      do {
        iVar5 = func_0x0001015f0e32(*puVar12,lVar9);
        if (iVar5 == 0) {
          if (puVar12 != (undefined8 *)0x0) {
            if (*(ulonglong *)(lVar6 + 0x30) <=
                (ulonglong)(((longlong)puVar12 - (longlong)puVar7) / 0x28))
            goto code_r0x00010034b60d;
            qmutex_unlock(uVar11);
            goto code_r0x00010034b771;
          }
          break;
        }
        uVar13 = uVar13 + 1;
        puVar12 = puVar12 + 5;
      } while (uVar13 < uVar15);
    }
    uRam0000000101f6c2b0 = uVar15 + 1;
    puVar7 = (undefined8 *)qcalloc(uRam0000000101f6c2b0,0x28);
    if (puVar7 == (undefined8 *)0x0) {
      FUN_1000743d0(&UNK_1019bfe10);
      pcVar3 = (code *)swi(3);
      uVar11 = (*pcVar3)();
      return uVar11;
    }
    func_0x0001015f0de4(puVar7,puRam0000000101f6c2b8,uVar15 * 0x28);
    if (puRam0000000101f6c2b8 != *(undefined8 **)(lVar6 + 0x28)) {
      func_0x0001003afc60();
    }
    puVar12 = puVar7 + uVar15 * 5;
    puRam0000000101f6c2b8 = puVar7;
    *puVar12 = 0;
    puVar12[2] = 0;
    puVar12[3] = 0;
code_r0x00010034b60d:
    lVar9 = puVar12[3];
    if (lVar9 != 0) {
      plVar1 = (longlong *)(lVar9 + -8);
      FUN_1015efbac(lVar9,0x20,*plVar1,FUN_100048ec0);
      func_0x0001015f0a20(plVar1,*plVar1 * 0x20 + 8);
    }
    func_0x0001003afc60(*puVar12);
    func_0x0001003afc60(puVar12[2]);
    *puVar12 = 0;
    puVar12[1] = 0;
    puVar12[2] = 0;
    puVar12[3] = 0;
    puVar12[4] = 0;
    uVar8 = qstrdup(*param_1);
    *puVar12 = uVar8;
    puVar12[1] = param_1[1];
    uVar8 = qstrdup(param_1[2]);
    puVar12[2] = uVar8;
    if (param_1[3] == 0) {
      if ((int)param_1[4] != 0) {
        if (under_debugger == '\0') {
          interr(0x5a6);
          pcVar3 = (code *)swi(3);
          uVar11 = (*pcVar3)();
          return uVar11;
        }
        pcVar3 = (code *)swi(3);
        uVar11 = (*pcVar3)();
        return uVar11;
      }
    }
    else {
      lVar9 = param_1[2];
      iVar5 = func_0x0001015f0e20(lVar9);
      lVar6 = (longlong)iVar5;
      if (0 < iVar5) {
        do {
          if (*(char *)(lVar6 + -1 + lVar9) != '\x04') break;
          iVar5 = iVar5 + -1;
          lVar6 = lVar6 + -1;
        } while (0 < lVar6);
      }
      uVar2 = *(uint *)(param_1 + 4);
      uVar15 = (ulonglong)uVar2;
      if (((int)uVar2 < 1) || (iVar5 < (int)uVar2)) {
        if (under_debugger == '\0') {
          interr(0x5a5);
          pcVar3 = (code *)swi(3);
          uVar11 = (*pcVar3)();
          return uVar11;
        }
        pcVar3 = (code *)swi(3);
        uVar11 = (*pcVar3)();
        return uVar11;
      }
      uVar14 = (ulonglong)(int)uVar2;
      auVar4._8_8_ = 0;
      auVar4._0_8_ = uVar14;
      uVar13 = SUB168(ZEXT816(0x20) * auVar4,0);
      if (SUB168(ZEXT816(0x20) * auVar4,8) != 0) {
        uVar13 = 0xffffffffffffffff;
      }
      lVar9 = uVar13 + 8;
      if (0xfffffffffffffff7 < uVar13) {
        lVar9 = -1;
      }
      puVar10 = (ulonglong *)func_0x0001015f03a0(lVar9);
      if (puVar10 == (ulonglong *)0x0) {
        puVar10 = (ulonglong *)0x0;
      }
      else {
        *puVar10 = uVar14;
        puVar10 = puVar10 + 1;
        FUN_1015efb3c(puVar10,0x20,uVar14,&UNK_100049190,FUN_100048ec0);
      }
      do {
        copy_idcv(lVar16 + (longlong)puVar10,param_1[3] + lVar16);
        lVar16 = lVar16 + 0x20;
        uVar15 = uVar15 - 1;
      } while (uVar15 != 0);
      puVar12[3] = puVar10;
      *(uint *)(puVar12 + 4) = uVar2;
    }
    *(undefined4 *)((longlong)puVar12 + 0x24) = *(undefined4 *)((longlong)param_1 + 0x24);
    qmutex_unlock(uVar11);
    uVar11 = 1;
  }
  return uVar11;
}

