// requested: tinfo_get_innermost_udm
// resolved: tinfo_get_innermost_udm @ 1000e25c0


void tinfo_get_innermost_udm
               (ulonglong *param_1,ulonglong *param_2,ulonglong param_3,longlong *param_4,
               ulonglong *param_5,char param_6)

{
  int *piVar1;
  undefined8 *puVar2;
  longlong lVar3;
  longlong lVar4;
  undefined8 uVar5;
  code *pcVar6;
  char cVar7;
  byte bVar8;
  uint uVar9;
  int iVar10;
  longlong lVar11;
  ulonglong *puVar12;
  longlong *plVar13;
  ulonglong uVar14;
  longlong lVar15;
  undefined8 uVar16;
  ulonglong uVar17;
  ulonglong uVar18;
  ulonglong uVar19;
  ulonglong uStack_e8;
  ulonglong uStack_e0;
  ulonglong uStack_d8;
  longlong lStack_d0;
  longlong lStack_c8;
  undefined8 uStack_c0;
  undefined8 uStack_b8;
  longlong lStack_b0;
  undefined8 uStack_a8;
  undefined8 uStack_a0;
  ulonglong auStack_98 [6];
  undefined8 uStack_68;
  undefined4 uStack_60;
  undefined8 uStack_58;
  undefined1 uStack_50;
  
                    /* 0xe25c0  1777  tinfo_get_innermost_udm */
  if ((param_1 != (ulonglong *)0x0) && (uVar18 = *param_1, uVar18 != 0)) {
    puVar2 = *(undefined8 **)(lRam0000000101fddb40 + 0x700);
    *param_1 = 0;
    if ((0xff < uVar18) && (lVar11 = FUN_1000d2390(puVar2,uVar18), lVar11 != 0)) {
      uVar16 = *puVar2;
      piVar1 = (int *)(lVar11 + 0x40);
      *piVar1 = *piVar1 + -1;
      if (*piVar1 == 0) {
        FUN_1000dbc70(lVar11,uVar16,uVar18 >> 9);
      }
    }
  }
  uVar9 = FUN_1000d3090(*(undefined8 *)(lRam0000000101fddb40 + 0x668),*param_2,2,0,0,0,0);
  if (((uVar9 & 0x3f) != 0xd) && ((uVar9 & 0x3f) != 0x1d)) {
    return;
  }
  uStack_e0 = 0;
  if (&uStack_e0 != param_2) {
    if (0xff < *param_2) {
      lVar11 = FUN_1000d2390(*(undefined8 *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x700))
      ;
      *(int *)(lVar11 + 0x40) = *(int *)(lVar11 + 0x40) + 1;
    }
    uStack_e0 = *param_2;
  }
  uVar16 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  uVar18 = uStack_e0;
  uStack_d8 = param_3;
  while( true ) {
    uVar19 = uStack_d8;
    uStack_50 = 0;
    uStack_58 = 0;
    uStack_60 = 0xffffffff;
    uStack_68 = 1;
    auStack_98[1] = 0;
    auStack_98[0] = 0;
    uStack_a0 = 0;
    uStack_a8 = 0;
    lStack_b0 = 0;
    uStack_b8 = 0;
    uStack_c0 = 0;
    lStack_c8 = 0;
    lStack_d0 = 0;
    iVar10 = FUN_1000d0400(uVar16,&uStack_d8,uVar18,0);
    uVar14 = auStack_98[0];
    lVar11 = (longlong)iVar10;
    if (lVar11 == -1) break;
    plVar13 = *(longlong **)(lRam0000000101fddb40 + 0x668);
    lVar15 = *(longlong *)(*plVar13 + 0x700);
    FUN_1000df720(lVar15,uVar18);
    if (uVar18 < 0x100) goto code_r0x0001000e3040;
    if ((uVar18 >> 9 < *(ulonglong *)(lVar15 + 0x58)) &&
       (puVar12 = *(ulonglong **)(*(longlong *)(lVar15 + 0x50) + (uVar18 >> 9) * 8),
       puVar12 != (ulonglong *)0x0)) {
      if (((int)puVar12[8] == 0) && (*(int *)(lVar15 + 0x40) == 0)) goto code_r0x0001000e2f98;
    }
    else {
      if ((*(char *)(lVar15 + 0x46) == '\0') && (*(int *)(lVar15 + 0x40) == 0))
      goto code_r0x0001000e3016;
      puVar12 = (ulonglong *)0x0;
    }
    if ((*(byte *)((longlong)puVar12 + 0x44) & 0x70) == 0x70) {
      if (*puVar12 < 0x100) goto code_r0x0001000e3040;
      puVar12 = (ulonglong *)FUN_1000d2390(lVar15);
    }
    if ((puVar12 == (ulonglong *)0x0) ||
       (plVar13 = (longlong *)FUN_1000d1370(puVar12,*plVar13,0x135,uVar18,0,0,0,0),
       plVar13 == (longlong *)0x0)) goto code_r0x0001000e3040;
    lVar15 = *plVar13;
    puVar12 = (ulonglong *)((lVar11 + 1) * 0x90 + lVar15);
    if (puVar12 != (ulonglong *)(plVar13[1] * 0x90 + lVar15)) {
      do {
        if ((lStack_d0 != 0) || (*puVar12 != uVar19)) break;
        if (puVar12[1] != 0) {
          lVar11 = ((longlong)puVar12 - lVar15) / 0x12 + ((longlong)puVar12 - lVar15 >> 0x3f);
          lVar11 = (lVar11 >> 3) - (lVar11 >> 0x3f);
          FUN_1000c5bc0(&uStack_d8,puVar12);
        }
        puVar12 = puVar12 + 0x12;
        lVar15 = *plVar13;
      } while (puVar12 != (ulonglong *)(plVar13[1] * 0x90 + lVar15));
    }
    uVar19 = uVar19 - uStack_d8;
    FUN_10002f950(auStack_98,&uStack_e8);
    uVar14 = uStack_e8;
    plVar13 = *(longlong **)(lRam0000000101fddb40 + 0x668);
    lVar15 = *(longlong *)(*plVar13 + 0x700);
    if (0xff < uStack_e8) {
      if ((uStack_e8 >> 9 < *(ulonglong *)(lVar15 + 0x58)) &&
         (puVar12 = *(ulonglong **)(*(longlong *)(lVar15 + 0x50) + (uStack_e8 >> 9) * 8),
         puVar12 != (ulonglong *)0x0)) {
        if (((int)puVar12[8] != 0) || (*(int *)(lVar15 + 0x40) != 0)) {
code_r0x0001000e2909:
          if ((*(byte *)((longlong)puVar12 + 0x44) & 0x70) == 0x70) {
            if (*puVar12 < 0x100) goto code_r0x0001000e292f;
            puVar12 = (ulonglong *)FUN_1000d2390(lVar15);
          }
          if (puVar12 == (ulonglong *)0x0) goto code_r0x0001000e292f;
          lVar3 = *plVar13;
          lVar4 = *(longlong *)(lVar3 + 0x700);
          cVar7 = FUN_1000d7d90(puVar12,lVar3,uVar14 & 0xff);
          if (cVar7 == '\0') {
            uVar17 = 0xffffffffffffffff;
          }
          else {
            if ((ulonglong)(longlong)*(int *)(lVar4 + 0x48) < *(ulonglong *)(lVar4 + 0x58)) {
              FUN_1000ca2b0(lVar4,0);
            }
            if (((puVar12[6] == 0) &&
                ((bVar8 = *(byte *)((longlong)puVar12 + 0x46) & 0x3f, bVar8 == 0xd ||
                 (bVar8 == 0x1d)))) &&
               (((*(byte *)(*puVar12 + 0x2c) & 0x80) != 0 ||
                ((bVar8 = getinf(0x39), (bVar8 & 0xf) != 6 && (cVar7 = getinf(0x43), -1 < cVar7)))))
               ) {
              uVar9 = (uint)puVar12[7];
              if (uVar9 == 0) {
                uVar9 = 1;
              }
              uVar17 = (ulonglong)uVar9;
            }
            else {
              uVar17 = puVar12[6];
            }
          }
          FUN_1000df720(lVar15,uVar14);
          goto code_r0x0001000e29e4;
        }
        goto code_r0x0001000e2fb4;
      }
      if ((*(char *)(lVar15 + 0x46) != '\0') || (*(int *)(lVar15 + 0x40) != 0)) {
        puVar12 = (ulonglong *)0x0;
        goto code_r0x0001000e2909;
      }
code_r0x0001000e2fc9:
      if (under_debugger != '\0') {
        pcVar6 = (code *)swi(3);
        (*pcVar6)();
        return;
      }
      interr(0x396);
code_r0x0001000e2fd7:
      if (under_debugger != '\0') {
        pcVar6 = (code *)swi(3);
        (*pcVar6)();
        return;
      }
      interr(0x396);
      goto code_r0x0001000e2fec;
    }
code_r0x0001000e292f:
    uVar14 = FUN_10018fec0(uVar14 & 0xff);
    uVar17 = 0xffffffffffffffff;
    if (0 < (int)uVar14) {
      uVar17 = uVar14;
    }
code_r0x0001000e29e4:
    if ((lStack_d0 == 0) || (uVar17 == 0xffffffffffffffff)) {
code_r0x0001000e2c57:
      if (param_6 != '\0') {
        uVar16 = *(undefined8 *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x700);
        if (uVar18 != 0) {
          puVar2 = *(undefined8 **)(lRam0000000101fddb40 + 0x700);
          uStack_e0 = 0;
          if (0xff < uVar18) {
            uVar18 = uVar18 >> 9;
            if ((uVar18 < (ulonglong)puVar2[0xb]) &&
               (lVar15 = *(longlong *)(puVar2[10] + uVar18 * 8), lVar15 != 0)) {
              if ((*(int *)(lVar15 + 0x40) == 0) && (*(int *)(puVar2 + 8) == 0))
              goto code_r0x0001000e2fb4;
              uVar5 = *puVar2;
              iVar10 = *(int *)(lVar15 + 0x40) + -1;
              *(int *)(lVar15 + 0x40) = iVar10;
              if (iVar10 == 0) {
                FUN_1000dbc70(lVar15,uVar5,uVar18);
              }
            }
            else if ((*(char *)((longlong)puVar2 + 0x46) == '\0') && (*(int *)(puVar2 + 8) == 0))
            goto code_r0x0001000e2fc9;
          }
        }
        if (0xff < uStack_e8) {
          lVar15 = FUN_1000d2390(uVar16,uStack_e8);
          *(int *)(lVar15 + 0x40) = *(int *)(lVar15 + 0x40) + 1;
        }
        uVar18 = uStack_e8;
        uStack_e0 = uStack_e8;
      }
      uVar14 = uStack_e8;
      if (uStack_e8 != 0) {
        puVar2 = *(undefined8 **)(lRam0000000101fddb40 + 0x700);
        uStack_e8 = 0;
        if (0xff < uVar14) {
          uVar14 = uVar14 >> 9;
          if ((uVar14 < (ulonglong)puVar2[0xb]) &&
             (lVar15 = *(longlong *)(puVar2[10] + uVar14 * 8), lVar15 != 0)) {
            if ((*(int *)(lVar15 + 0x40) == 0) && (*(int *)(puVar2 + 8) == 0))
            goto code_r0x0001000e302b;
            uVar16 = *puVar2;
            iVar10 = *(int *)(lVar15 + 0x40) + -1;
            *(int *)(lVar15 + 0x40) = iVar10;
            if (iVar10 == 0) {
              FUN_1000dbc70(lVar15,uVar16);
            }
          }
          else if ((*(char *)((longlong)puVar2 + 0x46) == '\0') && (*(int *)(puVar2 + 8) == 0))
          goto code_r0x0001000e2fd7;
        }
      }
      func_0x00010002e930(auStack_98);
      if (lStack_b0 != 0) {
        uStack_a8 = 0;
        qfree();
        lStack_b0 = 0;
        uStack_a0 = 0;
      }
      if (lStack_c8 != 0) {
        uStack_c0 = 0;
        qfree();
      }
      if (param_4 != (longlong *)0x0) {
        *param_4 = lVar11;
      }
      if (param_5 != (ulonglong *)0x0) {
        *param_5 = uVar19;
      }
      uVar19 = uVar18;
      if (param_1 != (ulonglong *)0x0) {
        uVar19 = *param_1;
        *param_1 = uVar18;
      }
      if (uVar19 == 0) {
        return;
      }
      puVar2 = *(undefined8 **)(lRam0000000101fddb40 + 0x700);
      if (uVar19 < 0x100) {
        return;
      }
      lVar11 = FUN_1000d2390(puVar2,uVar19);
      if (lVar11 == 0) {
        return;
      }
      uVar16 = *puVar2;
      piVar1 = (int *)(lVar11 + 0x40);
      *piVar1 = *piVar1 + -1;
      if (*piVar1 != 0) {
        return;
      }
      uVar19 = uVar19 >> 9;
      goto code_r0x0001000e2e1e;
    }
    uVar9 = FUN_1000d3090(*(undefined8 *)(lRam0000000101fddb40 + 0x668),uStack_e8,2,0,0,0,0);
    if (((uVar9 & 0x3f) != 0xd) && ((uVar9 & 0x3f) != 0x1d)) goto code_r0x0001000e2c57;
    bVar8 = FUN_1000d3090(*(undefined8 *)(lRam0000000101fddb40 + 0x668),auStack_98[0],2,0,0,0,0);
    if ((bVar8 & 0xf) == 0xb) {
      uVar19 = uVar19 % uVar17;
    }
    uVar16 = *(undefined8 *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x700);
    if (uVar18 != 0) {
      puVar2 = *(undefined8 **)(lRam0000000101fddb40 + 0x700);
      uStack_e0 = 0;
      if (0xff < uVar18) {
        uVar18 = uVar18 >> 9;
        if ((uVar18 < (ulonglong)puVar2[0xb]) &&
           (lVar11 = *(longlong *)(puVar2[10] + uVar18 * 8), lVar11 != 0)) {
          if ((*(int *)(lVar11 + 0x40) == 0) && (*(int *)(puVar2 + 8) == 0))
          goto code_r0x0001000e2fb4;
          uVar5 = *puVar2;
          iVar10 = *(int *)(lVar11 + 0x40) + -1;
          *(int *)(lVar11 + 0x40) = iVar10;
          if (iVar10 == 0) {
            FUN_1000dbc70(lVar11,uVar5,uVar18);
          }
        }
        else if ((*(char *)((longlong)puVar2 + 0x46) == '\0') && (*(int *)(puVar2 + 8) == 0))
        goto code_r0x0001000e2fc9;
      }
    }
    if (0xff < uStack_e8) {
      lVar11 = FUN_1000d2390(uVar16,uStack_e8);
      *(int *)(lVar11 + 0x40) = *(int *)(lVar11 + 0x40) + 1;
    }
    uVar18 = uStack_e8;
    uStack_e0 = uVar18;
    if (uStack_e8 != 0) {
      puVar2 = *(undefined8 **)(lRam0000000101fddb40 + 0x700);
      uStack_e8 = 0;
      if ((0xff < uVar18) && (lVar11 = FUN_1000d2390(puVar2,uVar18), lVar11 != 0)) {
        uVar16 = *puVar2;
        piVar1 = (int *)(lVar11 + 0x40);
        *piVar1 = *piVar1 + -1;
        if (*piVar1 == 0) {
          FUN_1000dbc70(lVar11,uVar16,uVar18 >> 9);
        }
      }
    }
    uVar14 = auStack_98[0];
    if (auStack_98[0] != 0) {
      puVar2 = *(undefined8 **)(lRam0000000101fddb40 + 0x700);
      auStack_98[0] = 0;
      if ((0xff < uVar14) && (lVar11 = FUN_1000d2390(puVar2,uVar14), lVar11 != 0)) {
        uVar16 = *puVar2;
        piVar1 = (int *)(lVar11 + 0x40);
        *piVar1 = *piVar1 + -1;
        if (*piVar1 == 0) {
          FUN_1000dbc70(lVar11,uVar16,uVar14 >> 9);
        }
      }
    }
    if (lStack_b0 != 0) {
      uStack_a8 = 0;
      qfree();
      lStack_b0 = 0;
      uStack_a0 = 0;
    }
    if (lStack_c8 != 0) {
      uStack_c0 = 0;
      qfree();
    }
    uVar16 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
    uStack_d8 = uVar19;
  }
  if (auStack_98[0] == 0) {
code_r0x0001000e2eba:
    if (lStack_b0 != 0) {
      uStack_a8 = 0;
      qfree();
      lStack_b0 = 0;
      uStack_a0 = 0;
    }
    if (lStack_c8 != 0) {
      uStack_c0 = 0;
      qfree();
      lStack_c8 = 0;
      uStack_b8 = 0;
    }
    if ((uVar18 == 0) || (puVar2 = *(undefined8 **)(lRam0000000101fddb40 + 0x700), uVar18 < 0x100))
    {
      return;
    }
    uVar19 = uVar18 >> 9;
    if ((uVar19 < (ulonglong)puVar2[0xb]) &&
       (lVar11 = *(longlong *)(puVar2[10] + uVar19 * 8), lVar11 != 0)) {
      if ((*(int *)(lVar11 + 0x40) == 0) && (*(int *)(puVar2 + 8) == 0)) {
        if (under_debugger != '\0') {
          pcVar6 = (code *)swi(3);
          (*pcVar6)();
          return;
        }
        interr(0x36e);
code_r0x0001000e2f98:
        if (under_debugger != '\0') {
          pcVar6 = (code *)swi(3);
          (*pcVar6)();
          return;
        }
        interr(0x36e);
code_r0x0001000e2fb4:
        if (under_debugger == '\0') {
          interr(0x36e);
          pcVar6 = (code *)swi(3);
          (*pcVar6)();
          return;
        }
        pcVar6 = (code *)swi(3);
        (*pcVar6)();
        return;
      }
      uVar16 = *puVar2;
      iVar10 = *(int *)(lVar11 + 0x40) + -1;
      *(int *)(lVar11 + 0x40) = iVar10;
      if (iVar10 != 0) {
        return;
      }
code_r0x0001000e2e1e:
      FUN_1000dbc70(lVar11,uVar16,uVar19);
      return;
    }
    if (*(char *)((longlong)puVar2 + 0x46) != '\0') {
      return;
    }
    if (*(int *)(puVar2 + 8) != 0) {
      return;
    }
  }
  else {
    puVar2 = *(undefined8 **)(lRam0000000101fddb40 + 0x700);
    auStack_98[0] = 0;
    if (uVar14 < 0x100) goto code_r0x0001000e2eba;
    uVar14 = uVar14 >> 9;
    if ((uVar14 < (ulonglong)puVar2[0xb]) &&
       (lVar11 = *(longlong *)(puVar2[10] + uVar14 * 8), lVar11 != 0)) {
      if ((*(int *)(lVar11 + 0x40) == 0) && (*(int *)(puVar2 + 8) == 0)) goto code_r0x0001000e3055;
      uVar16 = *puVar2;
      iVar10 = *(int *)(lVar11 + 0x40) + -1;
      *(int *)(lVar11 + 0x40) = iVar10;
      if (iVar10 == 0) {
        FUN_1000dbc70(lVar11,uVar16);
      }
      goto code_r0x0001000e2eba;
    }
    if ((*(char *)((longlong)puVar2 + 0x46) != '\0') || (*(int *)(puVar2 + 8) != 0))
    goto code_r0x0001000e2eba;
code_r0x0001000e2fec:
    if (under_debugger != '\0') {
      pcVar6 = (code *)swi(3);
      (*pcVar6)();
      return;
    }
    interr(0x396);
  }
  if (under_debugger != '\0') {
    pcVar6 = (code *)swi(3);
    (*pcVar6)();
    return;
  }
  interr(0x396);
code_r0x0001000e3016:
  if (under_debugger != '\0') {
    pcVar6 = (code *)swi(3);
    (*pcVar6)();
    return;
  }
  interr(0x396);
code_r0x0001000e302b:
  if (under_debugger != '\0') {
    pcVar6 = (code *)swi(3);
    (*pcVar6)();
    return;
  }
  interr(0x36e);
code_r0x0001000e3040:
  if (under_debugger != '\0') {
    pcVar6 = (code *)swi(3);
    (*pcVar6)();
    return;
  }
  interr(0xcd7);
code_r0x0001000e3055:
  if (under_debugger == '\0') {
    interr(0x36e);
    pcVar6 = (code *)swi(3);
    (*pcVar6)();
    return;
  }
  pcVar6 = (code *)swi(3);
  (*pcVar6)();
  return;
}

