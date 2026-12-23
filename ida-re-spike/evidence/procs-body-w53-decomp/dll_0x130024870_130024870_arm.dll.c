// requested: 0x130024870
// resolved: FUN_130024870 @ 130024870


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_130024870(ulonglong param_1,longlong param_2,ulonglong *param_3)

{
  uint *puVar1;
  int *piVar2;
  longlong *plVar3;
  ulonglong *puVar4;
  undefined4 *puVar5;
  undefined2 *puVar6;
  byte bVar7;
  ulonglong uVar8;
  undefined1 uVar9;
  char cVar10;
  byte bVar11;
  char cVar12;
  undefined2 uVar13;
  short sVar14;
  int iVar15;
  uint uVar16;
  undefined4 uVar17;
  longlong lVar18;
  undefined8 uVar19;
  undefined8 uVar20;
  longlong lVar21;
  undefined *puVar22;
  ulonglong uVar23;
  ulonglong uVar24;
  undefined8 uVar25;
  longlong lVar26;
  ulonglong uVar27;
  undefined8 *puVar28;
  int *piVar29;
  undefined *puVar30;
  char *pcVar31;
  byte *pbVar32;
  bool bVar33;
  undefined1 auStack_228 [32];
  undefined8 uStack_208;
  ulonglong uStack_200;
  ulonglong uStack_1f8;
  undefined4 uStack_1f0;
  undefined1 uStack_1e0;
  undefined7 uStack_1df;
  undefined2 uStack_1d8;
  undefined *puStack_1d0;
  ulonglong uStack_1c8;
  undefined8 uStack_1c0;
  undefined1 auStack_1a8 [368];
  ulonglong uStack_38;
  
  uStack_38 = _DAT_130078d00 ^ (ulonglong)auStack_228;
  lVar21 = 0;
  uVar17 = 0;
  uVar16 = uStack_208._4_4_;
  if (1000 < param_2) {
    if (param_2 < 0x7d2) {
      if (param_2 == 0x7d1) {
        FUN_130023250(param_1,*param_3,param_3[1],(char)param_3[2]);
        goto code_r0x0001300252ef;
      }
      switch(param_2) {
      case 0x3e9:
        puVar28 = (undefined8 *)*param_3;
        uVar25 = FUN_130008310(param_3[1]);
        *puVar28 = uVar25;
        break;
      case 0x3ea:
        FUN_130007e60(param_1,*param_3,param_3[1],(char)param_3[2]);
        break;
      case 0x3eb:
        puVar28 = (undefined8 *)*param_3;
        uVar25 = FUN_130008780(param_3[1]);
        *puVar28 = uVar25;
        break;
      case 0x3ec:
        puVar5 = (undefined4 *)*param_3;
        uVar17 = func_0x000130008730(param_3[1]);
        *puVar5 = uVar17;
        break;
      default:
        goto code_r0x0001300252ed;
      case 0x3ef:
        uStack_1f8 = param_3[5];
        uStack_200 = param_3[4];
        uStack_208 = CONCAT44(uVar16,(int)param_3[3]);
        FUN_130008a50(param_1,*param_3,param_3[1],(int)param_3[2]);
        break;
      case 0x3f0:
        FUN_1300092f0(param_1,*param_3,param_3[1],param_3[2]);
        break;
      case 0x3f1:
        uStack_208 = param_3[3];
        FUN_130009e70(param_1,*param_3,(int)param_3[1],param_3[2]);
      }
      goto code_r0x0001300252ef;
    }
    if (param_2 < 0xbb9) {
      if (param_2 == 3000) {
        uVar27 = *param_3 & 0xfffffffffffffffe;
        cVar12 = FUN_1300302c0(uVar27);
        if (cVar12 == '\0') {
          uStack_208 = uStack_208 & 0xffffffffffffff00;
          uVar9 = 1;
          goto code_r0x0001300252e0;
        }
        goto code_r0x0001300252ed;
      }
      switch(param_2) {
      case 0x7d4:
        cVar12 = FUN_13004f260(param_1,*param_3,(int)param_3[1]);
        goto joined_r0x000130025c2e;
      case 0x7d5:
        uStack_208 = CONCAT71(uStack_208._1_7_,(char)param_3[3]);
        FUN_13004f720(param_1,*param_3,param_3[1],param_3[2]);
        break;
      default:
        goto code_r0x0001300252ed;
      case 0x7d8:
        FUN_13004eaf0(param_1,*param_3,param_3[1],(int)param_3[2]);
        break;
      case 0x7d9:
        uVar27 = *param_3;
        cVar12 = FUN_130024560(uVar27);
        if (cVar12 == '\0') {
          func_0x00013004eae0(param_1,uVar27);
          break;
        }
        goto code_r0x0001300252ed;
      case 0x7da:
        func_0x00013004ef20(param_1,*param_3,param_3[1],(int)param_3[3]);
        break;
      case 0x7db:
        pcVar31 = (char *)param_3[1];
        if ((pcVar31 != (char *)0x0) && (*pcVar31 == '\0')) {
          pcVar31 = (char *)0x0;
        }
        FUN_13004beb0(param_1,*param_3,pcVar31,(int)param_3[2]);
        break;
      case 0x7dc:
        uVar27 = *param_3;
        uVar23 = param_3[1];
        cVar12 = FUN_130024560(uVar23);
        if (cVar12 == '\0') {
          FUN_13004db90(param_1,uVar27,uVar23);
          break;
        }
        goto code_r0x0001300252ed;
      case 0x7df:
        puVar5 = (undefined4 *)*param_3;
        uVar17 = FUN_130051290(param_1,param_3[1],param_3[2]);
        *puVar5 = uVar17;
        break;
      case 0x7e0:
        FUN_130051260(param_1,*param_3,param_3[1],param_3[2]);
        break;
      case 0x7e3:
        goto code_r0x000130024f3a;
      case 0x7e4:
        uVar27 = *param_3;
        if (((int)param_3[1] == 0xb0) || ((int)param_3[1] == 0x100)) {
          bVar11 = FUN_1300135c0();
          lVar21 = (ulonglong)bVar11 * 4 + 4;
        }
        *(longlong *)(uVar27 + 8) = lVar21;
      }
      goto code_r0x0001300252ef;
    }
    switch(param_2) {
    case 0xbb9:
      uVar27 = *param_3 & 0xfffffffffffffffe;
      cVar12 = FUN_1300302c0(uVar27);
      if (cVar12 == '\0') {
        uStack_208 = uStack_208 & 0xffffffffffffff00;
        uVar9 = 0;
code_r0x0001300252e0:
        func_0x000130055de4(uVar27,0x14,uVar9,4);
      }
      goto code_r0x0001300252ed;
    case 0xbba:
      goto code_r0x000130025cf9;
    case 0xbbb:
      cVar12 = FUN_130035b40(*param_3,param_1,param_3[1]);
      goto joined_r0x000130025c2e;
    case 0xbbc:
      FUN_130035d50(param_3[1],param_1,*param_3);
      break;
    case 0xbbd:
      func_0x000130014f70(param_3[1],*param_3);
      break;
    case 0xbbe:
      func_0x000130014e10(param_3[1],*param_3,(char)param_3[2]);
      break;
    case 0xbbf:
      FUN_130014a50(*param_3);
      break;
    case 0xbc0:
      FUN_1300111c0(param_1,*param_3);
      break;
    case 0xbc1:
      FUN_130022a00(*param_3,param_1 + 0xc0);
      break;
    case 0xbc2:
      puVar6 = (undefined2 *)*param_3;
      puVar28 = (undefined8 *)param_3[1];
      cVar12 = FUN_130010540(param_1,&uStack_1e0,param_3[2]);
      if (cVar12 != '\0') {
        if (puVar6 != (undefined2 *)0x0) {
          *puVar6 = uStack_1d8;
        }
        if (puVar28 != (undefined8 *)0x0) {
          *puVar28 = CONCAT71(uStack_1df,uStack_1e0);
        }
      }
      break;
    case 0xbc3:
      FUN_130035dd0(param_3[2],*param_3,param_3[1]);
      break;
    case 0xbc4:
      cVar12 = FUN_130035100(*param_3,param_3[1],param_3[2]);
joined_r0x000130025c2e:
      if (cVar12 != '\0') break;
      goto code_r0x0001300252ed;
    case 0xbc5:
      if ((int)param_3[2] == 0) {
        FUN_13001c380(param_1,*param_3,param_3[1]);
      }
      break;
    default:
      goto code_r0x0001300252ed;
    }
    goto code_r0x0001300252ef;
  }
  if (param_2 == 1000) {
    puVar28 = (undefined8 *)*param_3;
    uStack_208 = param_3[4];
    uVar25 = FUN_130009ac0(param_1,param_3[1],(int)param_3[2],param_3[3]);
    *puVar28 = uVar25;
    goto code_r0x0001300252ef;
  }
  switch(param_2) {
  case 0:
    func_0x000130055ade(param_1 + 0xb0,&UNK_130060dc4,0,1);
    FUN_130005e00(param_1);
    uVar25 = FUN_130052490(param_1);
    *(undefined8 *)(param_1 + 0x238) = uVar25;
    FUN_130032dc0(param_1);
    *(undefined4 *)(param_1 + 0x210) = 8;
    uStack_200 = param_1 + 0x1d8;
    uStack_1f0 = 8;
    uStack_208 = (ulonglong)uStack_208._4_4_ << 0x20;
    uStack_1f8 = param_1;
    FUN_130026c50(&UNK_130060df0,&UNK_130060de0,&UNK_130060dd0,0);
    uStack_200 = param_1 + 0x1f0;
    uStack_1f0 = 8;
    uStack_208 = uStack_208 & 0xffffffff00000000;
    uStack_1f8 = param_1;
    FUN_130026c50(&UNK_130060df0,&UNK_130060e18,&UNK_130060e08,0);
    func_0x000130055fc4(&UNK_13005eea0);
    func_0x000130055fc4(&UNK_13005eec8);
    func_0x000130055f70(3,param_1 + 0x78,&LPH,0);
    func_0x000130055f70(1,param_1 + 0x90,&LPH,0);
    puVar28 = (undefined8 *)&UNK_13005f6a0;
    plVar3 = (longlong *)(param_1 + 0x1c0);
    do {
      iVar15 = func_0x000130055f3a(*puVar28);
      if (iVar15 != -1) {
        func_0x000130055f46(0,iVar15);
      }
      uVar27 = *(longlong *)(param_1 + 0x1c8) + 1;
      if (*(ulonglong *)(param_1 + 0x1d0) < uVar27) {
        lVar21 = func_0x000130055ad8(plVar3,*plVar3,uVar27,4);
        *plVar3 = lVar21;
      }
      *(int *)(*plVar3 + *(longlong *)(param_1 + 0x1c8) * 4) = iVar15;
      *(longlong *)(param_1 + 0x1c8) = *(longlong *)(param_1 + 0x1c8) + 1;
      puVar28 = puVar28 + 1;
    } while (puVar28 != (undefined8 *)&UNK_13005f700);
    _guard_check_icall(param_1);
    goto code_r0x0001300252ed;
  case 1:
    piVar29 = *(int **)(param_1 + 0x1c0);
    piVar2 = piVar29 + *(longlong *)(param_1 + 0x1c8);
    for (; piVar29 != piVar2; piVar29 = piVar29 + 1) {
      if (*piVar29 != -1) {
        func_0x000130055f40();
      }
    }
    if (*(longlong *)(param_1 + 0x1c0) != 0) {
      *(undefined8 *)(param_1 + 0x1c8) = 0;
      func_0x000130055acc();
      *(undefined8 *)(param_1 + 0x1c0) = 0;
      *(undefined8 *)(param_1 + 0x1d0) = 0;
    }
    (**(code **)callui_exref)(0x80,&UNK_130060de0);
    (**(code **)callui_exref)(0x80,&UNK_130060e18);
    FUN_130033810(param_1);
    func_0x0001300067c0(param_1);
    func_0x000130055fca(&UNK_13005ef00);
    func_0x000130055fca(&UNK_13005eef0);
    func_0x000130055f76(3,param_1 + 0x78);
    *(undefined8 *)(param_1 + 0xb0) = 0xffffffffffffffff;
    func_0x000130055f9a(uRam0000000130078fe0);
    func_0x0001300544c0(*(undefined8 *)(param_1 + 0x238));
    *(undefined8 *)(param_1 + 0x238) = 0;
    goto code_r0x0001300252ed;
  case 2:
    iVar15 = (int)*param_3;
    uVar27 = param_3[1];
    if ((char)uVar27 == '\0') {
      func_0x000130055ee6(3,0x20,CONCAT71(0x1300000,(iVar15 - 2U & 0xfffffffd) == 0));
    }
    FUN_1300242d0(param_1);
    if ((iVar15 < 3) && (iVar15 != 0)) {
      if (*(char *)(param_1 + 0x214) != '\0') {
code_r0x000130024f3a:
        cVar12 = FUN_130030570(param_1 + 0xc0,param_1);
        if (cVar12 == '\0') {
          FUN_130026f70(param_1);
        }
      }
    }
    else {
      puVar22 = &UNK_130060a0c;
      if (iVar15 != 0) {
        puVar22 = &UNK_130060a2c;
      }
      cVar12 = FUN_130030fb0(param_1 + 0xc0,puVar22);
      if (cVar12 != '\0') {
        FUN_130030870(param_1 + 0xc0,param_1);
      }
      if ((char)uVar27 == '\0') {
        cVar12 = func_0x000130055b14(3,0x20);
        puVar22 = &UNK_13006051c;
        if (cVar12 != '\0') {
          puVar22 = &UNK_130060520;
        }
        uVar23 = func_0x0001300575fc(puVar22);
        uVar27 = 0x10;
        if (uVar23 < 0x10) {
          uVar27 = uVar23;
        }
        func_0x000130055ee0(1,puVar22,uVar27);
      }
    }
  default:
    goto code_r0x0001300252ed;
  case 4:
    FUN_130023d30(*param_3,*(undefined8 *)(param_1 + 0x10),0);
    iVar15 = func_0x000130055b0e(5);
    if (iVar15 == 2) {
      FUN_1300242d0(param_1);
    }
    uVar27 = func_0x000130055b0e(10);
    if ((((uVar27 & 2) != 0) && (*(longlong *)(*(longlong *)(param_1 + 0x10) + 0x58) != 0)) &&
       (cVar12 = func_0x000130055dd8(), cVar12 == '\0')) {
      pbVar32 = *(byte **)(*(longlong *)(param_1 + 0x10) + 0x58);
      bVar11 = *pbVar32;
      while (bVar11 != 0) {
        uVar19 = func_0x000130055b0e(0x13);
        bVar11 = *pbVar32;
        uVar25 = *(undefined8 *)(pbVar32 + 8);
        uVar20 = func_0x000130055b0e(0x14);
        uStack_200 = CONCAT44(uStack_200._4_4_,3);
        uStack_208 = (ulonglong)bVar11;
        uVar23 = FUN_13000a200(uVar19,uVar20,uVar25,0);
        uVar27 = func_0x000130055b0e(0x14);
        if (uVar23 < uVar27) {
          do {
            uStack_208 = uStack_208 & 0xffffffffffffff00;
            func_0x000130055de4(uVar23,0x14,0);
            bVar11 = *pbVar32;
            uVar25 = *(undefined8 *)(pbVar32 + 8);
            uVar19 = func_0x000130055b0e(0x14);
            uStack_200 = CONCAT44(uStack_200._4_4_,3);
            uStack_208 = (ulonglong)bVar11;
            uVar23 = FUN_13000a200(uVar23 + 1,uVar19,uVar25,0);
            uVar27 = func_0x000130055b0e(0x14);
          } while (uVar23 < uVar27);
        }
        pbVar32 = pbVar32 + 0x10;
        bVar11 = *pbVar32;
      }
      FUN_130015c10();
    }
    cVar12 = FUN_1300135c0();
    if (cVar12 == '\0') {
      FUN_130024350(&UNK_13005ef10);
    }
    *(undefined1 *)(param_1 + 0x214) = 1;
    func_0x000130055f04(*(undefined8 *)(param_1 + 0xb0),0x41);
    FUN_130026f30(param_1);
    FUN_130026ec0(param_1);
    goto code_r0x0001300252ed;
  case 5:
    goto code_r0x000130024d97;
  case 8:
    plVar3 = (longlong *)param_3[3];
    uStack_208 = CONCAT71(uStack_208._1_7_,(char)param_3[4]);
    lVar21 = FUN_130027520(param_1,*param_3,(int)param_3[1],param_3[2]);
    if ((lVar21 != 0) && (plVar3 != (longlong *)0x0)) {
      *plVar3 = lVar21;
    }
    break;
  case 9:
    uVar27 = *param_3;
    cVar12 = FUN_130031580(param_1 + 0xc0,uVar27);
    if (cVar12 == '\0') break;
    FUN_130030870(param_1 + 0xc0,param_1);
    if ((*(int *)(param_1 + 0xc0) < 0xe) ||
       ((*(int *)(param_1 + 0xc4) != 0 && (*(int *)(param_1 + 0xc4) == 0x4d)))) {
      func_0x000130055ee6(3,4,0);
      puVar1 = (uint *)(*(longlong *)(param_1 + 0x10) + 8);
      *puVar1 = *puVar1 & 0xefffdfff;
    }
    iVar15 = func_0x0001300575f6(uVar27,&UNK_130060a64);
    if ((iVar15 == 0) &&
       ((iVar15 = func_0x000130055b0e(5), iVar15 == 0xb ||
        (iVar15 = func_0x000130055b0e(5), iVar15 == 10)))) {
      func_0x000130055ee6(0x43,4,1);
    }
    goto code_r0x0001300252ed;
  case 10:
    func_0x000130002ab0(param_1,*param_3);
    break;
  case 0xb:
    FUN_13000d9a0(param_1,*param_3);
    break;
  case 0xc:
    FUN_13001d420(param_1,*param_3);
    break;
  case 0xd:
    FUN_13001c4d0(param_1,*param_3);
    break;
  case 0xe:
    FUN_130020ce0(param_1,*param_3,param_3[1]);
    break;
  case 0xf:
    FUN_130020bf0(param_1,*param_3,param_3[1]);
    break;
  case 0x10:
    FUN_13001be50(param_1,*param_3);
    break;
  case 0x11:
    func_0x00013001da30(*param_3);
    break;
  case 0x12:
    func_0x00013001dc50(*param_3);
    break;
  case 0x13:
    func_0x00013001e800(*param_3,param_3[1]);
    break;
  case 0x16:
    FUN_1300202b0(param_1,*param_3,(char)param_3[1]);
    break;
  case 0x19:
    plVar3 = (longlong *)*param_3;
    lVar21 = *plVar3;
    lVar18 = func_0x000130055b5c(lVar21,0x14);
    cVar12 = func_0x000130055c2e(lVar21);
    if ((*(char *)((longlong)plVar3 + 0x2b) == '\x02') || (*(int *)(param_1 + 0xd8) == 0)) {
code_r0x000130024bde:
      lVar26 = 0;
    }
    else {
      lVar26 = 0;
      if (cVar12 != '\0') {
        lVar26 = lVar18;
      }
      if (*(int *)(param_1 + 0xd4) == 0) {
        lVar26 = 1;
      }
      else if ((lVar26 == -1) &&
              ((lVar21 == 0 || (lVar26 = func_0x000130055b5c(lVar21 + -1,0x14), lVar26 == -1))))
      goto code_r0x000130024bde;
    }
    plVar3[(longlong)(0x14 - *(int *)(*(longlong *)(param_1 + 0x10) + 0x44)) + 7] = lVar26;
    goto code_r0x0001300252ed;
  case 0x1b:
    uVar27 = *param_3;
    uVar23 = func_0x000130055b38(uVar27,4);
    if ((uVar23 & 0x600) == 0) {
      iVar15 = FUN_130009480(param_1,uVar27);
      if (((iVar15 != 0) && ((uVar23 >> 0xc & 1) == 0)) &&
         (cVar12 = func_0x000130055c88(uVar27,(longlong)iVar15,0), cVar12 == '\0')) {
        if (iVar15 == 4) {
          iVar15 = func_0x000130055c40();
          bVar33 = iVar15 == 0;
        }
        else {
          sVar14 = func_0x000130055c3a(uVar27);
          bVar33 = sVar14 == 0;
        }
        if (!bVar33) {
          func_0x000130055d54(uVar27,0);
          break;
        }
      }
      cVar12 = func_0x000130055c2e(uVar27);
      while (((cVar12 != '\0' && (uVar23 == 0)) &&
             (cVar12 = FUN_13001a300(param_1,uVar27), cVar12 != '\0'))) {
        uVar27 = func_0x000130055b32(uVar27);
        uVar23 = func_0x000130055b38(uVar27,4);
        cVar12 = func_0x000130055c2e(uVar27);
      }
    }
    else {
      func_0x000130055b32(uVar27);
    }
    break;
  case 0x1c:
    FUN_130005380(param_1,*param_3);
    break;
  case 0x1d:
    uVar27 = *param_3;
    uVar23 = param_3[2];
    uVar8 = param_3[3];
    if (((param_3[1] == 0) && (uVar16 = func_0x000130055b38(uVar27,4), (uVar16 & 0x600) == 0x600))
       && (uVar27 = func_0x000130055b32(uVar27), uVar27 <= uVar8 + uVar23)) break;
    goto code_r0x0001300252ed;
  case 0x1e:
    uVar27 = *param_3;
    uVar23 = param_3[1];
    cVar12 = func_0x000130055c0a(uVar27);
    if ((cVar12 != '\n') && (iVar15 = func_0x0001300575f6(uVar23,&UNK_13005f0d0), iVar15 == 0)) {
      FUN_130023cb0(param_1,uVar27);
    }
    goto code_r0x0001300252ed;
  case 0x20:
    uVar27 = *param_3;
    bVar11 = ((int)param_3[1] != 0) + 4;
    if (*(int *)(param_1 + 0xd4) == 0) {
      bVar33 = true;
    }
    else {
      lVar21 = func_0x000130055b5c(*(undefined8 *)(uVar27 + 0x10),0x14);
      bVar33 = lVar21 - 1U < 0xfffffffffffffffe;
    }
    bVar7 = bVar11 | 2;
    if (!bVar33) {
      bVar7 = bVar11;
    }
    FUN_130013730(param_1,uVar27,bVar7);
    break;
  case 0x21:
    if ((((*(byte *)(*param_3 + 0x20) & 0xf) != 0xe) ||
        (sVar14 = *(short *)(*param_3 + 0x18), sVar14 == 0x11a)) ||
       ((sVar14 == 0x11b || ((ushort)(sVar14 - 0x1d4U) < 2)))) {
code_r0x0001300256f1:
    }
code_r0x0001300256f4:
    break;
  case 0x22:
    FUN_130013600(param_1,*param_3);
    break;
  case 0x23:
    FUN_130015090(param_1,*param_3,0);
    break;
  case 0x24:
    FUN_130015e90(param_1,*param_3,1);
    break;
  case 0x25:
    cVar12 = FUN_130015090(param_1,*param_3,0);
    goto joined_r0x000130025c2e;
  case 0x26:
    uVar27 = *param_3;
    if (((*(short *)(uVar27 + 0x18) == 0xe) || (*(short *)(uVar27 + 0x18) == 0xc)) &&
       ((*(char *)(uVar27 + 0x29) == '\x01' && (*(short *)(uVar27 + 0x2e) == 0xf)))) break;
    goto code_r0x0001300252ed;
  case 0x29:
    FUN_1300412e0(*param_3,param_3[1],param_3[2],param_3[3]);
    break;
  case 0x2a:
    FUN_130041570(*param_3,param_3[1]);
    break;
  case 0x2b:
    FUN_130009480(param_1,*param_3);
    break;
  case 0x2e:
    puVar5 = (undefined4 *)*param_3;
    uVar17 = FUN_130019220(param_1,param_3[1],param_3[2]);
    *puVar5 = uVar17;
    break;
  case 0x2f:
    switch(*(undefined1 *)(*param_3 + 1)) {
    case 0:
    case 1:
    case 3:
    case 8:
    case 9:
    case 10:
    case 0xb:
    case 0xc:
    case 0xd:
      goto code_r0x0001300256f4;
    default:
      goto code_r0x0001300256f1;
    }
  case 0x30:
    func_0x00013000ff30(*param_3,param_3[1]);
    break;
  case 0x33:
    FUN_1300093a0(*param_3,(int)param_3[1],param_3[2],(int)param_3[3]);
    break;
  case 0x34:
    uVar27 = *param_3;
    uVar9 = FUN_1300135c0();
    FUN_130008da0(uVar27,0,0,uVar9);
    break;
  case 0x37:
    FUN_130014ab0(param_1,*param_3,param_3[1],param_3[2]);
    break;
  case 0x39:
    if (*param_3 != 0) {
      FUN_13001a3d0(param_1);
    }
    break;
  case 0x3b:
    FUN_13000c530(param_1,*param_3,0);
    break;
  case 0x3c:
    puVar5 = (undefined4 *)*param_3;
    uVar17 = func_0x000130008770(param_3[1]);
    *puVar5 = uVar17;
    break;
  case 0x3f:
    func_0x000130055fb8(param_3[1],*param_3,(int)param_3[2]);
    goto code_r0x0001300252ed;
  case 0x40:
    func_0x000130055fbe(param_3[1],(int)param_3[2]);
    goto code_r0x0001300252ed;
  case 0x41:
    func_0x000130055fb8(param_3[1],*param_3,0);
    goto code_r0x0001300252ed;
  case 0x42:
    func_0x000130055fbe(param_3[1],1);
    goto code_r0x0001300252ed;
  case 0x43:
    uVar27 = *param_3;
    uVar23 = param_3[1];
    uVar8 = param_3[2];
    puVar4 = (ulonglong *)param_3[3];
    cVar12 = func_0x000130055c0a(*puVar4);
    if ((cVar12 == '\x02') &&
       (((((uVar27 != 0xffffffffffffffff &&
           (uVar16 = func_0x000130055b38(uVar27,4), (uVar16 & 0x600) == 0x600)) &&
          ((uVar16 & 0xf000000) == 0x5000000)) &&
         ((cVar12 = func_0x000130055b2c(&puStack_1d0,uVar27,1), cVar12 != '\0' &&
          (uStack_1c8 == uVar23)))) ||
        ((*puVar4 = *puVar4 & 0xfffffffffffffffe, (char)uVar8 != '\0' &&
         ((uVar24 = func_0x000130055b38(uVar23 & 0xfffffffffffffffe,4), (uVar24 & 0x600) == 0 &&
          (cVar12 = FUN_130019e70(param_1,uVar27,uVar23,uVar27 != 0xffffffffffffffff),
          cVar12 != '\0')))))))) break;
    if ((uVar27 == 0xffffffffffffffff) &&
       ((((char)uVar8 != '\0' && (cVar12 = func_0x000130055c2e(uVar23), cVar12 != '\0')) &&
        (uVar27 = func_0x000130055b38(uVar23,4), (uVar27 & 0x600) == 0)))) {
      cVar12 = FUN_13001a300(param_1,uVar23);
      goto joined_r0x000130025c2e;
    }
    goto code_r0x0001300252ed;
  case 0x48:
    uVar27 = param_3[1];
    plVar3 = (longlong *)param_3[2];
    if (7 < *(byte *)(*param_3 + 6)) {
      *plVar3 = *plVar3 + ((longlong)*(int *)(uVar27 + 0x18) & 0xfffffffffffffffeU);
      uVar16 = *(uint *)(uVar27 + 0x18);
      uVar27 = func_0x000130055b5c(*plVar3,0x14);
      if (uVar27 != (uVar16 & 1)) {
        lVar21 = *plVar3;
        func_0x000130001c80(auStack_1a8);
        iVar15 = func_0x000130055b4a(auStack_1a8,lVar21);
        if (0 < iVar15) {
          do {
            lVar21 = func_0x000130055b32(lVar21);
            cVar12 = func_0x000130055f6a(auStack_1a8,0);
            if (cVar12 != '\0') break;
            iVar15 = func_0x000130055b4a(auStack_1a8);
          } while (0 < iVar15);
          if (lVar21 != -1) {
            func_0x000130055c52(*plVar3,1,lVar21 - *plVar3,0);
          }
        }
        FUN_130016b30(0x57,*plVar3,uVar16 & 1);
      }
      break;
    }
    goto code_r0x0001300252ed;
  case 0x50:
    lVar21 = func_0x000130055cbe(*param_3);
    if (lVar21 != 0) {
      FUN_13000c530(param_1,lVar21,1);
    }
    break;
  case 0x51:
    FUN_1300082e0(param_1,*param_3,param_3[1]);
    break;
  case 0x52:
    FUN_13001a5b0(*param_3,param_3[1],param_3[2]);
    break;
  case 0x54:
    if ((uint)param_3[2] < 5) {
      uStack_208 = (ulonglong)uVar16 << 0x20;
      FUN_130053ac0(param_1,*param_3,param_3[1],
                    param_3[1] + ((longlong)(int)(uint)param_3[2] + 1) * 0x28);
    }
    break;
  case 0x56:
    func_0x000130055fb8(0xffffffffffffffff,0xffffffffffffffff,0);
    FUN_130024390(param_1 + 0x228);
    FUN_130005e00(param_1);
    uVar9 = FUN_130024400(param_1);
    func_0x000130055ee6(3,0x20,uVar9);
code_r0x000130024d97:
    uVar13 = func_0x000130055ae4(*(undefined8 *)(param_1 + 0xb0),0xffffffffffffffff,0x41);
    *(undefined2 *)(param_1 + 0xb8) = uVar13;
    *(undefined1 *)(param_1 + 0x214) = 1;
    lVar21 = func_0x000130055eda(1,&uStack_1e0,0x10);
    if (lVar21 == 0) {
      uStack_1e0 = 0;
    }
    puStack_1d0 = (undefined *)0x0;
    uStack_1c8 = 0;
    uStack_1c0 = 0;
    lVar21 = func_0x0001300575fc(&uStack_1e0);
    uVar27 = lVar21 + 1;
    puVar22 = (undefined *)0x0;
    if (uVar27 != 0) {
      puVar22 = (undefined *)func_0x000130055ad8(&puStack_1d0,0,uVar27,1);
      puStack_1d0 = puVar22;
    }
    uStack_1c8 = uVar27;
    func_0x00013005759c(puVar22,&uStack_1e0,lVar21);
    puStack_1d0[lVar21] = 0;
    puVar22 = &UNK_13005beaa;
    if (uStack_1c8 != 0) {
      puVar22 = puStack_1d0;
    }
    puVar30 = &UNK_13006051c;
    iVar15 = _strnicmp(puVar22,&UNK_13006051c,3);
    if (puStack_1d0 != (undefined *)0x0) {
      uStack_1c8 = 0;
      func_0x000130055acc();
    }
    if (iVar15 == 0) {
      cVar12 = func_0x000130055b14(3,0x20);
      cVar10 = FUN_130024400(param_1);
      if (cVar12 != cVar10) {
        FUN_1300064c0(&UNK_130060d80);
        goto code_r0x000130024ea5;
      }
    }
    else {
code_r0x000130024ea5:
      cVar12 = func_0x000130055b14(3,0x20);
      if (cVar12 != '\0') {
        puVar30 = &UNK_130060520;
      }
      uVar23 = func_0x0001300575fc(puVar30);
      uVar27 = 0x10;
      if (uVar23 < 0x10) {
        uVar27 = uVar23;
      }
      func_0x000130055ee0(1,puVar30,uVar27);
    }
    FUN_130026ec0(param_1);
    FUN_1300235f0(param_1,0);
    goto code_r0x0001300252ed;
  case 0x57:
    uVar27 = *param_3 & 0xfffffffffffffffe;
    uVar9 = (undefined1)param_3[1];
    cVar12 = FUN_1300302c0(uVar27);
    if (cVar12 == '\0') {
      uStack_208 = uStack_208 & 0xffffffffffffff00;
      goto code_r0x0001300252e0;
    }
    goto code_r0x0001300252ed;
  case 0x58:
code_r0x000130025cf9:
    func_0x000130055b5c(*param_3 & 0xfffffffffffffffe,0x14);
    break;
  case 0x5b:
    if (*param_3 != 0) {
      FUN_130010e80(param_1,*param_3,param_3[1]);
    }
    break;
  case 0x5c:
    FUN_130014640(param_1,param_3[1],*param_3);
    break;
  case 0x5d:
    if ((*param_3 == 0x45485f5041525345) && (param_3[1] != 0)) {
      *(ulonglong *)(param_1 + 0xa8) = param_3[1];
    }
    goto code_r0x0001300252ed;
  case 0x5e:
    FUN_130039010(*param_3);
    goto code_r0x0001300252ed;
  case 0x5f:
    func_0x000130055ade(param_1 + 0xb0,&UNK_130060dc4,0,1);
    goto code_r0x0001300252ed;
  case 0x60:
    uStack_1f8 = (ulonglong)(int)param_3[4];
    uStack_200 = param_3[3];
    uStack_208 = param_3[2];
    FUN_1300011e0(param_1,param_3[5],*param_3,(char)param_3[1]);
    break;
  case 0x62:
    break;
  case 100:
    uVar27 = param_3[1];
    if (*(short *)(uVar27 + 0x18) == 0xc) {
      uVar17 = 2;
    }
    else if (*(short *)(uVar27 + 0x18) != 0xe) goto code_r0x0001300252ed;
    *(undefined4 *)*param_3 = uVar17;
    if ((*(char *)(uVar27 + 0x79) == '\x05') || (*(char *)(uVar27 + 0x51) == '\x05')) break;
code_r0x0001300252ed:
  }
code_r0x0001300252ef:
  FUN_1300563e0(uStack_38 ^ (ulonglong)auStack_228);
  return;
}

