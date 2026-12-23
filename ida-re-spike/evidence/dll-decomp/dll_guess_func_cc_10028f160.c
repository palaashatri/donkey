// requested: guess_func_cc
// resolved: guess_func_cc @ 10028f160


int guess_func_cc(longlong *param_1,int param_2,uint param_3)

{
  int *piVar1;
  undefined8 *puVar2;
  byte bVar3;
  char cVar4;
  char cVar5;
  uint uVar6;
  ulonglong uVar7;
  int iVar8;
  int *piVar9;
  longlong lVar10;
  int iVar11;
  uint uVar12;
  int *piVar13;
  undefined4 *puVar14;
  longlong lVar15;
  bool bVar16;
  uint auStack_64 [5];
  longlong lStack_50;
  longlong lStack_48;
  ulonglong uStack_40;
  
                    /* 0x28f160  860  guess_func_cc */
  puVar2 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  if ((param_1[9] == 0) && ((*(byte *)(param_1 + 3) & 1) == 0)) {
    bVar16 = true;
    cVar4 = '\0';
    lStack_50 = 0;
    lStack_48 = 0;
    uStack_40 = 0;
    iVar11 = 0;
    cVar5 = '\0';
    if (param_1[1] != 0) {
      lVar15 = 0;
      do {
        piVar13 = (int *)(*param_1 + lVar15);
        if (*piVar13 == 2) {
          piVar9 = (int *)**(undefined8 **)(piVar13 + 2);
          piVar1 = piVar9 + (*(undefined8 **)(piVar13 + 2))[1] * 6;
          for (; piVar9 != piVar1; piVar9 = piVar9 + 6) {
            if (*piVar9 != 1) goto code_r0x0001002897f5;
          }
code_r0x000100289783:
          cVar4 = '\x01';
        }
        else {
          if (*piVar13 == 1) goto code_r0x000100289783;
code_r0x0001002897f5:
          auStack_64[1] = 0;
          copy_argloc(auStack_64 + 1,piVar13);
          if (uStack_40 < lStack_48 + 1U) {
            lStack_50 = qvector_reserve(&lStack_50,lStack_50,lStack_48 + 1U,0x10);
          }
          puVar14 = (undefined4 *)(lStack_48 * 0x10 + lStack_50);
          if (puVar14 != (undefined4 *)0x0) {
            *puVar14 = 0;
            copy_argloc(puVar14,auStack_64 + 1);
          }
          lStack_48 = lStack_48 + 1;
          cleanup_argloc(auStack_64 + 1);
          if ((cVar4 != '\0') && ((param_3 & 2) == 0)) {
            bVar16 = false;
          }
        }
        iVar11 = iVar11 + 1;
        lVar15 = lVar15 + 0x50;
      } while ((ulonglong)(longlong)iVar11 < (ulonglong)param_1[1]);
      cVar5 = cVar4;
    }
    uVar12 = param_3 & 8;
    if ((param_2 < 1) && (uVar12 == 0)) {
      if ((*(byte *)(param_1 + 0xb) & 0xf0) == 0xc0) {
        uVar6 = *(uint *)((longlong)param_1 + 0x1c);
      }
      else {
        uVar6 = (uint)(*(byte *)(param_1 + 0xb) & 0xf0);
      }
      if (uVar6 < 0x11) {
        uVar6 = getinf(99);
      }
      if (uVar6 == 0xb0) {
code_r0x0001002898ac:
        if (uVar6 < 0x11) {
          uVar6 = getinf(99);
        }
        if ((uVar6 != 0xb0) ||
           ((uVar7 = getinf(0x58), uVar7 < 0x398 && (iVar11 = FUN_100267550(), iVar11 != 0xb0))))
        goto code_r0x0001002898e0;
      }
      else {
        if (uVar6 != 0x100) {
          if ((param_3 & 0x10) == 0) goto code_r0x00010028995e;
          uVar6 = FUN_100267550();
          goto code_r0x0001002898ac;
        }
code_r0x0001002898e0:
        if (lStack_48 != 0) goto code_r0x00010028995e;
        if (((char)param_1[4] != '\0') &&
           (bVar3 = get_tinfo_property(param_1[4],2), (bVar3 & 0x3f) != 1)) {
          if ((int)param_1[5] != 1) goto code_r0x00010028995e;
          uVar7 = param_1[6];
          if (uVar7 != param_1[7]) {
            uVar6 = FUN_100190080(puVar2);
            lVar15 = get_tinfo_size(auStack_64,param_1[4],0);
            if ((lVar15 == -1) || (auStack_64[0] < uVar6)) {
              auStack_64[0] = uVar6;
            }
            if (uVar7 != ((longlong)(int)(auStack_64[0] - 1) + param_1[7] &
                         (longlong)(int)~(auStack_64[0] - 1))) goto code_r0x00010028995e;
          }
        }
      }
      iVar11 = FUN_100267550();
    }
    else {
code_r0x00010028995e:
      cVar4 = FUN_1001da1c0(*puVar2,3,4);
      if (cVar4 == '\0') {
        if (lStack_48 == 0) {
          if (uVar12 == 0) {
            if ((param_2 < 1) || ((longlong)param_2 != param_1[7])) {
              if (cVar5 == '\0') {
                iVar11 = 0x10;
              }
              else {
                if ((param_3 & 1) == 0) {
code_r0x000100289a59:
                  if ((bVar16) && (lStack_48 != 0)) {
                    bVar16 = param_2 == -1;
                    if (!bVar16) {
                      if ((*(int *)(puVar2[2] + 4) == 0) &&
                         (cVar4 = FUN_1001da1c0(*puVar2,3,4), cVar4 == '\0')) {
                        bVar16 = (longlong)param_2 == param_1[7];
                      }
                      else {
                        bVar16 = param_2 == 0;
                      }
                    }
                    if (bVar16) {
                      cVar4 = FUN_100287e50(puVar2[2],param_1,&lStack_50);
                      if (cVar4 == '\0') goto code_r0x000100289aca;
                      iVar11 = 0x80;
                      goto code_r0x000100289ae6;
                    }
                  }
                  goto code_r0x000100289b25;
                }
                if (param_2 < 1) {
                  iVar11 = 0x30;
                }
                else {
                  if ((((param_2 != 4) || (param_1[1] == 0)) ||
                      (((byte)*(undefined4 *)(*param_1 + 0x48) & 6) != 6)) ||
                     (bVar3 = getinf(0x39), (bVar3 & 0xf) != 6)) goto code_r0x000100289a59;
                  iVar11 = 0x30;
                }
              }
            }
            else {
              iVar11 = 0x50;
            }
          }
          else {
            iVar11 = 0x40;
          }
        }
        else {
          if (uVar12 == 0) goto code_r0x000100289a59;
          iVar11 = 0xd0;
        }
      }
      else {
        if (1 < param_2 + 1U) {
code_r0x000100289b25:
          if (lStack_50 != 0) {
            if (lStack_48 != 0) {
              lVar10 = 0;
              lVar15 = lStack_48;
              do {
                cleanup_argloc(lStack_50 + lVar10);
                lVar10 = lVar10 + 0x10;
                lVar15 = lVar15 + -1;
              } while (lVar15 != 0);
            }
            lStack_48 = 0;
            func_0x0001003afc60();
          }
          goto code_r0x000100289b66;
        }
        if (lStack_48 == 0) {
          if (uVar12 == 0) {
            iVar11 = (~param_3 & 1) * 0x40 + 0x30;
            goto code_r0x000100289ae6;
          }
        }
        else if (uVar12 == 0) {
code_r0x000100289aca:
          cVar5 = FUN_100287a40(puVar2,param_1,&lStack_50,cVar5,param_3);
          if (cVar5 != '\0') {
            iVar11 = 0x70;
            goto code_r0x000100289ae6;
          }
          goto code_r0x000100289b25;
        }
        iVar11 = 0x40;
      }
    }
code_r0x000100289ae6:
    if (lStack_50 != 0) {
      if (lStack_48 != 0) {
        lVar10 = 0;
        lVar15 = lStack_48;
        do {
          cleanup_argloc(lStack_50 + lVar10);
          lVar10 = lVar10 + 0x10;
          lVar15 = lVar15 + -1;
        } while (lVar15 != 0);
      }
      lStack_48 = 0;
      func_0x0001003afc60();
    }
  }
  else {
code_r0x000100289b66:
    if (param_2 < 1) {
      iVar8 = 0xf0;
      bVar16 = param_2 == 0;
    }
    else {
      iVar8 = 0xe0;
      bVar16 = (longlong)param_2 == param_1[7];
    }
    iVar11 = 0x10;
    if (bVar16) {
      iVar11 = iVar8;
    }
  }
  return iVar11;
}

