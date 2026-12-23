// requested: store_til
// resolved: store_til @ 100285c80


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void store_til(longlong param_1,undefined *param_2,undefined8 param_3)

{
  char cVar1;
  undefined8 uVar2;
  longlong lVar3;
  char *pcVar4;
  ulonglong uVar5;
  code *pcVar6;
  byte bVar7;
  uint uVar8;
  ulonglong uVar9;
  undefined *puVar10;
  char *pcVar11;
  longlong lVar12;
  int iVar13;
  ulonglong uVar14;
  bool bVar15;
  undefined1 auStack_598 [32];
  byte bStack_578;
  byte abStack_577 [3];
  uint uStack_574;
  uint auStack_570 [2];
  char acStack_568 [1296];
  ulonglong uStack_58;
  
                    /* 0x285c80  1745  store_til */
  uStack_58 = _DAT_101fb7140 ^ (ulonglong)auStack_598;
  if (param_1 == 0) {
    param_1 = *(longlong *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 8);
  }
  puVar10 = &UNK_10198f588;
  if (param_2 != (undefined *)0x0) {
    puVar10 = param_2;
  }
  uVar2 = FUN_10027f1e0(acStack_568 + 0x400,0x104,puVar10,param_3);
  lVar3 = fopenWB(uVar2);
  if (lVar3 == 0) goto DAT_1002840e6;
  pcVar4 = acStack_568;
  uVar14 = 0;
  iVar13 = 0;
  if (0 < *(int *)(param_1 + 0x10)) {
    lVar12 = 0;
    do {
      if (lVar12 == 0) {
        if (acStack_568 + 0x400 <= pcVar4) {
          if (under_debugger == '\0') {
            interr(0x208);
            pcVar6 = (code *)swi(3);
            (*pcVar6)();
            return;
          }
          pcVar6 = (code *)swi(3);
          (*pcVar6)();
          return;
        }
code_r0x000100283c10:
        pcVar11 = (char *)**(undefined8 **)(*(longlong *)(param_1 + 0x18) + lVar12 * 8);
        if (pcVar4 != acStack_568 + 0x3ff) {
          do {
            cVar1 = *pcVar11;
            pcVar11 = pcVar11 + 1;
            *pcVar4 = cVar1;
            if (cVar1 == '\0') goto code_r0x000100283c50;
            pcVar4 = pcVar4 + 1;
          } while (pcVar4 != acStack_568 + 0x3ff);
        }
      }
      else {
        if (acStack_568 + 0x400 <= pcVar4) {
          if (under_debugger == '\0') {
            interr(0x206);
            pcVar6 = (code *)swi(3);
            (*pcVar6)();
            return;
          }
          pcVar6 = (code *)swi(3);
          (*pcVar6)();
          return;
        }
        *pcVar4 = ',';
        pcVar4 = pcVar4 + 1;
        if (pcVar4 < acStack_568 + 0x400) goto code_r0x000100283c10;
        pcVar4 = acStack_568 + 0x3ff;
        acStack_568[0x3ff] = 0;
      }
      *pcVar4 = '\0';
code_r0x000100283c50:
      iVar13 = iVar13 + 1;
      lVar12 = lVar12 + 1;
    } while (iVar13 < *(int *)(param_1 + 0x10));
    if (acStack_568 + 0x400 <= pcVar4) {
      if (under_debugger == '\0') {
        interr(0x207);
        pcVar6 = (code *)swi(3);
        (*pcVar6)();
        return;
      }
      pcVar6 = (code *)swi(3);
      (*pcVar6)();
      return;
    }
  }
  *pcVar4 = '\0';
  if (*(longlong *)(param_1 + 8) == 0) {
    bStack_578 = 0;
  }
  else {
    bStack_578 = func_0x0001015f0e20();
  }
  abStack_577[0] = func_0x0001015f0e20(acStack_568);
  uStack_574 = *(uint *)(param_1 + 0x20) & 0xffffffbf | 0x304;
  if (((*(char *)(param_1 + 0x2a) == '\x02') && (*(char *)(param_1 + 0x2b) == '\x04')) &&
     (*(char *)(param_1 + 0x2c) == '\b')) {
    uStack_574 = uStack_574 & 0xfffffffb;
  }
  if (*(char *)(param_1 + 0x2d) == '\0') {
    uStack_574 = uStack_574 & 0xfffffeff;
  }
  if (*(int *)(param_1 + 0x30) == 0) {
    uStack_574 = uStack_574 & 0xfffffdff;
  }
  lVar12 = *(longlong *)(param_1 + 0x40);
  if ((lVar12 != 0) && ((*(byte *)(lVar12 + 8) & 2) != 0)) {
    if ((*(longlong *)(lVar12 + 0x28) != 0) && (uVar8 = 0, *(uint *)(lVar12 + 0x30) != 0)) {
      do {
        iVar13 = *(int *)(*(longlong *)(lVar12 + 0x28) + (ulonglong)uVar8 * 4);
        if ((iVar13 != -1) && (iVar13 < 0)) {
          uStack_574 = uStack_574 | 0x20;
          goto code_r0x000100283d2f;
        }
        uVar8 = uVar8 + 1;
      } while (uVar8 < *(uint *)(lVar12 + 0x30));
    }
  }
  uStack_574 = uStack_574 & 0xffffffdf;
code_r0x000100283d2f:
  uVar8 = uStack_574 & 1;
  bVar7 = (byte)uStack_574 & 1;
  lVar12 = qfwrite(lVar3,&UNK_1019b3888,6);
  if (((((((lVar12 == 6) && (iVar13 = fwritebytes(lVar3,&UNK_1019b3938,4,0), iVar13 == 0)) &&
         (iVar13 = fwritebytes(lVar3,&uStack_574,4,0), iVar13 == 0)) &&
        (((lVar12 = qfwrite(lVar3,&bStack_578,1), lVar12 == 1 &&
          (uVar9 = (ulonglong)bStack_578,
          uVar5 = qfwrite(lVar3,*(undefined8 *)(param_1 + 8),bStack_578), uVar5 == uVar9)) &&
         ((lVar12 = qfwrite(lVar3,abStack_577,1), lVar12 == 1 &&
          ((uVar9 = (ulonglong)abStack_577[0], uVar5 = qfwrite(lVar3,acStack_568,abStack_577[0]),
           uVar5 == uVar9 && (lVar12 = qfwrite(lVar3,param_1 + 0x24,1), lVar12 == 1)))))))) &&
       (lVar12 = qfwrite(lVar3,param_1 + 0x25,1), lVar12 == 1)) &&
      ((((lVar12 = qfwrite(lVar3,param_1 + 0x26,1), lVar12 == 1 &&
         (lVar12 = qfwrite(lVar3,param_1 + 0x27,1), lVar12 == 1)) &&
        (lVar12 = qfwrite(lVar3,param_1 + 0x28,1), lVar12 == 1)) &&
       (lVar12 = qfwrite(lVar3,param_1 + 0x29,1), lVar12 == 1)))) &&
     (((uStack_574 & 4) == 0 ||
      (((lVar12 = qfwrite(lVar3,param_1 + 0x2a,1), lVar12 == 1 &&
        (lVar12 = qfwrite(lVar3,param_1 + 0x2b,1), lVar12 == 1)) &&
       (lVar12 = qfwrite(lVar3,param_1 + 0x2c,1), lVar12 == 1)))))) {
    if ((uStack_574 >> 8 & 1) == 0) {
code_r0x000100283f38:
      if ((uStack_574 >> 9 & 1) != 0) {
        iVar13 = fwritebytes(lVar3,param_1 + 0x30,4,0);
        bVar15 = iVar13 == 0;
        if (iVar13 != 0) goto DAT_10028409f;
      }
      cVar1 = FUN_1002826c0(*(undefined8 *)(param_1 + 0x38),lVar3,bVar7);
      if (((cVar1 == '\0') ||
          (cVar1 = FUN_1002826c0(*(undefined8 *)(param_1 + 0x40),lVar3,bVar7), cVar1 == '\0')) ||
         (((*(byte *)(param_1 + 0x20) & 2) != 0 &&
          (cVar1 = FUN_1002826c0(*(undefined8 *)(param_1 + 0x48),lVar3,bVar7), cVar1 == '\0'))))
      goto code_r0x0001002840b1;
      bVar15 = true;
      if ((*(byte *)(param_1 + 0x20) & 0x80) != 0) {
        iVar13 = fwritebytes(lVar3,param_1 + 0x54,4,0);
        bVar15 = iVar13 == 0;
        if (iVar13 == 0) {
          for (; uVar14 < (ulonglong)(longlong)*(int *)(param_1 + 0x54); uVar14 = uVar14 + 1) {
            lVar12 = *(longlong *)(*(longlong *)(param_1 + 0x58) + uVar14 * 8);
            auStack_570[0] = *(uint *)(lVar12 + 0x14);
            iVar13 = fwritebytes(lVar3,lVar12 + 8,4,0);
            if ((((iVar13 != 0) || (iVar13 = fwritebytes(lVar3,lVar12 + 0xc,4,0), iVar13 != 0)) ||
                (iVar13 = fwritebytes(lVar3,lVar12 + 0x10,4,0), iVar13 != 0)) ||
               (iVar13 = fwritebytes(lVar3,auStack_570,4,0), iVar13 != 0))
            goto code_r0x0001002840b1;
            pcVar6 = qfwrite;
            if (uVar8 != 0) {
              pcVar6 = FUN_1002804b0;
            }
            uVar5 = (*pcVar6)(lVar3,*(undefined8 *)(lVar12 + 0x18),auStack_570[0]);
            if (uVar5 != auStack_570[0]) goto code_r0x0001002840b1;
            bVar15 = true;
          }
        }
      }
    }
    else {
      lVar12 = qfwrite(lVar3,param_1 + 0x2d,1);
      bVar15 = false;
      if (lVar12 == 1) goto code_r0x000100283f38;
    }
DAT_10028409f:
    qfclose(lVar3);
    if (bVar15) {
      *(uint *)(param_1 + 0x20) = *(uint *)(param_1 + 0x20) & 0xffffffbf;
    }
  }
  else {
code_r0x0001002840b1:
    qfclose(lVar3);
  }
DAT_1002840e6:
  FUN_1015efaf0(uStack_58 ^ (ulonglong)auStack_598);
  return;
}

