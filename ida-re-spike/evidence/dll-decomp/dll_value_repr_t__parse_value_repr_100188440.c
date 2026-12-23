// requested: value_repr_t__parse_value_repr
// resolved: value_repr_t__parse_value_repr @ 100188440


char value_repr_t__parse_value_repr(ulonglong *param_1,undefined8 *param_2,byte param_3)

{
  undefined8 uVar1;
  char cVar2;
  int iVar3;
  ulonglong uVar4;
  ulonglong uVar5;
  longlong lVar6;
  undefined4 uVar7;
  char cVar8;
  char *pcVar9;
  longlong lVar10;
  char *pcVar11;
  longlong *plVar12;
  ulonglong uVar13;
  char *pcStack_48;
  ulonglong uStack_40;
  ulonglong uStack_38;
  
                    /* 0x188440  1853  value_repr_t__parse_value_repr */
  uVar1 = uRam0000000101fddb40;
  pcStack_48 = (char *)0x0;
  uStack_40 = 0;
  uStack_38 = 0;
  uVar13 = param_2[1];
  if (uVar13 != 0) {
    pcStack_48 = (char *)qalloc_or_throw(uVar13);
    uStack_38 = uVar13;
    func_0x0001015f0de4(pcStack_48,*param_2,uVar13);
    uStack_40 = uVar13;
  }
  if (1 < uStack_40) {
    pcVar9 = pcStack_48 + (uStack_40 - 1);
    do {
      pcVar11 = pcVar9;
      if (pcVar11 <= pcStack_48) break;
      pcVar9 = pcVar11 + -1;
    } while (pcVar11[-1] == ' ');
    lVar10 = (longlong)pcVar11 - (longlong)pcStack_48;
    if (lVar10 == 0) {
      if (pcStack_48 != (char *)0x0) {
        uStack_40 = 0;
        qfree(pcStack_48);
        pcStack_48 = (char *)0x0;
        uStack_38 = 0;
      }
    }
    else {
      uVar13 = lVar10 + 1;
      if (uStack_40 < uVar13) {
        if (uStack_38 < uVar13) {
          pcStack_48 = (char *)qvector_reserve(&pcStack_48,pcStack_48,uVar13,1);
        }
        func_0x0001015f0dcc(pcStack_48 + uStack_40,0,uVar13 - uStack_40);
code_r0x00010018855b:
        uStack_40 = uVar13;
      }
      else if ((uVar13 != uStack_40) && (uVar13 < uStack_40)) goto code_r0x00010018855b;
      pcStack_48[lVar10] = '\0';
    }
  }
  if (uStack_40 < 2) goto code_r0x00010018863f;
  pcVar11 = pcStack_48 + (uStack_40 - 1);
  pcVar9 = pcStack_48;
  if (pcVar11 <= pcStack_48) goto code_r0x00010018863f;
  do {
    if (*pcVar9 != ' ') break;
    pcVar9 = pcVar9 + 1;
  } while (pcVar9 < pcVar11);
  if (pcVar9 <= pcStack_48) goto code_r0x00010018863f;
  lVar10 = (longlong)pcVar11 - (longlong)pcVar9;
  uVar13 = lVar10 + 1;
  func_0x0001015f0dc6(pcStack_48,pcVar9,uVar13);
  if (lVar10 == 0) {
    if (pcStack_48 != (char *)0x0) {
      uStack_40 = 0;
      qfree(pcStack_48);
      pcStack_48 = (char *)0x0;
      uStack_38 = 0;
    }
    goto code_r0x00010018863f;
  }
  if (uStack_40 < uVar13) {
    if (uStack_38 < uVar13) {
      pcStack_48 = (char *)qvector_reserve(&pcStack_48,pcStack_48,uVar13,1);
    }
    func_0x0001015f0dcc(pcStack_48 + uStack_40,0,uVar13 - uStack_40);
code_r0x00010018862b:
    uStack_40 = uVar13;
  }
  else if ((uVar13 != uStack_40) && (uVar13 < uStack_40)) goto code_r0x00010018862b;
  pcStack_48[lVar10] = '\0';
code_r0x00010018863f:
  plVar12 = (longlong *)&UNK_10199eba0;
  pcVar9 = pcStack_48;
  uVar13 = uStack_40;
  do {
    uVar4 = plVar12[1];
    lVar10 = *plVar12;
    if (uVar4 == 0) {
      pcVar11 = "";
      if (uVar13 != 0) {
        pcVar11 = pcVar9;
      }
      iVar3 = func_0x0001015f0e32(pcVar11,lVar10);
      if (iVar3 == 0) {
        uVar4 = plVar12[2];
        if (uVar4 != 0) {
          if ((uVar4 & 0xf) != 0) {
            *param_1 = (*param_1 ^ uVar4) & 0xfffffffffffffbf0 ^ uVar4 & 0xfffffffffffffbff;
          }
          *param_1 = *param_1 | uVar4 & 0xfffffffffffffff0;
          if (plVar12[2] == 9) {
            cVar2 = getinf_flag(3,4);
            uVar7 = 2;
            if (cVar2 != '\0') {
              uVar7 = 9;
            }
            *(undefined4 *)(param_1 + 4) = uVar7;
            param_1[2] = 0;
            param_1[1] = 0xffffffffffffffff;
            param_1[3] = 0;
            cVar2 = '\x01';
            pcVar9 = pcStack_48;
          }
          else {
            cVar2 = '\x01';
          }
code_r0x000100188787:
          cVar8 = '\0';
          if ((param_3 & 0xf) < 10) {
            if ((*param_1 & 0xf) != 10) {
              cVar8 = cVar2;
            }
            cVar2 = cVar8;
          }
          else if ((param_3 & 0x3f) == 0x2d) {
            switch((uint)*param_1 & 0xf) {
            case 0:
            case 1:
            case 2:
            case 3:
            case 4:
            case 6:
              break;
            default:
              cVar2 = '\0';
            }
            if ((*param_1 & 0xfffffffffffff0f0) == 0) {
              cVar8 = cVar2;
            }
            cVar2 = cVar8;
          }
          else if ((((param_3 & 0x3f) - 0xd & 0xef) == 0) && (((uint)*param_1 >> 0xc & 1) != 0)) {
            cVar2 = cVar8;
          }
          goto code_r0x000100188699;
        }
      }
    }
    else if (lVar10 == 0) {
code_r0x000100188719:
      lVar10 = plVar12[1];
      if ((uVar13 != 0) || (pcVar11 = (char *)0x101fdda60, lVar10 != 0)) {
        pcVar11 = pcVar9 + lVar10;
      }
      if (*pcVar11 == '(') {
        lVar6 = uVar13 - 1;
        if (uVar13 == 0) {
          lVar6 = 0;
        }
        if (lVar6 != 0) {
          if (pcVar9[lVar6 + -1] == ')') {
            cVar2 = FUN_100186940(uVar1,param_1,&pcStack_48,plVar12[2],lVar10);
            pcVar9 = pcStack_48;
            if (cVar2 != '\0') goto code_r0x000100188787;
            break;
          }
        }
      }
    }
    else {
      if (uVar4 == 0xffffffffffffffff) {
        uVar4 = func_0x0001015f0e20(lVar10);
        if (uVar4 == 0) goto code_r0x000100188719;
      }
      uVar5 = uVar13 - 1;
      if (uVar13 == 0) {
        uVar5 = 0;
      }
      if (uVar4 <= uVar5) {
        iVar3 = strncmp(pcVar9,lVar10);
        pcVar9 = pcStack_48;
        uVar13 = uStack_40;
        if (iVar3 == 0) goto code_r0x000100188719;
      }
    }
    plVar12 = plVar12 + 3;
  } while (plVar12 != (longlong *)&UNK_10199edb0);
  cVar2 = '\0';
code_r0x000100188699:
  if (pcVar9 != (char *)0x0) {
    uStack_40 = 0;
    qfree(pcVar9);
  }
  return cVar2;
}

