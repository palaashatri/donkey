// requested: extract_argloc
// resolved: extract_argloc @ 100260f40


undefined8 extract_argloc(int *param_1,longlong *param_2,char param_3)

{
  byte bVar1;
  longlong *plVar2;
  longlong lVar3;
  code *pcVar4;
  byte bVar5;
  char cVar6;
  undefined2 uVar7;
  undefined8 *puVar8;
  uint uVar9;
  int iVar10;
  byte *pbVar11;
  uint *puVar12;
  uint uVar13;
  undefined2 uVar14;
  uint uVar15;
  uint uVar16;
  uint uVar17;
  longlong lVar18;
  longlong lVar19;
  longlong *plVar20;
  uint uStack_68;
  byte *pbStack_58;
  uint auStack_50 [2];
  longlong *plStack_48;
  undefined4 uStack_40;
  
                    /* 0x260f40  420  extract_argloc */
  puVar8 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  if (param_2 == (longlong *)0x0) {
    return 0;
  }
  if (param_1 != (int *)0x0) {
    FUN_10025f3e0(*(undefined8 *)(lRam0000000101fddb40 + 0x668));
  }
  bVar5 = func_0x0001003b6bc0();
  pbVar11 = (byte *)*param_2;
  if (pbVar11 == (byte *)0x0) {
    return 0;
  }
  bVar1 = *pbVar11;
  if (bVar1 == 0) {
    return 0;
  }
  pbStack_58 = pbVar11 + 1;
  if (bVar1 == 0xff) {
    uVar9 = (uint)(char)*pbStack_58;
    if (uVar9 == 0) {
      return 0;
    }
    pbStack_58 = pbVar11 + 2;
    if ((int)uVar9 < 0) {
      bVar1 = *pbStack_58;
      if (bVar1 == 0) {
        return 0;
      }
      pbStack_58 = pbVar11 + 3;
      uVar9 = (uint)bVar1 << 7 | uVar9 & 0x7f;
    }
    uVar9 = uVar9 - 1;
    if (uVar9 == 0xffffffff) {
      return 0;
    }
    uVar13 = 0;
    if ((uVar9 & 0x20) == 0) {
      cVar6 = FUN_1001da1c0(*puVar8,3,4);
      bVar5 = bVar5 ^ 1;
      if ((cVar6 == '\0') && (*(char *)(puVar8[3] + 0x1c) != '\0')) {
        bVar5 = 0;
      }
    }
    else {
      uVar9 = uVar9 & 0xffffffdf;
      bVar5 = 1;
    }
    if (uVar9 == 0x40) {
      *param_2 = (longlong)pbStack_58;
      return 1;
    }
    if (((uVar9 & 0x40) == 0) || (0x7f < uVar9)) {
      uStack_68 = uVar9 & 0x80;
      if (uStack_68 == 0) {
        switch(uVar9) {
        case 0:
          if (param_3 != '\0') {
            return 0;
          }
          uVar9 = 0;
          while( true ) {
            bVar1 = *pbStack_58;
            if (bVar1 == 0) {
              return 0;
            }
            pbStack_58 = pbStack_58 + 1;
            if (-1 < (char)bVar1) break;
            uVar9 = (int)(char)bVar1 & 0x7fU | uVar9 * 0x80;
          }
          if (bVar5 != 0) {
            while( true ) {
              bVar5 = *pbStack_58;
              if (bVar5 == 0) {
                return 0;
              }
              pbStack_58 = pbStack_58 + 1;
              if (-1 < (char)bVar5) break;
              uVar13 = uVar13 * 0x80 | (int)(char)bVar5 & 0x7fU;
            }
            uVar13 = uVar13 * 0x40 | (int)(char)bVar5 & 0x3fU;
          }
          if (param_1 != (int *)0x0) {
            *param_1 = 1;
            *(ulonglong *)(param_1 + 2) = CONCAT44(uVar13,(int)(char)bVar1 & 0x3fU | uVar9 << 6);
            *param_2 = (longlong)pbStack_58;
            return 1;
          }
          break;
        case 1:
          break;
        case 2:
        case 3:
          uVar13 = (uint)(char)*pbStack_58;
          iVar10 = -1;
          if (uVar13 == 0) {
            uVar13 = 0xffffffff;
          }
          else {
            pbVar11 = pbStack_58 + 1;
            if ((int)uVar13 < 0) {
              bVar5 = *pbVar11;
              if (bVar5 == 0) {
                uVar13 = 0;
              }
              else {
                pbVar11 = pbStack_58 + 2;
                uVar13 = (uint)bVar5 << 7 | uVar13 & 0x7f;
              }
            }
            uVar13 = uVar13 - 1;
            pbStack_58 = pbVar11;
          }
          uVar15 = (uint)(char)*pbStack_58;
          if (uVar15 != 0) {
            pbVar11 = pbStack_58 + 1;
            if ((int)uVar15 < 0) {
              bVar5 = *pbVar11;
              if (bVar5 == 0) {
                uVar15 = 0;
              }
              else {
                pbVar11 = pbStack_58 + 2;
                uVar15 = (uint)bVar5 << 7 | uVar15 & 0x7f;
              }
            }
            iVar10 = uVar15 - 1;
            pbStack_58 = pbVar11;
          }
          if (uVar13 == 0xffffffff) {
            return 0;
          }
          if (iVar10 == -1) {
            return 0;
          }
          if (param_1 != (int *)0x0) {
            param_1[2] = iVar10 << 0x10 | uVar13;
            *param_1 = (uVar9 != 2) + 3;
            *param_2 = (longlong)pbStack_58;
            return 1;
          }
          break;
        case 4:
          uVar9 = (uint)(char)*pbStack_58;
          if (uVar9 == 0) {
            return 0;
          }
          pbVar11 = pbStack_58 + 1;
          if ((int)uVar9 < 0) {
            bVar1 = *pbVar11;
            if (bVar1 == 0) {
              return 0;
            }
            pbVar11 = pbStack_58 + 2;
            uVar9 = (uint)bVar1 << 7 | uVar9 & 0x7f;
          }
          if (uVar9 - 1 == -1) {
            return 0;
          }
          uVar15 = 0;
          while( true ) {
            bVar1 = *pbVar11;
            if (bVar1 == 0) {
              return 0;
            }
            pbVar11 = pbVar11 + 1;
            if (-1 < (char)bVar1) break;
            uVar15 = uVar15 * 0x80 | (int)(char)bVar1 & 0x7fU;
          }
          pbStack_58 = pbVar11;
          if (bVar5 != 0) {
            while( true ) {
              bVar5 = *pbVar11;
              if (bVar5 == 0) {
                return 0;
              }
              pbVar11 = pbVar11 + 1;
              if (-1 < (char)bVar5) break;
              uVar13 = uVar13 * 0x80 | (int)(char)bVar5 & 0x7fU;
            }
            uVar13 = uVar13 * 0x40 | (int)(char)bVar5 & 0x3fU;
            pbStack_58 = pbVar11;
          }
          if (param_1 != (int *)0x0) {
            puVar8 = (undefined8 *)FUN_1015ef998(0x10);
            *(uint *)(puVar8 + 1) = uVar9 - 1;
            *puVar8 = CONCAT44(uVar13,(int)(char)bVar1 & 0x3fU | uVar15 * 0x40);
            if (puVar8 != (undefined8 *)0x0) {
              *param_1 = 5;
              *(undefined8 **)(param_1 + 2) = puVar8;
              *param_2 = (longlong)pbStack_58;
              return 1;
            }
          }
          break;
        case 5:
          uVar9 = 0;
          while( true ) {
            bVar1 = *pbStack_58;
            if (bVar1 == 0) {
              return 0;
            }
            pbStack_58 = pbStack_58 + 1;
            if (-1 < (char)bVar1) break;
            uVar9 = uVar9 * 0x80 | (int)(char)bVar1 & 0x7fU;
          }
          if (bVar5 != 0) {
            while( true ) {
              bVar5 = *pbStack_58;
              if (bVar5 == 0) {
                return 0;
              }
              pbStack_58 = pbStack_58 + 1;
              if (-1 < (char)bVar5) break;
              uVar13 = uVar13 * 0x80 | (int)(char)bVar5 & 0x7fU;
            }
            uVar13 = uVar13 * 0x40 | (int)(char)bVar5 & 0x3fU;
          }
          if (param_1 != (int *)0x0) {
            *param_1 = 6;
            *(ulonglong *)(param_1 + 2) = CONCAT44(uVar13,(int)(char)bVar1 & 0x3fU | uVar9 * 0x40);
            *param_2 = (longlong)pbStack_58;
            return 1;
          }
          break;
        default:
          return 0;
        }
        goto code_r0x000100260325;
      }
    }
    else {
      uStack_68 = 0x40;
    }
    uVar9 = uVar9 & ~uStack_68;
    if (uVar9 != 0) {
      plVar20 = (longlong *)0x0;
      if (param_1 != (int *)0x0) {
        plVar20 = (longlong *)qalloc_or_throw(0x18);
        if (plVar20 == (longlong *)0x0) {
          plVar20 = (longlong *)0x0;
        }
        else {
          *plVar20 = 0;
          plVar20[1] = 0;
          plVar20[2] = 0;
        }
        FUN_1002603a0(plVar20,(longlong)(int)uVar9);
      }
      uVar13 = 0;
      if (0 < (int)uVar9) {
        lVar18 = 0;
        lVar19 = 0;
        while( true ) {
          auStack_50[0] = 0;
          plStack_48 = (longlong *)0x0;
          uStack_40 = 0xffff;
          cVar6 = FUN_10025f860(puVar8,auStack_50,&pbStack_58,0);
          plVar2 = plStack_48;
          if (cVar6 == '\0') {
            if (auStack_50[0] == 2) {
              if (plStack_48 != (longlong *)0x0) {
                if (*plStack_48 != 0) {
                  FUN_10023c680(plStack_48,0);
                  func_0x0001003afc60(*plVar2);
                  *plVar2 = 0;
                  plVar2[2] = 0;
                }
                func_0x0001003afc60(plVar2);
              }
            }
            else if (auStack_50[0] == 5) {
              func_0x0001015ef9d4(plStack_48,0x10);
            }
            else if ((((6 < (int)auStack_50[0]) &&
                      ((ulonglong)(auStack_50[0] - 7) <
                       *(ulonglong *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x8e0))) &&
                     (lVar18 = *(longlong *)
                                (*(longlong *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x8d8)
                                + (longlong)(int)(auStack_50[0] - 7) * 8), lVar18 != 0)) &&
                    (pcVar4 = *(code **)(lVar18 + 0x18), pcVar4 != (code *)0x0)) {
              (*pcVar4)(auStack_50);
            }
            goto code_r0x00010025ff17;
          }
          uVar15 = (uint)(char)*pbStack_58;
          if (uVar15 == 0) break;
          pbVar11 = pbStack_58 + 1;
          if ((int)uVar15 < 0) {
            bVar5 = *pbVar11;
            if (bVar5 == 0) {
              pbStack_58 = pbVar11;
              break;
            }
            pbVar11 = pbStack_58 + 2;
            uVar15 = (uint)bVar5 << 7 | uVar15 & 0x7f;
          }
          pbStack_58 = pbVar11;
          if (uVar15 - 1 == -1) break;
          uVar14 = (undefined2)(uVar15 - 1);
          uStack_40 = CONCAT22(uStack_40._2_2_,uVar14);
          if (uStack_68 == 0x40) {
            uVar15 = (uint)(char)*pbVar11;
            if (uVar15 != 0) {
              pbStack_58 = pbVar11 + 1;
              if ((int)uVar15 < 0) {
                bVar5 = *pbStack_58;
                if (bVar5 == 0) goto code_r0x00010025fc64;
                pbStack_58 = pbVar11 + 2;
                uVar15 = (uint)bVar5 << 7 | uVar15 & 0x7f;
              }
              if (uVar15 - 1 != -1) {
                uVar7 = (undefined2)(uVar15 - 1);
                goto code_r0x00010025fb12;
              }
            }
code_r0x00010025fc64:
            if (auStack_50[0] == 2) {
              if (plStack_48 != (longlong *)0x0) {
                if (*plStack_48 != 0) {
                  FUN_10023c680(plStack_48,0);
                  func_0x0001003afc60(*plVar2);
                  *plVar2 = 0;
                  plVar2[2] = 0;
                }
                func_0x0001003afc60(plVar2);
              }
            }
            else if (auStack_50[0] == 5) {
              func_0x0001015ef9d4(plStack_48,0x10);
            }
            else if (((6 < (int)auStack_50[0]) &&
                     ((ulonglong)(auStack_50[0] - 7) <
                      *(ulonglong *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x8e0))) &&
                    ((lVar18 = *(longlong *)
                                (*(longlong *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x8d8)
                                + (longlong)(int)(auStack_50[0] - 7) * 8), lVar18 != 0 &&
                     (pcVar4 = *(code **)(lVar18 + 0x18), pcVar4 != (code *)0x0)))) {
              (*pcVar4)(auStack_50);
            }
            goto code_r0x00010025ff17;
          }
          uVar15 = 0;
          while( true ) {
            bVar5 = *pbVar11;
            if (bVar5 == 0) {
              pbStack_58 = pbVar11;
              if (auStack_50[0] == 2) {
                if (plStack_48 != (longlong *)0x0) {
                  if (*plStack_48 != 0) {
                    FUN_10023c680(plStack_48,0);
                    func_0x0001003afc60(*plVar2);
                    *plVar2 = 0;
                    plVar2[2] = 0;
                  }
                  func_0x0001003afc60(plVar2);
                }
              }
              else if (auStack_50[0] == 5) {
                func_0x0001015ef9d4(plStack_48,0x10);
              }
              else if ((((6 < (int)auStack_50[0]) &&
                        ((ulonglong)(auStack_50[0] - 7) <
                         *(ulonglong *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x8e0))) &&
                       (lVar18 = *(longlong *)
                                  (*(longlong *)
                                    (*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x8d8) +
                                  (longlong)(int)(auStack_50[0] - 7) * 8), lVar18 != 0)) &&
                      (pcVar4 = *(code **)(lVar18 + 0x18), pcVar4 != (code *)0x0)) {
                (*pcVar4)(auStack_50);
              }
              goto code_r0x00010025ff17;
            }
            pbVar11 = pbVar11 + 1;
            if (-1 < (char)bVar5) break;
            uVar15 = (int)(char)bVar5 & 0x7fU | uVar15 * 0x80;
          }
          uVar16 = (int)(char)bVar5 & 0x3f;
          uVar17 = uVar16 | uVar15 << 6;
          pbStack_58 = pbVar11;
          if ((uVar16 | uVar15 << 6 & 0xffff) != uVar17) {
            if (auStack_50[0] == 2) {
              if (plStack_48 != (longlong *)0x0) {
                if (*plStack_48 != 0) {
                  FUN_10023c680(plStack_48,0);
                  func_0x0001003afc60(*plVar2);
                  *plVar2 = 0;
                  plVar2[2] = 0;
                }
                func_0x0001003afc60(plVar2);
              }
            }
            else if (auStack_50[0] == 5) {
              func_0x0001015ef9d4(plStack_48,0x10);
            }
            else if (((6 < (int)auStack_50[0]) &&
                     ((ulonglong)(auStack_50[0] - 7) <
                      *(ulonglong *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x8e0))) &&
                    ((lVar18 = *(longlong *)
                                (*(longlong *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x8d8)
                                + (longlong)(int)(auStack_50[0] - 7) * 8), lVar18 != 0 &&
                     (pcVar4 = *(code **)(lVar18 + 0x18), pcVar4 != (code *)0x0)))) {
              (*pcVar4)(auStack_50);
            }
            goto code_r0x00010025ff17;
          }
          uVar7 = (undefined2)uVar17;
code_r0x00010025fb12:
          uStack_40 = CONCAT22(uVar7,uVar14);
          if (plVar20 != (longlong *)0x0) {
            puVar12 = (uint *)(*plVar20 + lVar19);
            plVar2 = *(longlong **)(puVar12 + 2);
            *(longlong **)(puVar12 + 2) = plStack_48;
            uVar15 = *puVar12;
            *puVar12 = auStack_50[0];
            uVar16 = puVar12[4];
            *(undefined2 *)(puVar12 + 4) = uVar14;
            uVar14 = *(undefined2 *)((longlong)puVar12 + 0x12);
            *(undefined2 *)((longlong)puVar12 + 0x12) = uVar7;
            uStack_40 = CONCAT22(uVar14,(short)uVar16);
            auStack_50[0] = uVar15;
            plStack_48 = plVar2;
          }
          plVar2 = plStack_48;
          if (auStack_50[0] == 2) {
            if (plStack_48 != (longlong *)0x0) {
              if (*plStack_48 != 0) {
                FUN_10023c680(plStack_48,0);
                func_0x0001003afc60(*plVar2);
                *plVar2 = 0;
                plVar2[2] = 0;
              }
              func_0x0001003afc60(plVar2);
            }
          }
          else if (auStack_50[0] == 5) {
            func_0x0001015ef9d4(plStack_48,0x10);
          }
          else if (((6 < (int)auStack_50[0]) &&
                   ((ulonglong)(auStack_50[0] - 7) <
                    *(ulonglong *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x8e0))) &&
                  ((lVar3 = *(longlong *)
                             (*(longlong *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x8d8) +
                             (longlong)(int)(auStack_50[0] - 7) * 8), lVar3 != 0 &&
                   (pcVar4 = *(code **)(lVar3 + 0x18), pcVar4 != (code *)0x0)))) {
            (*pcVar4)(auStack_50);
          }
          uVar13 = uVar13 + 1;
          lVar18 = lVar18 + 1;
          lVar19 = lVar19 + 0x18;
          if ((int)uVar9 <= lVar18) goto code_r0x00010025ff17;
        }
        if (auStack_50[0] == 2) {
          if (plStack_48 != (longlong *)0x0) {
            if (*plStack_48 != 0) {
              FUN_10023c680(plStack_48,0);
              func_0x0001003afc60(*plVar2);
              *plVar2 = 0;
              plVar2[2] = 0;
            }
            func_0x0001003afc60(plVar2);
          }
        }
        else if (auStack_50[0] == 5) {
          func_0x0001015ef9d4(plStack_48,0x10);
        }
        else if (((6 < (int)auStack_50[0]) &&
                 ((ulonglong)(auStack_50[0] - 7) <
                  *(ulonglong *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x8e0))) &&
                ((lVar18 = *(longlong *)
                            (*(longlong *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x8d8) +
                            (longlong)(int)(auStack_50[0] - 7) * 8), lVar18 != 0 &&
                 (pcVar4 = *(code **)(lVar18 + 0x18), pcVar4 != (code *)0x0)))) {
          (*pcVar4)(auStack_50);
        }
code_r0x00010025ff17:
        if (uVar13 == uVar9) {
          if ((param_1 != (int *)0x0) && (plVar20 != (longlong *)0x0)) {
            *param_1 = 2;
            *(longlong **)(param_1 + 2) = plVar20;
            *param_2 = (longlong)pbStack_58;
            return 1;
          }
          goto code_r0x000100260325;
        }
      }
      if (plVar20 != (longlong *)0x0) {
        if (*plVar20 != 0) {
          FUN_10023c680(plVar20,0);
          func_0x0001003afc60(*plVar20);
          *plVar20 = 0;
          plVar20[2] = 0;
        }
        func_0x0001003afc60(plVar20);
      }
      return 0;
    }
  }
  else {
    uVar9 = (bVar1 & 0x7f) - 1;
    if (bVar1 < 0x81) {
      if (uVar9 == 0xffffffff) {
        if (param_3 != '\0') {
          return 0;
        }
        if (param_1 != (int *)0x0) {
          *param_1 = 1;
          param_1[2] = 0;
          param_1[3] = 0;
          *param_2 = (longlong)pbStack_58;
          return 1;
        }
      }
      else if (param_1 != (int *)0x0) {
        *param_1 = 3;
        param_1[2] = uVar9;
      }
    }
    else {
      bVar5 = *pbStack_58;
      pbStack_58 = pbVar11 + 2;
      if (bVar5 - 1 == -1) {
        return 0;
      }
      if (param_1 != (int *)0x0) {
        *param_1 = 4;
        param_1[2] = (bVar5 - 1) * 0x10000 | uVar9;
        *param_2 = (longlong)pbStack_58;
        return 1;
      }
    }
  }
code_r0x000100260325:
  *param_2 = (longlong)pbStack_58;
  return 1;
}

