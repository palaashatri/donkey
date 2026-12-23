// requested: code_highlight_block
// resolved: code_highlight_block @ 10035ef90


void code_highlight_block(longlong param_1,longlong *param_2,undefined8 *param_3)

{
  undefined8 *puVar1;
  char cVar2;
  uint uVar3;
  int iVar4;
  undefined4 uVar5;
  undefined4 uVar6;
  undefined4 uVar7;
  longlong lVar8;
  char *pcVar9;
  char *pcVar10;
  char *pcVar11;
  undefined8 *puVar12;
  int iVar13;
  char *pcVar14;
  undefined *puVar15;
  undefined *puVar16;
  longlong *plVar17;
  int aiStackX_20 [2];
  char *pcStack_a8;
  char *pcStack_a0;
  char *pcStack_98;
  undefined *puStack_90;
  char *pcStack_88;
  undefined8 uStack_80;
  char *pcStack_78;
  undefined4 auStack_70 [2];
  char *pcStack_68;
  char *pcStack_60;
  char *pcStack_58;
  char *pcStack_50;
  char *pcStack_48;
  char *pcStack_40;
  
  pcStack_a8 = (char *)*param_3;
  pcStack_58 = pcStack_a8 + param_3[1];
  if (pcStack_a8 == (char *)0x0) {
    return;
  }
  pcStack_50 = pcStack_a8;
  (**(code **)(*param_2 + 0x20))(param_2,0);
  *(char **)(param_1 + 0xa0) = pcStack_a8;
  *(char **)(param_1 + 0xa8) = pcStack_a8;
  uVar3 = (**(code **)(*param_2 + 0x10))(param_2);
  if ((int)uVar3 < 1) {
    *(undefined4 *)(param_1 + 0xb0) = 0;
  }
  else {
    if ((uVar3 & 0xf) != 0) {
      FUN_10035e3d0(param_1,param_2,(uVar3 & 0xf) - 1,&pcStack_a8);
    }
    if ((uVar3 & 0x10) != 0) {
      pcStack_a8 = (char *)func_0x0001015f0dd2(pcStack_a8,0);
      FUN_10035de80(param_1,param_2,pcStack_a8,*(undefined4 *)(param_1 + 0x80));
      if (pcStack_a8[-1] == *(char *)(param_1 + 0xb8)) {
        (**(code **)(*param_2 + 0x20))(param_2,0x10);
        *(undefined4 *)(param_1 + 0xb0) = *(undefined4 *)(param_1 + 0x80);
      }
      else {
        *(undefined4 *)(param_1 + 0xb0) = *(undefined4 *)(param_1 + 0x74);
      }
    }
  }
code_r0x00010035e5b0:
  do {
    while( true ) {
      pcVar14 = (char *)0x0;
      pcStack_98 = pcStack_a8;
      uVar3 = get_utf8_char(&pcStack_98);
      if (((0x7f < uVar3) || ((char)uVar3 < '\0')) || (iVar4 = isspace(uVar3 & 0xff), iVar4 == 0))
      break;
      iVar4 = get_utf8_char(&pcStack_a8);
      if (iVar4 == -1) {
        pcStack_a8 = pcStack_a8 + 1;
      }
    }
    if (uVar3 == 0) {
      pcVar14 = pcStack_a8;
      if (pcStack_a8 == *(char **)(param_1 + 0xa8)) {
        return;
      }
code_r0x00010035ee80:
      FUN_10035de80(param_1,param_2,pcVar14,*(undefined4 *)(param_1 + 0xb0));
      return;
    }
    pcStack_40 = pcStack_a8;
    pcVar9 = pcStack_a8;
    if (*(longlong *)(param_1 + 0x60) != 0) {
      pcVar10 = pcVar14;
      pcVar11 = pcVar14;
      do {
        lVar8 = *(longlong *)(param_1 + 0x58);
        if (1 < *(ulonglong *)(pcVar10 + lVar8 + 8)) {
          iVar4 = strncmp(pcVar9,*(undefined8 *)(pcVar10 + lVar8),
                          *(ulonglong *)(pcVar10 + lVar8 + 8) - 1);
          if (iVar4 == 0) {
            FUN_10035de80(param_1,param_2,pcStack_a8,*(undefined4 *)(param_1 + 0xb0));
            pcVar9 = (char *)(*(longlong *)(pcVar10 + lVar8 + 8) + -1);
            if (*(longlong *)(pcVar10 + lVar8 + 8) == 0) {
              pcVar9 = pcVar14;
            }
            pcStack_a8 = pcStack_a8 + (longlong)pcVar9;
            FUN_10035e3d0(param_1,param_2,pcVar11,&pcStack_a8);
            pcVar9 = pcStack_a8;
            break;
          }
          pcVar9 = pcStack_a8;
        }
        uVar3 = (int)pcVar11 + 1;
        pcVar11 = (char *)(ulonglong)uVar3;
        pcVar10 = pcVar10 + 0x30;
      } while ((ulonglong)(longlong)(int)uVar3 < *(ulonglong *)(param_1 + 0x60));
    }
    pcStack_78 = pcVar9;
    iVar4 = get_utf8_char(&pcStack_78);
    pcVar9 = pcStack_a8;
    if (iVar4 == *(char *)(param_1 + 0xb9)) {
      pcVar10 = *(char **)(param_1 + 0xa8);
      if (pcVar10 != (char *)*param_3) {
        for (; pcVar10 != pcVar9; pcVar10 = pcVar10 + 1) {
          if ((*pcVar10 < '\0') || (iVar4 = isspace(*pcVar10), iVar4 == 0))
          goto code_r0x00010035e7b9;
        }
      }
      pcVar14 = pcStack_a8;
      uVar7 = *(undefined4 *)(param_1 + 0xb0);
      if (*(char **)(param_1 + 0xa8) < pcStack_a8) {
        uVar5 = FUN_10035eeb0(*(undefined8 *)(param_1 + 0xa0));
        uVar6 = FUN_10035eeb0(*(undefined8 *)(param_1 + 0xa8),pcVar14);
        (**(code **)(*param_2 + 8))(param_2,uVar5,uVar6,uVar7);
        *(char **)(param_1 + 0xa8) = pcVar14;
      }
      pcStack_a8 = (char *)func_0x0001015f0dd2(pcStack_a8,0);
      FUN_10035de80(param_1,param_2,pcStack_a8,*(undefined4 *)(param_1 + 0x80));
      if (pcStack_a8[-1] == *(char *)(param_1 + 0xb8)) {
        (**(code **)(*param_2 + 0x20))(param_2);
        *(undefined4 *)(param_1 + 0xb0) = *(undefined4 *)(param_1 + 0x80);
      }
      else {
        *(undefined4 *)(param_1 + 0xb0) = *(undefined4 *)(param_1 + 0x74);
      }
      goto code_r0x00010035e5b0;
    }
code_r0x00010035e7b9:
    pcStack_60 = pcStack_a8;
    iVar4 = get_utf8_char(&pcStack_60);
    pcVar9 = pcStack_a8;
    if ((iVar4 != *(char *)(param_1 + 0xb6)) && (iVar4 != *(char *)(param_1 + 0xb4))) {
      if ((*(ulonglong *)(param_1 + 0x48) < 2) ||
         (iVar4 = strncmp(pcStack_a8,*(undefined8 *)(param_1 + 0x40),
                          *(ulonglong *)(param_1 + 0x48) - 1), iVar4 != 0)) {
        pcVar9 = pcStack_a8;
        pcStack_68 = pcStack_a8;
        iVar4 = get_utf8_char(&pcStack_68);
        if ((iVar4 - 0x41U < 0x3a) &&
           ((0x3ffffff43ffffffU >> ((ulonglong)(iVar4 - 0x41U) & 0x3f) & 1) != 0)) {
code_r0x00010035e870:
          do {
            pcVar14 = pcStack_68;
            iVar4 = get_utf8_char(&pcStack_68);
            if (iVar4 - 0x41U < 0x3a) {
              if ((0x3ffffff43ffffffU >> ((ulonglong)(iVar4 - 0x41U) & 0x3f) & 1) != 0)
              goto code_r0x00010035e870;
            }
          } while (iVar4 - 0x30U < 10);
          pcVar14 = pcVar14 + -(longlong)pcVar9;
        }
        pcStack_98 = pcVar14;
        if (pcVar14 != (char *)0x0) {
          puStack_90 = (undefined *)0x0;
          pcStack_88 = (char *)0x0;
          uStack_80 = 0;
          pcVar9 = pcVar14 + 1;
          if (pcVar9 != (char *)0x0) {
            puStack_90 = (undefined *)qvector_reserve(&puStack_90,0,pcVar9,1);
            func_0x0001015f0dcc(pcStack_88 + (longlong)puStack_90,0,
                                (longlong)pcVar9 - (longlong)pcStack_88);
            pcStack_88 = pcVar9;
          }
          puStack_90[(longlong)pcVar14] = 0;
          qstrncpy(puStack_90,pcStack_a8,pcVar9);
          aiStackX_20[0] = *(int *)(param_1 + 0xb0);
          pcStack_78 = (char *)CONCAT44(pcStack_78._4_4_,aiStackX_20[0]);
          puVar12 = *(undefined8 **)(param_1 + 0x88);
          puVar1 = puVar12 + *(longlong *)(param_1 + 0x90);
          if (puVar12 != puVar1) {
            do {
              cVar2 = (**(code **)(*(longlong *)*puVar12 + 0x10))
                                ((longlong *)*puVar12,aiStackX_20,&puStack_90);
              if (cVar2 != '\0') break;
              puVar12 = puVar12 + 1;
            } while (puVar12 != puVar1);
            pcStack_78 = (char *)CONCAT44(pcStack_78._4_4_,aiStackX_20[0]);
          }
          puVar15 = puStack_90;
          iVar4 = aiStackX_20[0];
          if (*(int *)(param_1 + 0xb0) == aiStackX_20[0]) {
            iVar13 = 0;
            if (*(longlong *)(param_1 + 0x30) != 0) {
              plVar17 = *(longlong **)(param_1 + 0x28);
              do {
                puVar16 = &UNK_10198c24b;
                if (pcStack_88 != (char *)0x0) {
                  puVar16 = puVar15;
                }
                puVar12 = (undefined8 *)*plVar17;
                puVar1 = puVar12 + plVar17[1];
                for (; puVar12 != puVar1; puVar12 = puVar12 + 1) {
                  iVar4 = func_0x0001015f0e32(puVar16,*puVar12);
                  if (iVar4 == 0) {
                    iVar4 = (int)plVar17[3];
                    aiStackX_20[0] = iVar4;
                    goto code_r0x00010035e9c0;
                  }
                }
                iVar13 = iVar13 + 1;
                plVar17 = plVar17 + 4;
              } while ((ulonglong)(longlong)iVar13 < *(ulonglong *)(param_1 + 0x30));
              iVar4 = (int)pcStack_78;
            }
code_r0x00010035e9c0:
            pcVar14 = pcStack_98;
          }
          pcVar9 = pcStack_a8;
          iVar13 = *(int *)(param_1 + 0xb0);
          if (iVar13 != iVar4) {
            pcVar10 = *(char **)(param_1 + 0xa8);
            if (*(char **)(param_1 + 0xa8) < pcStack_a8) {
              uVar7 = FUN_10035eeb0(*(undefined8 *)(param_1 + 0xa0));
              uVar5 = FUN_10035eeb0(*(undefined8 *)(param_1 + 0xa8),pcVar9);
              (**(code **)(*param_2 + 8))(param_2,uVar7,uVar5,iVar13);
              *(char **)(param_1 + 0xa8) = pcVar9;
              pcVar10 = pcVar9;
              puVar15 = puStack_90;
              iVar4 = aiStackX_20[0];
            }
            pcVar14 = pcStack_a8 + (longlong)pcVar14;
            pcStack_a8 = pcVar14;
            if (pcVar10 < pcVar14) {
              uVar7 = FUN_10035eeb0(*(undefined8 *)(param_1 + 0xa0));
              uVar5 = FUN_10035eeb0(*(undefined8 *)(param_1 + 0xa8),pcVar14);
              (**(code **)(*param_2 + 8))(param_2,uVar7,uVar5,iVar4);
              *(char **)(param_1 + 0xa8) = pcVar14;
              puVar15 = puStack_90;
            }
            if (puVar15 != (undefined *)0x0) {
              pcStack_88 = (char *)0x0;
              func_0x0001003afc60(puVar15);
              puStack_90 = (undefined *)0x0;
              uStack_80 = 0;
            }
            goto code_r0x00010035e5b0;
          }
          if (puVar15 != (undefined *)0x0) {
            pcStack_88 = (char *)0x0;
            func_0x0001003afc60(puVar15);
            puStack_90 = (undefined *)0x0;
            uStack_80 = 0;
          }
        }
        lVar8 = FUN_10035df90(pcStack_50,pcStack_58,pcStack_a8);
        pcVar14 = pcStack_a8;
        if (lVar8 == 0) {
          puVar12 = *(undefined8 **)(param_1 + 0x88);
          puVar1 = puVar12 + *(longlong *)(param_1 + 0x90);
          for (; puVar12 != puVar1; puVar12 = puVar12 + 1) {
            lVar8 = (**(code **)(*(longlong *)*puVar12 + 8))
                              ((longlong *)*puVar12,auStack_70,pcStack_a8);
            pcVar14 = pcStack_a8;
            if (0 < lVar8) {
              uVar7 = *(undefined4 *)(param_1 + 0xb0);
              if (*(char **)(param_1 + 0xa8) < pcStack_a8) {
                uVar5 = FUN_10035eeb0(*(undefined8 *)(param_1 + 0xa0));
                uVar6 = FUN_10035eeb0(*(undefined8 *)(param_1 + 0xa8),pcVar14);
                (**(code **)(*param_2 + 8))(param_2,uVar5,uVar6,uVar7);
                *(char **)(param_1 + 0xa8) = pcVar14;
              }
              skip_utf8(&pcStack_a8,lVar8);
              uVar7 = auStack_70[0];
              pcVar14 = pcStack_a8;
              if (*(char **)(param_1 + 0xa8) < pcStack_a8) {
                uVar5 = FUN_10035eeb0(*(undefined8 *)(param_1 + 0xa0));
                uVar6 = FUN_10035eeb0(*(undefined8 *)(param_1 + 0xa8),pcVar14);
                (**(code **)(*param_2 + 8))(param_2,uVar5,uVar6,uVar7);
                *(char **)(param_1 + 0xa8) = pcVar14;
              }
              *(undefined4 *)(param_1 + 0xb0) = *(undefined4 *)(param_1 + 0x74);
            }
          }
          if (pcStack_98 == (char *)0x0) {
            while( true ) {
              pcStack_48 = pcStack_a8;
              iVar4 = get_utf8_char(&pcStack_48);
              if ((((0x19 < iVar4 - 0x61U) && (0x19 < iVar4 - 0x41U)) && (9 < iVar4 - 0x30U)) &&
                 (iVar4 != 0x2e)) break;
              iVar4 = get_utf8_char(&pcStack_a8);
              if (iVar4 == -1) {
                pcStack_a8 = pcStack_a8 + 1;
              }
            }
          }
          else {
            pcStack_a8 = pcStack_a8 + (longlong)pcStack_98;
          }
          if ((pcStack_40 == pcStack_a8) && (iVar4 = get_utf8_char(&pcStack_a8), iVar4 == -1)) {
            pcStack_a8 = pcStack_a8 + 1;
          }
        }
        else {
          uVar7 = *(undefined4 *)(param_1 + 0xb0);
          if (*(char **)(param_1 + 0xa8) < pcStack_a8) {
            uVar5 = FUN_10035eeb0(*(undefined8 *)(param_1 + 0xa0));
            uVar6 = FUN_10035eeb0(*(undefined8 *)(param_1 + 0xa8),pcVar14);
            (**(code **)(*param_2 + 8))(param_2,uVar5,uVar6,uVar7);
            *(char **)(param_1 + 0xa8) = pcVar14;
          }
          skip_utf8(&pcStack_a8,lVar8);
          pcVar14 = pcStack_a8;
          if (*(char **)(param_1 + 0xa8) < pcStack_a8) {
            uVar7 = FUN_10035eeb0(*(undefined8 *)(param_1 + 0xa0));
            uVar5 = FUN_10035eeb0(*(undefined8 *)(param_1 + 0xa8),pcVar14);
            (**(code **)(*param_2 + 8))(param_2,uVar7,uVar5,7);
            *(char **)(param_1 + 0xa8) = pcVar14;
          }
        }
        goto code_r0x00010035e5b0;
      }
      FUN_10035de80(param_1,param_2,pcStack_a8,*(undefined4 *)(param_1 + 0xb0));
      pcStack_a8 = (char *)func_0x0001015f0dd2(pcStack_a8,0);
      FUN_10035de80(param_1,param_2,pcStack_a8,*(undefined4 *)(param_1 + 0x78));
      *(undefined4 *)(param_1 + 0xb0) = *(undefined4 *)(param_1 + 0x74);
      goto code_r0x00010035e5b0;
    }
    *(char *)(param_1 + 0x70) = (char)iVar4;
    uVar7 = *(undefined4 *)(param_1 + 0xb0);
    if (*(char **)(param_1 + 0xa8) < pcStack_a8) {
      uVar5 = FUN_10035eeb0(*(undefined8 *)(param_1 + 0xa0));
      uVar6 = FUN_10035eeb0(*(undefined8 *)(param_1 + 0xa8),pcVar9);
      (**(code **)(*param_2 + 8))(param_2,uVar5,uVar6,uVar7);
      *(char **)(param_1 + 0xa8) = pcVar9;
    }
    iVar4 = get_utf8_char(&pcStack_a8);
    if (iVar4 == -1) {
      pcStack_a8 = pcStack_a8 + 1;
    }
    cVar2 = *(char *)(param_1 + 0x70);
    pcStack_a0 = pcStack_a8;
code_r0x00010035edf0:
    do {
      pcVar14 = pcStack_a0;
      iVar4 = get_utf8_char(&pcStack_a0);
      if (iVar4 == -1) {
        iVar4 = (int)*pcStack_a0;
        pcStack_a0 = pcStack_a0 + 1;
      }
      pcVar9 = pcStack_a0;
      if (iVar4 == 0) {
code_r0x00010035ee45:
        goto code_r0x00010035ee80;
      }
      if (iVar4 == *(char *)(param_1 + 0xb8)) {
        iVar4 = get_utf8_char(&pcStack_a0);
        if (iVar4 == -1) {
          iVar4 = (int)*pcStack_a0;
          pcStack_a0 = pcStack_a0 + 1;
        }
        pcVar14 = pcVar9;
        if (iVar4 == 0) goto code_r0x00010035ee45;
        goto code_r0x00010035edf0;
      }
    } while (iVar4 != cVar2);
    FUN_10035de80(param_1,param_2,pcStack_a0,*(undefined4 *)(param_1 + 0x7c));
    pcStack_a8 = pcStack_a0;
    if (pcStack_a0 == (char *)0x0) {
      return;
    }
  } while( true );
}

