// requested: demangle_name
// resolved: demangle_name @ 100319160


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

ulonglong demangle_name(longlong *param_1,char *param_2,uint param_3,int param_4)

{
  undefined8 *puVar1;
  undefined8 uVar2;
  ulonglong uVar3;
  code *pcVar4;
  char cVar5;
  short sVar6;
  int iVar7;
  uint uVar8;
  longlong lVar9;
  char *pcVar10;
  undefined *puVar11;
  longlong lVar12;
  uint uVar13;
  char *pcVar14;
  undefined8 uVar15;
  ulonglong uVar16;
  undefined *puVar17;
  bool bVar18;
  undefined *puStack_98;
  ulonglong uStack_90;
  ulonglong uStack_88;
  undefined *puStack_80;
  ulonglong uStack_78;
  ulonglong uStack_70;
  uint uStack_68;
  longlong lStack_60;
  longlong lStack_58;
  longlong lStack_50;
  uint auStack_48 [2];
  undefined8 uStack_40;
  
                    /* 0x319160  322  demangle_name */
  lStack_60 = 0;
  lStack_58 = 0;
  lStack_50 = 0;
  lVar9 = FUN_10004bce0(0x3e,auStack_48,&lStack_60,param_2,param_3,param_4);
  if (lVar9 == 1) {
    if (param_1 != (longlong *)0x0) {
      lVar9 = *param_1;
      lVar12 = param_1[2];
      *param_1 = lStack_60;
      param_1[1] = lStack_58;
      param_1[2] = lStack_50;
      lStack_60 = lVar9;
      lStack_50 = lVar12;
    }
    if (lStack_60 != 0) {
      lStack_58 = 0;
      func_0x0001003afc60(lStack_60);
    }
    return (ulonglong)auStack_48[0];
  }
  if ((param_2 == (char *)0x0) || (*param_2 == '\0')) {
    if (lStack_60 != 0) {
      lStack_58 = 0;
      func_0x0001003afc60();
    }
    return 0xfffffffd;
  }
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x600);
  pcVar14 = (char *)(puVar1 + 1);
  pcVar10 = (char *)qstpncpy(pcVar14,param_2,0x8000);
  pcVar10[1] = '\0';
  pcVar10[2] = '\0';
  pcVar10[3] = '\0';
  uVar13 = 0;
  uStack_68 = 0;
  lVar9 = get_ph();
  if ((*(int *)(lVar9 + 4) == 0xf) && (*pcVar14 == '.')) {
    pcVar14 = (char *)((longlong)puVar1 + 9);
    uVar13 = 1;
    uStack_68 = 1;
  }
  if ((*pcVar14 == 'j') && (pcVar14[1] == '_')) {
    pcVar14 = pcVar14 + 2;
    uVar13 = uVar13 | 2;
    uStack_68 = uVar13;
  }
  if ((pcVar14 + 3 < pcVar10) &&
     (iVar7 = func_0x0001015f0e32(pcVar10 + -3,&UNK_1019bcf2c), iVar7 == 0)) {
    pcVar10[-3] = '\0';
    uStack_68 = uVar13 | 4;
  }
  uVar13 = param_3 & 0x70000000;
  if (uVar13 == 0x70000000) {
    if (lStack_60 != 0) {
      lStack_58 = 0;
      func_0x0001003afc60();
    }
    return 0xfffffffa;
  }
  uVar2 = *puVar1;
  uStack_40 = uVar2;
  qmutex_lock(uVar2);
  if (uVar13 == 0) {
    if (param_4 == 0) {
code_r0x000100319469:
      if (*pcVar14 == '_') {
        if ((pcVar14[1] == 'T') || ((pcVar14[1] == '_' && (pcVar14[2] == 'T')))) {
          uVar13 = 0x40000000;
          goto joined_r0x00010031959c;
        }
code_r0x0001003194b3:
        uVar13 = demangle(0,0,pcVar14,0);
      }
      else {
        if (((*pcVar14 - 0x2bU & 0xfd) != 0) || (pcVar14[1] != '[')) goto code_r0x0001003194b3;
        uVar16 = getinf(0x26);
        uVar13 = 0x50000000;
        if ((uVar16 & 4) != 0) {
          uVar13 = 0x60000000;
        }
      }
      if (uVar13 == 0x70000000) {
        sVar6 = getinf(5);
        if (((sVar6 == 0x12) || (sVar6 == 10)) || (sVar6 == 0x14)) {
          uVar13 = 0x50000000;
        }
        else {
          uVar8 = *(uint *)((longlong)puVar1 + 0x1000c);
          if (uVar8 == 0xffffffff) {
            puStack_98 = (undefined *)0x0;
            uStack_90 = 0;
            uStack_88 = 0;
            get_idasgn_desc(0,&puStack_98,0);
            puVar11 = puStack_98;
            puVar17 = &UNK_10198c24b;
            if (uStack_90 != 0) {
              puVar17 = puStack_98;
            }
            iVar7 = func_0x0001015f0e32(puVar17);
            uVar8 = (uint)(iVar7 == 0);
            *(uint *)((longlong)puVar1 + 0x1000c) = (uint)(iVar7 == 0);
            if (puVar11 != (undefined *)0x0) {
              uStack_90 = 0;
              func_0x0001003afc60(puVar11);
              puStack_98 = (undefined *)0x0;
              uStack_88 = 0;
              uVar8 = *(uint *)((longlong)puVar1 + 0x1000c);
            }
          }
          if (uVar8 == 0) {
            uVar13 = 0x10000000;
          }
        }
      }
      else if (uVar13 == 0) goto code_r0x0001003195a2;
      goto joined_r0x00010031959c;
    }
    uVar13 = getinf(0x39);
    switch(uVar13 & 0xf) {
    case 1:
      uVar13 = 0x10000000;
      uVar8 = 0x10000000;
      break;
    case 2:
    case 8:
      uVar13 = 0x20000000;
      uVar8 = 0x20000000;
      break;
    case 3:
      uVar13 = 0x30000000;
      uVar8 = 0x30000000;
      break;
    default:
      goto code_r0x000100319469;
    case 6:
      uVar16 = getinf(0x26);
      uVar13 = 0x50000000;
      if ((uVar16 & 4) != 0) {
        uVar13 = 0x60000000;
      }
      if ((*pcVar14 == '_') && ((pcVar14[1] == 'T' || ((pcVar14[1] == '_' && (pcVar14[2] == 'T')))))
         ) {
        uVar13 = 0x40000000;
      }
      goto code_r0x000100319436;
    case 7:
      uVar13 = 0x70000000;
      iVar7 = *(int *)(lVar9 + 4);
      uVar8 = 0x70000000;
      goto code_r0x000100319383;
    }
code_r0x00010031944c:
    if ((uVar8 == 0x20000000) && (*pcVar14 == '_')) {
      bVar18 = pcVar14[1] == 'T';
code_r0x0001003193b5:
      if (bVar18) goto code_r0x0001003193cf;
    }
    cVar5 = qgetenv(&UNK_1019bcf58,0);
    if (cVar5 == '\0') {
      uVar13 = uVar13 & 0x8fffffff;
    }
  }
  else {
joined_r0x00010031959c:
    if (param_4 == 0) {
code_r0x0001003195a2:
      if ((_debug & 0x400) != 0) {
        FUN_10004bc80(&UNK_1019bcf38,param_3,pcVar14,uVar13);
      }
      qmutex_unlock(uVar2);
      if (lStack_60 != 0) {
        lStack_58 = 0;
        func_0x0001003afc60();
      }
      return (ulonglong)uVar13;
    }
code_r0x000100319436:
    iVar7 = *(int *)(lVar9 + 4);
    uVar8 = uVar13 & 0x70000000;
    if (uVar8 < 0x50000000) goto code_r0x00010031944c;
code_r0x000100319383:
    if (((uVar8 == 0x60000000) && (iVar7 == 0)) &&
       (iVar7 = strncmp(pcVar14,&UNK_1019bcf28,3), iVar7 != 0)) {
      iVar7 = getinf();
      bVar18 = iVar7 == 0x19;
      goto code_r0x0001003193b5;
    }
  }
code_r0x0001003193cf:
  if (0 < param_4) {
    if (*(int *)(puVar1 + 0x2002) == 0) {
      if (((byte)param_3 & 7) == 7) {
        param_3 = param_3 & 0xfffffffb | 3;
      }
    }
    else if (*(int *)(puVar1 + 0x2002) == 2) {
      param_3 = param_3 & 0xfffffffd | 0x125;
    }
  }
  puVar11 = (undefined *)0x0;
  puStack_80 = (undefined *)0x0;
  uStack_78 = 0;
  uStack_70 = 0;
  if (((*pcVar14 - 0x2bU & 0xfd) == 0) && (pcVar14[1] == '[')) {
    if (param_4 == 2) {
      lVar9 = func_0x0001015f0e20(pcVar14);
      if (lVar9 == 0) {
        uStack_78 = 0;
        uVar13 = uVar13 | 1;
        goto code_r0x00010031988a;
      }
      uVar16 = lVar9 + 1;
      if (uVar16 != 0) {
        puVar11 = (undefined *)qvector_reserve(&puStack_80,0,uVar16,1);
        puStack_80 = puVar11;
      }
      uStack_78 = uVar16;
      func_0x0001015f0dc6(puVar11,pcVar14,lVar9);
      puStack_80[lVar9] = 0;
    }
    uVar13 = uVar13 | 1;
    puVar11 = puStack_80;
code_r0x00010031988a:
    if (uVar13 == 0xffffffff) {
      if (under_debugger == '\0') {
        interr(0x4c7);
        pcVar4 = (code *)swi(3);
        uVar16 = (*pcVar4)();
        return uVar16;
      }
      pcVar4 = (code *)swi(3);
      uVar16 = (*pcVar4)();
      return uVar16;
    }
  }
  else {
    lVar9 = 0;
    uVar15 = 0;
    switch(param_4) {
    case 0:
      if (under_debugger == '\0') {
        interr(0x4d1);
        pcVar4 = (code *)swi(3);
        uVar16 = (*pcVar4)();
        return uVar16;
      }
      pcVar4 = (code *)swi(3);
      uVar16 = (*pcVar4)();
      return uVar16;
    case 1:
      uVar15 = 0x7fffffff;
      break;
    case 2:
      lVar9 = (longlong)puVar1 + 0x800c;
      uVar15 = 0x8000;
      break;
    case -8:
      uVar15 = 0xfffffff8;
      break;
    case -4:
      uVar15 = 0xfffffffc;
      break;
    case -2:
      uVar15 = 0xfffffffe;
    }
    if ((_debug & 0x400) != 0) {
      FUN_10004bc80(&UNK_1019bcf68,uVar13 | param_3,pcVar14);
    }
    uVar13 = demangle(lVar9,uVar15,pcVar14,uVar13 | param_3);
    puVar11 = puStack_80;
    if ((int)uVar13 < 1) goto code_r0x00010031988a;
    if (lVar9 != 0) {
      lVar9 = (longlong)puVar1 + 0x800c;
      if ((lVar9 == 0) || (lVar12 = func_0x0001015f0e20(lVar9), lVar12 == 0)) {
        uStack_78 = 0;
      }
      else {
        uVar16 = lVar12 + 1;
        if (uStack_70 < uVar16) {
          puStack_80 = (undefined *)qvector_reserve(&puStack_80,puStack_80,uVar16,1);
        }
        uStack_78 = uVar16;
        func_0x0001015f0dc6(puStack_80,lVar9,lVar12);
        puStack_80[lVar12] = 0;
      }
      if (uStack_78 < 2) {
        if (under_debugger == '\0') {
          interr(0x4d2);
          pcVar4 = (code *)swi(3);
          uVar16 = (*pcVar4)();
          return uVar16;
        }
        pcVar4 = (code *)swi(3);
        uVar16 = (*pcVar4)();
        return uVar16;
      }
      puVar11 = puStack_80;
    }
  }
  uVar16 = uStack_78;
  if ((uVar13 & 0x70000000) == 0x50000000) {
    puVar17 = &UNK_10198c24b;
    if (uStack_78 != 0) {
      puVar17 = puVar11;
    }
    iVar7 = func_0x0001015f0e32(puVar17,pcVar14);
    if (iVar7 == 0) {
      uVar13 = 0xfffffffd;
    }
  }
  if ((uStack_68 & 4) != 0) {
    if ((int)uVar13 < 1) goto code_r0x00010031a124;
    if (param_4 == 2) {
      lVar9 = uVar16 - 1;
      if (uVar16 == 0) {
        lVar9 = 0;
      }
      uVar16 = lVar9 + 7;
      if (uStack_70 < uVar16) {
        puVar11 = (undefined *)qvector_reserve(&puStack_80,puVar11,uVar16,1);
        puStack_80 = puVar11;
      }
      puVar11[lVar9 + 6] = 0;
      uStack_78 = uVar16;
      func_0x0001015f0dc6(puStack_80 + lVar9,&UNK_1019bcf7c,6);
      uVar16 = uStack_78;
      puVar11 = puStack_80;
    }
    uVar13 = uVar13 & 0xfffffff0;
  }
  if ((int)uVar13 < 1) goto code_r0x00010031a124;
  puVar17 = puVar11;
  if (((_debug & 0x400) != 0) && (-1 < param_4)) {
    puStack_98 = (undefined *)0x0;
    uStack_90 = 0;
    uStack_88 = 0;
    if (param_4 == 2) {
      puVar17 = &UNK_10198c24b;
      if (uVar16 != 0) {
        puVar17 = puVar11;
      }
      FUN_10002cc20(&puStack_98,&UNK_1019bcf88,puVar17);
    }
    uVar16 = uStack_90;
    puVar11 = puStack_98;
    switch(uVar13 & 0xf) {
    case 0:
      puVar17 = &UNK_10199d928;
      break;
    case 1:
      goto code_r0x0001003199fd;
    case 2:
      puVar17 = &UNK_1019a5850;
      break;
    case 3:
      puVar17 = &UNK_1019a5860;
      break;
    case 4:
      puVar17 = &UNK_1019a5858;
      break;
    case 5:
      puVar17 = &UNK_1019a5868;
      break;
    case 6:
      puVar17 = &UNK_1019a5878;
      break;
    case 7:
      puVar17 = &UNK_1019bcf98;
      break;
    case 8:
      puVar17 = &UNK_1019bcfa0;
      break;
    case 9:
      puVar17 = &UNK_1019bcfa8;
      break;
    case 10:
      puVar17 = &UNK_1019bcfb8;
      break;
    default:
      puVar17 = &UNK_1019bcfdc;
      break;
    case 0xc:
      puVar17 = &UNK_1019bcfc8;
      break;
    case 0xe:
      puVar17 = &UNK_1019bcfd0;
    }
    lVar12 = func_0x0001015f0e20(puVar17);
    lVar9 = uVar16 - 1;
    if (uVar16 == 0) {
      lVar9 = 0;
    }
    uVar16 = lVar12 + lVar9 + 1;
    if (uStack_88 < uVar16) {
      puVar11 = (undefined *)qvector_reserve(&puStack_98,puVar11,uVar16,1);
      puStack_98 = puVar11;
    }
    puVar11[lVar12 + lVar9] = 0;
    uStack_90 = uVar16;
    func_0x0001015f0dc6(puStack_98 + lVar9,puVar17,lVar12);
code_r0x0001003199fd:
    if ((uVar13 & 0x10) != 0) {
      lVar9 = uStack_90 - 1;
      if (uStack_90 == 0) {
        lVar9 = 0;
      }
      uVar16 = lVar9 + 10;
      if (uStack_88 < uVar16) {
        puStack_98 = (undefined *)qvector_reserve(&puStack_98,puStack_98,uVar16,1);
      }
      puStack_98[lVar9 + 9] = 0;
      uStack_90 = uVar16;
      func_0x0001015f0dc6(puStack_98 + lVar9,&UNK_1019bcfe8,9);
    }
    uVar16 = uStack_90;
    puVar11 = puStack_98;
    uVar8 = uVar13 & 0xe0;
    if (uVar8 != 0) {
      if (uVar8 == 0x20) {
        puVar17 = &UNK_1019bcff8;
      }
      else if (uVar8 == 0x40) {
        puVar17 = &UNK_1019bd000;
      }
      else if (uVar8 == 0x60) {
        puVar17 = &UNK_1019bd010;
      }
      else if (uVar8 == 0x80) {
        puVar17 = &UNK_1019bd020;
      }
      else {
        puVar17 = &UNK_1019bd028;
      }
      lVar12 = func_0x0001015f0e20(puVar17);
      lVar9 = uVar16 - 1;
      if (uVar16 == 0) {
        lVar9 = 0;
      }
      uVar16 = lVar9 + lVar12 + 1;
      if (uStack_88 < uVar16) {
        puVar11 = (undefined *)qvector_reserve(&puStack_98,puVar11,uVar16,1);
        puStack_98 = puVar11;
      }
      puVar11[lVar9 + lVar12] = 0;
      uStack_90 = uVar16;
      func_0x0001015f0dc6(puStack_98 + lVar9,puVar17,lVar12);
    }
    if ((char)(uVar13 >> 8) != '\0') {
      FUN_10002b590(&puStack_98,&UNK_1019bd030,(int)uVar13 >> 8 & 0xff);
    }
    if ((uVar13 >> 0x10 & 1) != 0) {
      lVar9 = uStack_90 - 1;
      if (uStack_90 == 0) {
        lVar9 = 0;
      }
      uVar16 = lVar9 + 5;
      if (uStack_88 < uVar16) {
        puStack_98 = (undefined *)qvector_reserve(&puStack_98,puStack_98,uVar16,1);
      }
      puStack_98[lVar9 + 4] = 0;
      *(undefined4 *)(puStack_98 + lVar9) = 0x2e2e2e20;
      uStack_90 = uVar16;
    }
    if ((uVar13 & 0x1ff00) == 0) {
      lVar9 = uStack_90 - 1;
      if (uStack_90 == 0) {
        lVar9 = 0;
      }
      uVar16 = lVar9 + 6;
      if (uStack_88 < uVar16) {
        puStack_98 = (undefined *)qvector_reserve(&puStack_98,puStack_98,uVar16,1);
      }
      puStack_98[lVar9 + 5] = 0;
      uStack_90 = uVar16;
      func_0x0001015f0dc6(puStack_98 + lVar9,&UNK_1019bd03c,5);
    }
    if ((uVar13 >> 0x11 & 1) != 0) {
      lVar9 = uStack_90 - 1;
      if (uStack_90 == 0) {
        lVar9 = 0;
      }
      uVar16 = lVar9 + 8;
      if (uStack_88 < uVar16) {
        puStack_98 = (undefined *)qvector_reserve(&puStack_98,puStack_98,uVar16,1);
      }
      puStack_98[lVar9 + 7] = 0;
      uStack_90 = uVar16;
      func_0x0001015f0dc6(puStack_98 + lVar9,&UNK_101995f38,7);
    }
    if ((uVar13 >> 0x12 & 1) != 0) {
      lVar9 = uStack_90 - 1;
      if (uStack_90 == 0) {
        lVar9 = 0;
      }
      uVar16 = lVar9 + 9;
      if (uStack_88 < uVar16) {
        puStack_98 = (undefined *)qvector_reserve(&puStack_98,puStack_98,uVar16,1);
      }
      puStack_98[lVar9 + 8] = 0;
      *(undefined8 *)(puStack_98 + lVar9) = 0x6c61757472697620;
      uStack_90 = uVar16;
    }
    if ((uVar13 >> 0x13 & 1) != 0) {
      lVar9 = uStack_90 - 1;
      if (uStack_90 == 0) {
        lVar9 = 0;
      }
      uVar16 = lVar9 + 0xd;
      if (uStack_88 < uVar16) {
        puStack_98 = (undefined *)qvector_reserve(&puStack_98,puStack_98,uVar16,1);
      }
      puStack_98[lVar9 + 0xc] = 0;
      uStack_90 = uVar16;
      func_0x0001015f0dc6(puStack_98 + lVar9,&UNK_1019bd048,0xc);
    }
    uVar16 = uStack_90;
    puVar11 = puStack_98;
    uVar8 = uVar13 & 0x700000;
    if (uVar8 != 0) {
      if (uVar8 == 0x100000) {
        puVar17 = &UNK_1019bd058;
      }
      else if (uVar8 == 0x200000) {
        puVar17 = &UNK_1019b45a8;
      }
      else {
        puVar17 = &UNK_1019bd068;
        if (uVar8 == 0x300000) {
          puVar17 = &UNK_1019b45b8;
        }
      }
      lVar12 = func_0x0001015f0e20(puVar17);
      lVar9 = uVar16 - 1;
      if (uVar16 == 0) {
        lVar9 = 0;
      }
      uVar16 = lVar12 + 1 + lVar9;
      if (uStack_88 < uVar16) {
        puVar11 = (undefined *)qvector_reserve(&puStack_98,puVar11,uVar16,1);
        puStack_98 = puVar11;
      }
      puVar11[lVar12 + lVar9] = 0;
      uStack_90 = uVar16;
      func_0x0001015f0dc6(puStack_98 + lVar9,puVar17,lVar12);
    }
    if ((uVar13 & 0xc00000) != 0) {
      lVar9 = uStack_90 - 1;
      if (uStack_90 == 0) {
        lVar9 = 0;
      }
      uVar16 = lVar9 + 0x11;
      if (uStack_88 < uVar16) {
        puStack_98 = (undefined *)qvector_reserve(&puStack_98,puStack_98,uVar16,1);
      }
      puStack_98[lVar9 + 0x10] = 0;
      uStack_90 = uVar16;
      func_0x0001015f0dc6(puStack_98 + lVar9,&UNK_1019bd078,0x10);
    }
    if ((uVar13 >> 0x18 & 1) != 0) {
      lVar9 = uStack_90 - 1;
      if (uStack_90 == 0) {
        lVar9 = 0;
      }
      uVar16 = lVar9 + 9;
      if (uStack_88 < uVar16) {
        puStack_98 = (undefined *)qvector_reserve(&puStack_98,puStack_98,uVar16,1);
      }
      puStack_98[lVar9 + 8] = 0;
      *(undefined8 *)(puStack_98 + lVar9) = 0x5d6b6e7568745b20;
      uStack_90 = uVar16;
    }
    if ((uVar13 >> 0x19 & 1) != 0) {
      lVar9 = uStack_90 - 1;
      if (uStack_90 == 0) {
        lVar9 = 0;
      }
      uVar16 = lVar9 + 0x11;
      if (uStack_88 < uVar16) {
        puStack_98 = (undefined *)qvector_reserve(&puStack_98,puStack_98,uVar16,1);
      }
      puStack_98[lVar9 + 0x10] = 0;
      uStack_90 = uVar16;
      func_0x0001015f0dc6(puStack_98 + lVar9,&UNK_1019bd090,0x10);
    }
    if ((uVar13 >> 0x1a & 1) != 0) {
      lVar9 = uStack_90 - 1;
      if (uStack_90 == 0) {
        lVar9 = 0;
      }
      uVar16 = lVar9 + 10;
      if (uStack_88 < uVar16) {
        puStack_98 = (undefined *)qvector_reserve(&puStack_98,puStack_98,uVar16,1);
      }
      puStack_98[lVar9 + 9] = 0;
      uStack_90 = uVar16;
      func_0x0001015f0dc6(puStack_98 + lVar9,&UNK_1019bd0a8,9);
    }
    if ((uVar13 >> 0x1b & 1) != 0) {
      lVar9 = uStack_90 - 1;
      if (uStack_90 == 0) {
        lVar9 = 0;
      }
      uVar16 = lVar9 + 4;
      if (uStack_88 < uVar16) {
        puStack_98 = (undefined *)qvector_reserve(&puStack_98,puStack_98,uVar16,1);
      }
      puStack_98[lVar9 + 3] = 0;
      uStack_90 = uVar16;
      func_0x0001015f0dc6(puStack_98 + lVar9,&UNK_1019bd0b4,3);
    }
    uVar16 = uStack_90;
    puVar11 = puStack_98;
    uVar8 = uVar13 & 0x70000000;
    if (uVar8 < 0x40000001) {
      if (uVar8 == 0x40000000) {
        puVar17 = &UNK_1019bd104;
        if (param_2[1] == 'D') {
          puVar17 = &UNK_1019bd0fc;
        }
      }
      else if (uVar8 == 0x10000000) {
        puVar17 = &UNK_1019bd0b8;
      }
      else if (uVar8 == 0x20000000) {
        puVar17 = &UNK_1019bd0c8;
      }
      else {
        if (uVar8 != 0x30000000) goto code_r0x00010031a032;
        puVar17 = &UNK_1019bd0d8;
      }
    }
    else if (uVar8 == 0x50000000) {
      puVar17 = &UNK_1019bd0e0;
    }
    else if (uVar8 == 0x60000000) {
      puVar17 = &UNK_1019bd0e8;
    }
    else if (uVar8 == 0x70000000) {
      puVar17 = &UNK_1019bd0f0;
    }
    else {
code_r0x00010031a032:
      puVar17 = &UNK_1019bd110;
    }
    lVar12 = func_0x0001015f0e20(puVar17);
    lVar9 = uVar16 - 1;
    if (uVar16 == 0) {
      lVar9 = 0;
    }
    uVar16 = lVar12 + 1 + lVar9;
    if (uStack_88 < uVar16) {
      puVar11 = (undefined *)qvector_reserve(&puStack_98,puVar11,uVar16,1);
      puStack_98 = puVar11;
    }
    puVar11[lVar12 + lVar9] = 0;
    uStack_90 = uVar16;
    func_0x0001015f0dc6(puStack_98 + lVar9,puVar17,lVar12);
    puVar11 = &UNK_10198c24b;
    if (uStack_90 != 0) {
      puVar11 = puStack_98;
    }
    FUN_10004bc80(&UNK_10198f5c8,puVar11);
    if (puStack_98 != (undefined *)0x0) {
      uStack_90 = 0;
      func_0x0001003afc60();
    }
    uVar16 = uStack_78;
    puVar17 = puStack_80;
  }
  puVar11 = puVar17;
  if (param_1 != (longlong *)0x0) {
    puVar11 = (undefined *)*param_1;
    uStack_78 = param_1[1];
    uVar3 = param_1[2];
    *param_1 = (longlong)puVar17;
    param_1[1] = uVar16;
    param_1[2] = uStack_70;
    puStack_80 = puVar11;
    uStack_70 = uVar3;
  }
code_r0x00010031a124:
  if (puVar11 != (undefined *)0x0) {
    uStack_78 = 0;
    func_0x0001003afc60(puVar11);
    puStack_80 = (undefined *)0x0;
    uStack_70 = 0;
  }
  qmutex_unlock(uVar2);
  if (lStack_60 != 0) {
    lStack_58 = 0;
    func_0x0001003afc60();
  }
  return (ulonglong)uVar13;
}

