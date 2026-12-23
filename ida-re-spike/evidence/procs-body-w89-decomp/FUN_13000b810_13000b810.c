// FUN_13000b810 @ 13000b810


ulonglong FUN_13000b810(uint *param_1,undefined4 *param_2,undefined8 *param_3,char param_4)

{
  undefined4 *puVar1;
  code *pcVar2;
  undefined2 uVar3;
  uint uVar4;
  int iVar5;
  undefined4 extraout_var;
  ulonglong uVar6;
  longlong *plVar7;
  undefined8 uVar8;
  longlong lVar9;
  longlong *plVar10;
  longlong lVar11;
  longlong *plVar12;
  int *piVar13;
  int *piVar14;
  bool bVar15;
  uint local_58 [2];
  longlong *local_50;
  undefined4 *local_48;
  int *local_40;
  longlong local_38;
  undefined8 local_30;
  
  local_40 = (int *)0x0;
  local_38 = 0;
  local_30 = 0;
  uVar4 = FUN_13000d430(param_1,(longlong *)&local_40,param_3,param_4);
  uVar6 = CONCAT44(extraout_var,uVar4);
  if (uVar4 == 0) {
    if (local_40 == (int *)0x0) goto LAB_13000b8d5;
    if (local_38 != 0) {
      lVar9 = 0;
      lVar11 = local_38;
      do {
        clear_tinfo_t((longlong)local_40 + lVar9 + 8);
        lVar9 = lVar9 + 0x10;
        lVar11 = lVar11 + -1;
      } while (lVar11 != 0);
    }
  }
  else {
    if (uVar4 != 8) {
      if ((uVar4 - 4 & 0xfffffffd) == 0) {
        *(ulonglong *)(param_1 + 2) = *(longlong *)(param_1 + 2) + 1U & 0xfffffffffffffffe;
        bVar15 = uVar4 == 4;
        uVar4 = 5;
        if (bVar15) {
          uVar4 = 1;
        }
      }
      uVar6 = get_tinfo_size(local_58,*param_3,0);
      if (uVar4 == 1) {
        lVar11 = *(longlong *)(param_1 + 2);
        if ((byte)(&DAT_130021f18)[(ulonglong)*param_1 * 0x10] < uVar6) {
          plVar7 = (longlong *)(lVar11 + 2);
          if ((longlong *)0x8 < plVar7) goto LAB_13000bc29;
          *(longlong **)(param_1 + 2) = plVar7;
          uVar4 = (int)lVar11 + 10;
LAB_13000bbad:
          if (param_2 == (undefined4 *)0x0) goto LAB_13000bbc9;
          plVar7 = (longlong *)(ulonglong)(uVar4 * 0x10000 + 0x10000 | uVar4);
          *param_2 = 4;
        }
        else {
          plVar7 = (longlong *)(lVar11 + 1);
          if ((longlong *)0x8 < plVar7) {
LAB_13000bc29:
            if (*under_debugger_exref == (code)0x0) {
                    /* WARNING: Subroutine does not return */
              interr(0x28ef);
            }
            pcVar2 = (code *)swi(3);
            uVar8 = (*pcVar2)();
            return uVar8;
          }
          *(longlong **)(param_1 + 2) = plVar7;
          if (param_2 == (undefined4 *)0x0) goto LAB_13000bbc9;
          *param_2 = 3;
          plVar7 = (longlong *)(ulonglong)((int)lVar11 + 10);
        }
      }
      else {
        if (uVar4 != 2) {
          if (uVar4 == 3) {
            plVar7 = (longlong *)FUN_13000b5a0(param_1,param_2,(int)uVar6,local_58[0]);
          }
          else if (uVar4 == 5) {
            plVar7 = (longlong *)FUN_13000af00(param_1,param_2,uVar6);
          }
          else {
            if (uVar4 != 7) {
              if (*under_debugger_exref == (code)0x0) {
                    /* WARNING: Subroutine does not return */
                interr(0x28f0);
              }
              pcVar2 = (code *)swi(3);
              uVar8 = (*pcVar2)();
              return uVar8;
            }
            if (((8 < *(longlong *)(param_1 + 4) + 1U) || (local_38 == 0)) || (*local_40 != 0)) {
              if (*under_debugger_exref == (code)0x0) {
                    /* WARNING: Subroutine does not return */
                interr(0x28f5);
              }
              pcVar2 = (code *)swi(3);
              uVar8 = (*pcVar2)();
              return uVar8;
            }
            plVar7 = (longlong *)qalloc_or_throw(0x18);
            if (plVar7 == (longlong *)0x0) {
              plVar12 = (longlong *)0x0;
            }
            else {
              *plVar7 = 0;
              plVar7[1] = 0;
              plVar7[2] = 0;
              plVar12 = plVar7;
            }
            piVar14 = local_40 + local_38 * 4;
            piVar13 = local_40;
            local_50 = plVar12;
            if (local_40 != piVar14) {
              do {
                if ((ulonglong)plVar12[2] < plVar12[1] + 1U) {
                  lVar11 = qvector_reserve(plVar12,*plVar12,plVar12[1] + 1U,0x18);
                  *plVar12 = lVar11;
                }
                puVar1 = (undefined4 *)(*plVar12 + plVar12[1] * 0x18);
                if (puVar1 != (undefined4 *)0x0) {
                  *puVar1 = 0;
                  *(undefined8 *)(puVar1 + 2) = 0;
                  puVar1[4] = 0xffff;
                }
                plVar12[1] = plVar12[1] + 1;
                *(short *)(puVar1 + 4) = (short)*piVar13;
                local_48 = puVar1;
                uVar3 = get_tinfo_size(0,*(undefined8 *)(piVar13 + 2),0);
                *(undefined2 *)((longlong)puVar1 + 0x12) = uVar3;
                uVar4 = get_tinfo_property(*(undefined8 *)(piVar13 + 2),2);
                lVar11 = 0x10;
                if ((uVar4 & 0xf) != 9) {
                  lVar11 = 8;
                }
                lVar9 = *(longlong *)(lVar11 + (longlong)param_1);
                uVar6 = lVar9 + 1;
                if (8 < uVar6) {
                  if (*under_debugger_exref == (code)0x0) {
                    /* WARNING: Subroutine does not return */
                    interr(0x28ef);
                  }
                  pcVar2 = (code *)swi(3);
                  uVar8 = (*pcVar2)();
                  return uVar8;
                }
                *(ulonglong *)(lVar11 + (longlong)param_1) = uVar6;
                *puVar1 = 3;
                iVar5 = 10;
                if ((uVar4 & 0xf) == 9) {
                  iVar5 = 0x2a;
                }
                uVar4 = iVar5 + (int)lVar9;
                plVar7 = (longlong *)(ulonglong)uVar4;
                puVar1[2] = uVar4;
                piVar13 = piVar13 + 4;
              } while (piVar13 != piVar14);
            }
            plVar10 = plVar12;
            if (param_2 != (undefined4 *)0x0) {
              plVar10 = (longlong *)0x0;
              local_50 = (longlong *)0x0;
              plVar7 = (longlong *)cleanup_argloc(param_2);
              if (plVar12 != (longlong *)0x0) {
                *param_2 = 2;
                *(longlong **)(param_2 + 2) = plVar12;
              }
            }
            if (plVar10 != (longlong *)0x0) {
              FUN_13000a6c0(plVar10);
              plVar7 = (longlong *)qfree(plVar10);
            }
          }
          goto LAB_13000bbc9;
        }
        lVar11 = *(longlong *)(param_1 + 4);
        if ((byte)(&DAT_130021f1a)[(ulonglong)*param_1 * 0x10] < uVar6) {
          plVar7 = (longlong *)(lVar11 + 2);
          if ((longlong *)0x8 < plVar7) goto LAB_13000bc29;
          *(longlong **)(param_1 + 4) = plVar7;
          uVar4 = (int)lVar11 + 0x2a;
          goto LAB_13000bbad;
        }
        plVar7 = (longlong *)(lVar11 + 1);
        if ((longlong *)0x8 < plVar7) goto LAB_13000bc29;
        *(longlong **)(param_1 + 4) = plVar7;
        if (param_2 == (undefined4 *)0x0) goto LAB_13000bbc9;
        *param_2 = 3;
        plVar7 = (longlong *)(ulonglong)((int)lVar11 + 0x2a);
      }
      param_2[2] = (int)plVar7;
LAB_13000bbc9:
      if (local_40 != (int *)0x0) {
        if (local_38 != 0) {
          lVar9 = 0;
          lVar11 = local_38;
          do {
            clear_tinfo_t((longlong)local_40 + lVar9 + 8);
            lVar9 = lVar9 + 0x10;
            lVar11 = lVar11 + -1;
          } while (lVar11 != 0);
        }
        local_38 = 0;
        plVar7 = (longlong *)qfree(local_40);
      }
      return CONCAT71((int7)((ulonglong)plVar7 >> 8),1);
    }
    if (local_40 == (int *)0x0) goto LAB_13000b8d5;
    if (local_38 != 0) {
      lVar9 = 0;
      lVar11 = local_38;
      do {
        clear_tinfo_t((longlong)local_40 + lVar9 + 8);
        lVar9 = lVar9 + 0x10;
        lVar11 = lVar11 + -1;
      } while (lVar11 != 0);
    }
  }
  local_38 = 0;
  uVar6 = qfree();
LAB_13000b8d5:
  return uVar6 & 0xffffffffffffff00;
}

