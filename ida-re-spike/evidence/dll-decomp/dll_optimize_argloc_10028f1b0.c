// requested: optimize_argloc
// resolved: optimize_argloc @ 10028f1b0


bool optimize_argloc(int *param_1,uint param_2,longlong param_3)

{
  ushort uVar1;
  longlong *plVar2;
  int *piVar3;
  undefined8 uVar4;
  undefined8 uVar5;
  uint uVar6;
  char cVar7;
  short sVar8;
  int *piVar9;
  short sVar10;
  uint uVar11;
  int iVar12;
  longlong lVar13;
  int iVar14;
  ulonglong uVar15;
  longlong lVar16;
  bool bVar17;
  int aiStack_38 [2];
  undefined8 uStack_30;
  
                    /* 0x28f1b0  1259  optimize_argloc */
  uVar5 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  if (param_1 == (int *)0x0) {
code_r0x00010028af6f:
    bVar17 = false;
  }
  else {
    if (*param_1 == 2) {
      plVar2 = *(longlong **)(param_1 + 2);
      lVar16 = plVar2[1];
      if (lVar16 == 0) goto code_r0x00010028af6f;
      if (lVar16 == 1) {
        piVar3 = (int *)*plVar2;
        sVar8 = 0;
        if ((short)piVar3[4] != -1) {
          sVar8 = (short)piVar3[4];
        }
        if (sVar8 != 0) goto code_r0x00010028af6f;
        if (((int)param_2 <= (int)(uint)*(ushort *)((longlong)piVar3 + 0x12)) ||
           ((param_3 != 0 && (*(longlong *)(param_3 + 8) == 0)))) {
          if (*piVar3 != 1) {
            iVar14 = FUN_10028e270(uVar5,piVar3);
            if (iVar14 != 0) goto code_r0x00010028aec4;
          }
          uVar4 = *(undefined8 *)(piVar3 + 2);
          piVar3[2] = 0;
          piVar3[3] = 0;
          iVar14 = *piVar3;
          *piVar3 = 0;
          uStack_30 = *(undefined8 *)(param_1 + 2);
          *(undefined8 *)(param_1 + 2) = uVar4;
          aiStack_38[0] = *param_1;
          *param_1 = iVar14;
          cleanup_argloc(aiStack_38);
        }
      }
      else {
        if (((((lVar16 == 2) && (piVar3 = (int *)*plVar2, *piVar3 == 3)) && (piVar3[6] == 3)) &&
            (((piVar3[2] & 0xffff0000U) == 0 && ((piVar3[8] & 0xffff0000U) == 0)))) &&
           ((param_2 & 1) == 0)) {
          uVar1 = *(ushort *)((longlong)piVar3 + 0x12);
          if ((uint)*(ushort *)((longlong)piVar3 + 0x2a) + (uint)uVar1 == param_2) {
            uVar11 = (int)param_2 >> 1;
            if (uVar1 == uVar11) {
              sVar8 = 0;
              if ((short)piVar3[4] != -1) {
                sVar8 = (short)piVar3[4];
              }
              uVar6 = (uint)uVar1;
              if (uVar1 == 0) {
                uVar6 = uVar11;
              }
              if ((sVar8 == 0) && ((uVar6 == uVar11 || (1 < (int)uVar6)))) {
                cVar7 = func_0x000100287fe0(piVar3 + 6,uVar11,uVar11);
                if (cVar7 != '\0') {
                  iVar14 = piVar3[8];
                  iVar12 = piVar3[2];
                  cleanup_argloc(param_1);
                  *param_1 = 4;
                  param_1[2] = CONCAT22((short)iVar14,(short)iVar12);
                  goto code_r0x00010028aec4;
                }
              }
            }
          }
        }
        piVar9 = (int *)*plVar2;
        iVar14 = piVar9[2];
        piVar3 = piVar9 + lVar16 * 6;
        iVar12 = iVar14;
        if (piVar9 != piVar3) {
          do {
            if (*piVar9 != 1) goto code_r0x00010028aec4;
            if (((longlong)iVar12 != *(longlong *)(piVar9 + 2)) ||
               ((*(ushort *)(piVar9 + 4) != 0xffff &&
                ((longlong)(int)((uint)*(ushort *)(piVar9 + 4) + iVar14) !=
                 *(longlong *)(piVar9 + 2))))) break;
            iVar12 = iVar12 + (uint)*(ushort *)((longlong)piVar9 + 0x12);
            piVar9 = piVar9 + 6;
          } while (piVar9 != piVar3);
          if (piVar9 != piVar3) goto code_r0x00010028aec4;
        }
        if (iVar12 == iVar14 + param_2) {
          cleanup_argloc(param_1);
          *param_1 = 1;
          *(longlong *)(param_1 + 2) = (longlong)iVar14;
        }
      }
code_r0x00010028aec4:
      iVar14 = 0;
      if (*param_1 == 2) {
        uVar15 = 0;
        if (plVar2[1] != 0) {
          sVar8 = 0;
          lVar16 = 0;
          do {
            lVar13 = *plVar2;
            sVar10 = *(short *)(lVar13 + 0x10 + lVar16);
            if (sVar10 == -1) {
              *(short *)(lVar13 + 0x10 + lVar16) = sVar8;
              sVar10 = sVar8;
            }
            sVar8 = *(short *)(lVar13 + 0x12 + lVar16);
            if (sVar8 == 0) goto code_r0x00010028af6f;
            iVar14 = iVar14 + 1;
            lVar16 = lVar16 + 0x18;
            uVar15 = plVar2[1];
            sVar8 = sVar8 + sVar10;
          } while ((ulonglong)(longlong)iVar14 < uVar15);
        }
        lVar16 = uVar15 * 0x18;
        lVar13 = lVar16 / 6 + (lVar16 >> 0x3f);
        FUN_100286800(*plVar2,lVar16 + *plVar2,(lVar13 >> 2) - (lVar13 >> 0x3f),0);
      }
    }
    iVar14 = FUN_100286cc0(uVar5,param_1,param_2,param_3,0);
    bVar17 = iVar14 == 0;
  }
  return bVar17;
}

