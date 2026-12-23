// requested: find_error
// resolved: find_error @ 1001eda60


/* WARNING: Type propagation algorithm not settling */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

char * find_error(char *param_1,uint param_2,int *param_3)

{
  undefined8 uVar1;
  bool bVar2;
  char cVar3;
  uint uVar4;
  int iVar5;
  char *pcVar6;
  char *pcVar7;
  int iVar8;
  undefined8 uVar9;
  longlong lVar10;
  char *pcVar11;
  bool bVar12;
  char *pcStack_68;
  char *pcStack_60;
  char *pcStack_58;
  ulonglong uStack_50;
  undefined8 uStack_48;
  
                    /* 0x1eda60  445  find_error */
  uVar1 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  lVar10 = (ulonglong)((byte)param_2 & 1) * 0x20000 + -0x10000;
  pcVar11 = param_1 + lVar10;
  if (((param_2 >> 0xb & 1) == 0) ||
     (cVar3 = (*_callui)(9,0,&pcStack_60,&pcStack_68), cVar3 == '\0')) {
    pcVar7 = (char *)0xffffffffffffffff;
    bVar2 = false;
  }
  else {
    pcVar7 = pcStack_60;
    param_1 = pcStack_68;
    if ((param_2 & 1) != 0) {
      pcVar7 = pcStack_68;
      param_1 = pcStack_60;
    }
    bVar2 = true;
  }
  if ((param_2 & 0x10) != 0) goto code_r0x0001001e8e07;
  (*_callui)(0x19);
  do {
    if (((param_2 & 0x10) == 0) && (cVar3 = (*_callui)(0x1b), cVar3 != '\0')) {
      return (char *)0xffffffffffffffff;
    }
code_r0x0001001e8e07:
    if ((param_2 & 1) == 0) {
      param_1 = (char *)FUN_100075170(uVar1,param_1);
    }
    else {
      param_1 = (char *)FUN_100073bc0();
    }
    if (param_1 == (char *)0xffffffffffffffff) {
      return (char *)0xffffffffffffffff;
    }
    if (bVar2) {
      if ((param_2 & 1) == 0) {
        bVar12 = param_1 < pcVar7;
      }
      else {
        bVar12 = pcVar7 <= param_1;
      }
      if (bVar12) {
        return (char *)0xffffffffffffffff;
      }
    }
    if ((param_2 & 0x20) == 0) {
      if ((param_2 & 1) == 0) {
        if (param_1 <= pcVar11) goto code_r0x0001001e8e68;
      }
      else if (pcVar11 <= param_1) {
code_r0x0001001e8e68:
        show_auto(param_1,0);
        pcVar11 = pcVar11 + lVar10;
      }
    }
    cVar3 = FUN_100070960(uVar1,param_1);
    if (cVar3 != '\0') goto code_r0x0001001e8f21;
    if ((param_2 & 1) == 0) {
      if (param_1 != (char *)0x0) {
        pcVar6 = param_1 + -1;
        uVar9 = 0x14;
        param_1 = (char *)0x0;
        goto code_r0x0001001e8ec8;
      }
      param_1 = (char *)0xffffffffffffffff;
    }
    else if (param_1 == (char *)0xffffffffffffffff) {
      param_1 = (char *)0xffffffffffffffff;
    }
    else {
      param_1 = param_1 + 1;
      pcVar6 = (char *)~(ulonglong)param_1;
      uVar9 = 4;
code_r0x0001001e8ec8:
      param_1 = (char *)FUN_1001ec0b0(param_1,pcVar6,0,uVar9);
    }
    if (param_1 == (char *)0xffffffffffffffff) {
      return (char *)0xffffffffffffffff;
    }
    if (bVar2) {
      if ((param_2 & 1) == 0) {
        bVar12 = param_1 < pcVar7;
      }
      else {
        bVar12 = pcVar7 <= param_1;
      }
      if (bVar12) {
        return (char *)0xffffffffffffffff;
      }
    }
    uVar4 = FUN_10006d8f0(uVar1,param_1);
    if ((uVar4 & 0x600) != 0x200) {
code_r0x0001001e8f21:
      pcStack_58 = (char *)0x0;
      uStack_50 = 0;
      uStack_48 = 0;
      cVar3 = generate_disasm_line(&pcStack_58,param_1);
      if (cVar3 == '\0') {
        if (pcStack_58 != (char *)0x0) {
          uStack_50 = 0;
          func_0x0001003afc60();
        }
      }
      else if (uStack_50 < 2) {
        if (pcStack_58 != (char *)0x0) {
          uStack_50 = 0;
          func_0x0001003afc60();
        }
      }
      else {
        iVar8 = -1;
        pcStack_68 = pcStack_58;
        iVar5 = get_utf8_char(&pcStack_68);
        while ((iVar5 != 0 && (iVar5 != -1))) {
          while( true ) {
            if (*pcStack_68 == '\x01') {
              switch((int)pcStack_68[1]) {
              case 0x12:
                if (param_3 != (int *)0x0) {
                  *param_3 = iVar8;
                }
                if (pcStack_58 != (char *)0x0) {
                  uStack_50 = 0;
                  func_0x0001003afc60();
                }
                return param_1;
              case 0x29:
              case 0x2a:
              case 0x2b:
              case 0x2c:
              case 0x2d:
              case 0x2e:
              case 0x2f:
              case 0x30:
                iVar8 = pcStack_68[1] + -0x29;
              }
            }
            pcVar6 = (char *)func_0x0001000a0240();
            if (pcVar6 == pcStack_68) break;
            pcStack_68 = pcVar6;
          }
          iVar5 = get_utf8_char(&pcStack_68);
        }
        if (pcStack_58 != (char *)0x0) {
          uStack_50 = 0;
          func_0x0001003afc60();
        }
      }
    }
  } while( true );
}

