// requested: 0x130024720
// resolved: FUN_130024720 @ 130024720


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_130024720(longlong param_1,longlong param_2,longlong *param_3)

{
  uint *puVar1;
  longlong *plVar2;
  short sVar3;
  longlong *plVar4;
  undefined8 *puVar5;
  undefined4 *puVar6;
  int *piVar7;
  ulonglong *puVar8;
  code *pcVar9;
  undefined4 uVar10;
  undefined7 uVar11;
  longlong lVar12;
  char cVar13;
  int iVar14;
  undefined4 uVar15;
  uint uVar16;
  ulonglong uVar17;
  longlong lVar18;
  longlong lVar19;
  undefined *puVar20;
  char *pcVar21;
  longlong lVar22;
  undefined8 uVar23;
  undefined8 *puVar24;
  ulonglong uVar25;
  uint uVar26;
  undefined *puVar27;
  int *piVar28;
  undefined1 auStack_228 [32];
  undefined8 uStack_208;
  longlong lStack_200;
  longlong lStack_1f8;
  undefined *puStack_1e8;
  longlong lStack_1e0;
  ulonglong uStack_1d8;
  undefined1 auStack_1c8 [368];
  ulonglong auStack_58 [2];
  ulonglong uStack_48;
  
  uStack_48 = _DAT_130067140 ^ (ulonglong)auStack_228;
  uVar11 = uStack_208._1_7_;
  if (1000 < param_2) {
    if (param_2 < 0xbba) {
      if (param_2 == 0xbb9) {
        FUN_130027aa0(param_1,*param_3,1,param_3[1]);
        goto code_r0x00013002578e;
      }
      if (param_2 < 0x7d2) {
        if (param_2 == 0x7d1) {
          FUN_130026070(*param_3,param_3[1],(char)param_3[2]);
          goto code_r0x000130025790;
        }
        if (param_2 == 0x3e9) {
          puVar24 = (undefined8 *)*param_3;
          uVar23 = FUN_13001be40(param_3[1]);
          *puVar24 = uVar23;
          goto code_r0x000130025790;
        }
        if (param_2 == 0x3ef) {
          lStack_1f8 = param_3[5];
          lStack_200 = param_3[4];
          uStack_208 = (undefined *)CONCAT44(uStack_208._4_4_,(int)param_3[3]);
          FUN_13001cc30(param_1,*param_3,param_3[1],(int)param_3[2]);
          goto code_r0x000130025790;
        }
        goto code_r0x00013002578e;
      }
      switch(param_2 + -0x7d4) {
      case 0:
        piVar7 = (int *)*param_3;
        uVar16 = *(uint *)(param_3 + 1);
        if ((uVar16 == 0x70) || (uVar16 == 0x40)) {
          FUN_130016250(param_1,piVar7);
          break;
        }
        if ((uVar16 - 0x80 & 0xffffffef) == 0) {
          *piVar7 = 0;
          if (*(longlong *)(piVar7 + 2) != 0) {
            piVar7[4] = 0;
            piVar7[5] = 0;
            func_0x000130031551();
            piVar7[2] = 0;
            piVar7[3] = 0;
            piVar7[6] = 0;
            piVar7[7] = 0;
          }
          if (*(longlong *)(piVar7 + 8) != 0) {
            piVar7[10] = 0;
            piVar7[0xb] = 0;
            func_0x000130031551();
            piVar7[8] = 0;
            piVar7[9] = 0;
            piVar7[0xc] = 0;
            piVar7[0xd] = 0;
          }
          piVar7[1] = piVar7[4];
          if ((*piVar7 == 2) || ((*piVar7 - 4U & 0xfffffffd) == 0)) {
            piVar7[1] = piVar7[4] + piVar7[10];
          }
          break;
        }
        if (uVar16 < 0x11) {
          uVar16 = func_0x000130031563(99);
        }
        if (uVar16 == 0xb0) {
          uVar17 = func_0x000130031563(0x58);
          if (0x397 < uVar17) {
code_r0x00013002557e:
            *piVar7 = 2;
            piVar28 = (int *)&UNK_13005d9f0;
            if (*(longlong *)(piVar7 + 2) != 0) {
              piVar7[4] = 0;
              piVar7[5] = 0;
              func_0x000130031551();
              piVar7[2] = 0;
              piVar7[3] = 0;
              piVar7[6] = 0;
              piVar7[7] = 0;
            }
            do {
              iVar14 = *piVar28;
              piVar28 = piVar28 + 1;
              if (*(ulonglong *)(piVar7 + 6) < *(longlong *)(piVar7 + 4) + 1U) {
                uVar23 = func_0x000130031503(piVar7 + 2,*(undefined8 *)(piVar7 + 2),
                                             *(longlong *)(piVar7 + 4) + 1U,4);
                *(undefined8 *)(piVar7 + 2) = uVar23;
              }
              *(int *)(*(longlong *)(piVar7 + 2) + *(longlong *)(piVar7 + 4) * 4) = iVar14;
              *(longlong *)(piVar7 + 4) = *(longlong *)(piVar7 + 4) + 1;
            } while (*piVar28 != -1);
            piVar28 = (int *)&UNK_13005da28;
            if (*(longlong *)(piVar7 + 8) != 0) {
              piVar7[10] = 0;
              piVar7[0xb] = 0;
              func_0x000130031551();
              piVar7[8] = 0;
              piVar7[9] = 0;
              piVar7[0xc] = 0;
              piVar7[0xd] = 0;
            }
            do {
              iVar14 = *piVar28;
              piVar28 = piVar28 + 1;
              if (*(ulonglong *)(piVar7 + 0xc) < *(longlong *)(piVar7 + 10) + 1U) {
                uVar23 = func_0x000130031503(piVar7 + 8,*(undefined8 *)(piVar7 + 8),
                                             *(longlong *)(piVar7 + 10) + 1U,4);
                *(undefined8 *)(piVar7 + 8) = uVar23;
              }
              *(int *)(*(longlong *)(piVar7 + 8) + *(longlong *)(piVar7 + 10) * 4) = iVar14;
              *(longlong *)(piVar7 + 10) = *(longlong *)(piVar7 + 10) + 1;
            } while (*piVar28 != -1);
            piVar7[1] = piVar7[4];
            if ((*piVar7 == 2) || ((*piVar7 - 4U & 0xfffffffd) == 0)) {
              piVar7[1] = piVar7[4] + piVar7[10];
            }
            break;
          }
          cVar13 = func_0x000130031509(3,4);
          if (cVar13 != '\0') {
            func_0x00013003156f(auStack_58,&UNK_130043300,0,0);
            uVar16 = func_0x000130031575(auStack_58[0],0,0x41);
            if (0x74 < uVar16) {
              lVar22 = func_0x00013003170d();
              if ((*(int *)(lVar22 + 4) == 0) ||
                 (((uVar26 = *(int *)(lVar22 + 4) - 0xd, uVar26 < 0x3c &&
                   ((0x800000000000005U >> ((ulonglong)uVar26 & 0x3f) & 1) != 0)) && (0x75 < uVar16)
                  ))) goto code_r0x00013002557e;
            }
          }
        }
      default:
        goto code_r0x00013002578e;
      case 4:
        FUN_130012250(param_1,*param_3,param_3[1],(int)param_3[2]);
        break;
      case 5:
        FUN_1300115b0(param_1,*param_3);
        break;
      case 7:
        FUN_13001bd20(*param_3,param_3[1],(int)param_3[2]);
        break;
      case 8:
        FUN_13001d0a0(param_1,*param_3,param_3[1]);
        break;
      case 0xb:
        puVar6 = (undefined4 *)*param_3;
        puStack_1e8 = (undefined *)0x0;
        lStack_1e0 = 0;
        uStack_1d8 = 0;
        uVar15 = FUN_13001fdc0(param_1,param_3[1],param_3[2],&puStack_1e8);
        *puVar6 = uVar15;
        if (puStack_1e8 != (undefined *)0x0) {
          lStack_1e0 = 0;
          func_0x000130031551();
        }
        break;
      case 0xc:
        FUN_13001fd90(param_1,*param_3,param_3[1],param_3[2]);
        break;
      case 0xe:
        lVar22 = *param_3;
        pcVar21 = (char *)param_3[1];
        if ((char)param_3[2] == '\0') {
          cVar13 = *pcVar21;
          if ((cVar13 == '_') || (cVar13 == '.')) {
            pcVar21 = pcVar21 + 1;
            cVar13 = *pcVar21;
          }
          if (cVar13 != '\0') {
            if ((pcVar21 == (char *)0x0) || (lVar18 = func_0x000130032df0(pcVar21), lVar18 == 0)) {
              *(undefined8 *)(lVar22 + 8) = 0;
            }
            else {
              FUN_130010970(lVar22,pcVar21,lVar18);
            }
          }
        }
        else {
          FUN_1300232e0(lVar22);
          if (*pcVar21 != '_') {
            FUN_130022cd0(lVar22,0x5f);
          }
          uVar23 = func_0x000130032df0(pcVar21);
          FUN_130020850(lVar22,pcVar21,uVar23);
        }
        break;
      case 0x10:
        lVar22 = *param_3;
        lVar18 = param_3[1];
        iVar14 = FUN_13001ce60(param_1,(int)lVar18);
        *(longlong *)(lVar22 + 8) = (longlong)iVar14;
        *(longlong *)(lVar22 + 0x18) = (longlong)iVar14;
        iVar14 = FUN_13001dbc0(param_1,(int)lVar18);
        *(longlong *)(lVar22 + 0x10) = (longlong)iVar14;
      }
      goto code_r0x000130025790;
    }
    switch(param_2) {
    case 0xbba:
      goto code_r0x00013002588b;
    case 0xbbb:
      cVar13 = FUN_13002b280(*param_3,param_1,param_3[1]);
      goto joined_r0x00013002592d;
    case 0xbbc:
      FUN_13002b310(param_3[1],param_1,*param_3);
      break;
    case 0xbbd:
      goto code_r0x0001300258e0;
    case 0xbbe:
      FUN_1300279c0(param_1,*param_3,1);
      goto code_r0x00013002578e;
    case 0xbbf:
      puVar24 = (undefined8 *)*param_3;
      uVar23 = *(undefined8 *)(param_1 + 0x1b0);
      goto code_r0x00013002578b;
    case 0xbc0:
      puVar24 = (undefined8 *)*param_3;
      uVar23 = *(undefined8 *)(param_1 + 0x1a8);
code_r0x00013002578b:
      *puVar24 = uVar23;
      goto code_r0x00013002578e;
    case 0xbc1:
      FUN_1300169b0(*param_3);
      break;
    case 0xbc2:
      lVar22 = *param_3;
      uVar17 = param_3[1];
      auStack_58[0] = *(ulonglong *)(*(longlong *)(param_1 + 0x20) + 0x10) & uVar17;
      uStack_208 = (undefined *)CONCAT44(uStack_208._4_4_,0x347);
      func_0x000130031587(*(undefined8 *)(param_1 + 0x78),lVar22,auStack_58,8);
      if (((uVar17 != 0xffffffffffffffff) && (1 < uVar17 + 3)) &&
         (puVar24 = (undefined8 *)func_0x000130031671(lVar22), puVar24 != (undefined8 *)0x0)) {
        func_0x00013003194d(*puVar24,0xffffffffffffffff,0);
        func_0x00013003173d(*puVar24,puVar24[1],0x28);
      }
      goto code_r0x00013002578e;
    case 0xbc3:
      break;
    case 0xbc4:
      if (*(int *)(param_1 + 0x120) == 0) goto code_r0x0001300259e1;
      break;
    case 0xbc5:
      puVar8 = (ulonglong *)*param_3;
      uVar25 = func_0x000130031575(*(undefined8 *)(param_1 + 0x78),param_3[1],0x347);
      uVar17 = uVar25;
      if ((*(int *)(*(longlong *)(param_1 + 0x20) + 0x18) != 8) &&
         (uVar17 = (longlong)(int)uVar25, (ulonglong)(longlong)(int)uVar25 < 0xfffffffffffffffd)) {
        uVar17 = uVar25;
      }
      if (uVar17 + 3 < 2) {
        uVar17 = 0xffffffffffffffff;
      }
      *puVar8 = uVar17;
      goto code_r0x00013002578e;
    case 0xbc6:
      FUN_13002b390(param_3[2],*param_3);
      break;
    case 0xbc7:
      FUN_13002ad50(*param_3,param_3[1]);
      break;
    case 0xbc8:
      break;
    default:
      goto code_r0x00013002578e;
    }
    goto code_r0x000130025790;
  }
  if (param_2 == 1000) {
    puVar24 = (undefined8 *)*param_3;
    uStack_208 = (undefined *)param_3[4];
    uVar23 = FUN_13001d5a0(param_1,param_3[1],(int)param_3[2],param_3[3]);
    *puVar24 = uVar23;
    goto code_r0x000130025790;
  }
  switch(param_2) {
  case 0:
    func_0x000130031893(3,0x20,1);
    func_0x00013003156f(param_1 + 0x78,&UNK_13005fcb8,0,1);
    *(longlong *)(param_1 + 0x100) = param_1;
    *(undefined **)(param_1 + 0x108) = &UNK_13005dbc0;
    *(undefined8 *)(param_1 + 0x110) = 7;
    *(undefined **)(param_1 + 0x118) = &UNK_13005da5c;
    *(undefined4 *)(param_1 + 0x120) = 0;
    *(undefined8 *)(param_1 + 0x128) = 0;
    *(undefined1 *)(param_1 + 0x130) = 0;
    if (*(longlong *)(param_1 + 0x138) != 0) {
      *(undefined8 *)(param_1 + 0x140) = 0;
      func_0x000130031551();
      *(undefined8 *)(param_1 + 0x138) = 0;
      *(undefined8 *)(param_1 + 0x148) = 0;
    }
    uVar23 = FUN_13002c5d0(param_1);
    *(undefined8 *)(param_1 + 0x150) = uVar23;
    FUN_13002c3f0(param_1);
    func_0x0001300318ed(3,param_1 + 0xe8,&LPH,0);
    uVar17 = func_0x000130031563(0x37);
    func_0x00013003188d(0x37,uVar17 | 0x10);
    goto code_r0x00013002578e;
  case 1:
    FUN_13002c460(param_1);
    FUN_130023320(param_1 + 0xa0);
    FUN_130023320(param_1 + 0x178);
    FUN_130023320(param_1 + 400);
    func_0x0001300318f3(3,param_1 + 0xe8);
    func_0x000130031917(uRam00000001300672bc);
    func_0x00013002eaa0(*(undefined8 *)(param_1 + 0x150));
    goto code_r0x00013002578e;
  case 2:
    if ((char)param_3[1] == '\0') {
      func_0x000130031893(3,0x20,CONCAT71(0x1300000,(int)*param_3 == 0));
    }
    goto code_r0x00013002578e;
  case 3:
    puVar20 = &UNK_13005cf60;
    if ((int)*param_3 == 0) {
      puVar20 = &UNK_13005bde0;
    }
    *(undefined **)(*(longlong *)(param_1 + 0x10) + 0x38) = puVar20;
    goto code_r0x00013002578e;
  case 4:
    FUN_130022f00(*param_3,*(undefined8 *)(param_1 + 0x10),0);
    func_0x00013003190b(1);
    cVar13 = FUN_130023210();
    if (cVar13 == '\0') {
      FUN_130010970(param_1 + 0x88,&UNK_13005fdac,3);
      puVar20 = &UNK_13004416d;
      if (*(longlong *)(param_1 + 0x90) != 0) {
        puVar20 = *(undefined **)(param_1 + 0x88);
      }
      uStack_208 = (undefined *)CONCAT44(uStack_208._4_4_,0x53);
      func_0x000130031587(**(undefined8 **)(param_1 + 0xd8),0xffffffffffffffff,puVar20,0);
      FUN_130022d50(param_1 + 0x80,0);
    }
    else {
      FUN_1300270a0(param_1,7);
      uStack_208 = &UNK_13005e900;
      iVar14 = FUN_130023130(&UNK_13005fce8,&UNK_13005fcd8,&UNK_13005fcc0,0xffffffffffffffff);
      if (iVar14 == -1) {
        FUN_130023bb0(&UNK_13005fcf8);
      }
      else {
        for (lVar22 = func_0x0001300318c9(); lVar22 != 0;
            lVar22 = func_0x0001300318c3(*(undefined8 *)(lVar22 + 8))) {
          func_0x000130031929(lVar22,0x20,iVar14 == 1);
        }
        FUN_130023bb0(&UNK_13005fd40,iVar14 == 1);
      }
    }
    *(ushort *)(param_1 + 0x1d8) = *(ushort *)(param_1 + 0x1d8) | 0x8000;
    func_0x00013003188d(0x42,*(undefined1 *)(*(longlong *)(param_1 + 0x10) + 0x78));
    FUN_130026590(param_1,0);
    FUN_130026f00(param_1);
    goto code_r0x00013002578e;
  case 5:
    puStack_1e8 = (undefined *)0x0;
    lStack_1e0 = 0;
    uStack_1d8 = 0;
    lVar22 = func_0x000130031899(**(undefined8 **)(param_1 + 0xd8),&puStack_1e8,0,0x53);
    if (-1 < lVar22) {
      puVar20 = &UNK_13004416d;
      if (lStack_1e0 != 0) {
        puVar20 = puStack_1e8;
      }
      uStack_208 = (undefined *)CONCAT44(uStack_208._4_4_,0x53);
      func_0x000130031587(**(undefined8 **)(param_1 + 0xd8),0xffffffffffffffff,puVar20,0);
      func_0x00013003158d(**(undefined8 **)(param_1 + 0xd8),0,0x53);
    }
    if (puStack_1e8 != (undefined *)0x0) {
      lStack_1e0 = 0;
      func_0x000130031551();
    }
code_r0x000130024a86:
    FUN_130023f80(param_1);
    FUN_130026590(param_1,0);
    cVar13 = func_0x000130031563(0x42);
    if (cVar13 == '\0') {
      func_0x00013003188d(0x42,*(undefined1 *)(*(longlong *)(param_1 + 0x10) + 0x78));
    }
    FUN_130027020(param_1);
  default:
    goto code_r0x00013002578e;
  case 8:
    plVar2 = (longlong *)param_3[3];
    uStack_208 = (undefined *)CONCAT71(uVar11,(char)param_3[4]);
    lVar22 = FUN_1300274b0(param_1,*param_3,(int)param_3[1],param_3[2]);
    if ((lVar22 != 0) && (plVar2 != (longlong *)0x0)) {
      *plVar2 = lVar22;
    }
    break;
  case 9:
    puStack_1e8 = &UNK_13005f0c0;
    uStack_1d8 = uStack_1d8 & 0xffffffffffffff00;
    lStack_1e0 = param_1;
    cVar13 = FUN_130026ae0(&puStack_1e8,*param_3,0x13000003b);
    if (cVar13 == '\0') break;
    auStack_58[0] = (ulonglong)*(uint *)(param_1 + 0x1cc);
    uStack_208 = (undefined *)CONCAT44(uStack_208._4_4_,0x41);
    func_0x000130031587(*(undefined8 *)(param_1 + 0x78),0xfffffffffffffffc,auStack_58,8);
    goto code_r0x00013002578e;
  case 10:
    func_0x000130008b40(param_1,*param_3);
    break;
  case 0xb:
    FUN_13001c370(param_1,*param_3);
    break;
  case 0xc:
    FUN_130020cc0(param_1,*param_3);
    break;
  case 0xd:
    _guard_check_icall(*param_3);
    break;
  case 0xe:
    FUN_1300224c0(param_1,*param_3,param_3[1]);
    break;
  case 0xf:
    _guard_check_icall(*param_3,param_3[1]);
    break;
  case 0x10:
    FUN_1300208f0(param_1,*param_3);
    break;
  case 0x11:
    func_0x000130021010(*param_3);
    break;
  case 0x12:
    func_0x000130021310(*param_3);
    break;
  case 0x13:
    func_0x0001300218d0(*param_3,param_3[1]);
    break;
  case 0x14:
    FUN_130022320(param_1,*param_3,(char)param_3[1]);
    break;
  case 0x15:
    lVar22 = *param_3;
    uVar15 = FUN_130021c70(param_1,lVar22,0);
    FUN_130021a40(lVar22,uVar15);
    goto code_r0x00013002578e;
  case 0x16:
    FUN_130022370(param_1,*param_3,(char)param_3[1]);
    break;
  case 0x1c:
    lVar22 = *param_3;
    func_0x00013003158d(*(undefined8 *)(param_1 + 0x78),lVar22,0x141);
    func_0x00013003158d(*(undefined8 *)(param_1 + 0x68),lVar22,0x100);
    break;
  case 0x21:
    func_0x000130016740(*param_3);
    break;
  case 0x22:
    break;
  case 0x23:
    func_0x0001300189c0(param_1,*param_3);
    break;
  case 0x24:
    FUN_13001d250(param_1,*param_3);
    break;
  case 0x25:
    cVar13 = func_0x0001300189c0(param_1,*param_3);
    goto joined_r0x00013002592d;
  case 0x26:
    if (((*(uint *)(*param_3 + 0x1c) & 0x300) != 0) || (*(short *)(*param_3 + 0x18) == 0x822))
    break;
    goto code_r0x00013002578e;
  case 0x29:
    uStack_208 = (undefined *)param_3[3];
    FUN_13001bf10(param_1,*param_3,param_3[1],param_3[2]);
    break;
  case 0x2a:
    FUN_13001c210(param_1,*param_3,param_3[1]);
    break;
  case 0x2b:
    lVar22 = *param_3;
    func_0x000130005e30(auStack_1c8);
    iVar14 = func_0x0001300316fb(auStack_1c8,lVar22);
    if (0 < iVar14) {
      FUN_13001cf00(param_1,auStack_1c8);
      break;
    }
    goto code_r0x00013002578e;
  case 0x2e:
    puVar6 = (undefined4 *)*param_3;
    lVar22 = param_3[1];
    pcVar21 = (char *)param_3[2];
    *puVar6 = 0;
    if (pcVar21[1] == '\x04') {
      sVar3 = *(short *)(pcVar21 + 6);
    }
    else {
      if (((((pcVar21[1] != '\x05') || (*pcVar21 != '\x02')) ||
           ((*(short *)(lVar22 + 0x18) != 4 && (*(short *)(lVar22 + 0x18) != 5)))) ||
          ((*(char *)(lVar22 + 0x29) == '\x01' && (*(short *)(lVar22 + 0x2e) == 1)))) ||
         (*(char *)(lVar22 + 0x51) != '\x01')) break;
      sVar3 = *(short *)(lVar22 + 0x56);
    }
    if (sVar3 == 1) {
      *puVar6 = 1;
    }
    break;
  case 0x31:
    sVar3 = *(short *)param_3[3];
    if (sVar3 != 1) {
      if (sVar3 == 4) {
        if ((*(byte *)((short *)param_3[3] + 2) & 1) != 0) {
          puVar1 = (uint *)(*param_3 + 0x18);
          *puVar1 = *puVar1 | 0x200;
        }
        break;
      }
      if (((sVar3 != 7) && (sVar3 != 9)) && (sVar3 != *(short *)(param_1 + 0x218))) break;
    }
    puVar1 = (uint *)(*param_3 + 0x18);
    *puVar1 = *puVar1 | 0x80;
    break;
  case 0x37:
    plVar4 = (longlong *)*param_3;
    puVar24 = (undefined8 *)param_3[1];
    puVar5 = (undefined8 *)param_3[2];
    plVar2 = (longlong *)(param_1 + 0x158);
    if (*plVar4 != *plVar2) {
      uVar15 = *(undefined4 *)((longlong)plVar4 + 4);
      lVar22 = plVar4[1];
      uVar10 = *(undefined4 *)((longlong)plVar4 + 0xc);
      *(int *)plVar2 = (int)*plVar4;
      *(undefined4 *)(param_1 + 0x15c) = uVar15;
      *(int *)(param_1 + 0x160) = (int)lVar22;
      *(undefined4 *)(param_1 + 0x164) = uVar10;
      cVar13 = FUN_130018ff0(param_1,plVar2,param_1 + 0x168,param_1 + 0x170);
      if (cVar13 == '\0') {
        *plVar2 = -1;
      }
    }
    if (*plVar2 != -1) {
      *puVar24 = *(undefined8 *)(param_1 + 0x168);
      *puVar5 = *(undefined8 *)(param_1 + 0x170);
      break;
    }
    goto code_r0x00013002578e;
  case 0x3b:
    FUN_13002ab80(param_1,*param_3,0);
    break;
  case 0x3c:
    *(undefined4 *)*param_3 = 0;
    break;
  case 0x3f:
    func_0x00013003194d(param_3[1],*param_3,(int)param_3[2]);
    goto code_r0x00013002578e;
  case 0x41:
    func_0x00013003194d(param_3[1],*param_3,0);
    goto code_r0x00013002578e;
  case 0x43:
    cVar13 = FUN_13001f8f0(param_1,param_3[1]);
joined_r0x00013002592d:
    if (cVar13 != '\0') break;
    goto code_r0x00013002578e;
  case 0x50:
    lVar22 = func_0x000130031671(*param_3);
    if (lVar22 != 0) {
      FUN_13002ab80(param_1,lVar22,1);
    }
    break;
  case 0x51:
    puVar24 = (undefined8 *)*param_3;
    uVar23 = FUN_1300124f0(param_1,param_3[1]);
    *puVar24 = uVar23;
    break;
  case 0x52:
    FUN_130008100(*param_3,param_3[1],param_3[2]);
    break;
  case 0x53:
    uStack_208 = (undefined *)((ulonglong)uStack_208._4_4_ << 0x20);
    FUN_13002e5e0(param_1,*param_3,*(undefined8 *)(param_3[1] + 0x10),(int)param_3[2]);
    break;
  case 0x54:
    lVar22 = *param_3;
    lVar18 = param_3[1];
    uVar16 = *(uint *)(param_3 + 2);
    if ((uVar16 < 6) && (lVar19 = func_0x000130031671(*(undefined8 *)(lVar18 + 0x10)), lVar19 != 0))
    {
      uStack_208 = (undefined *)(lVar18 + ((longlong)(int)uVar16 + 1) * 0x28);
      FUN_13002e550(param_1,lVar22,lVar19,lVar18);
    }
    break;
  case 0x56:
    lVar22 = *(longlong *)(param_1 + 0x10);
    lVar18 = func_0x000130031887(1,auStack_58,0x10);
    if (lVar18 == 0) {
      auStack_58[0] = auStack_58[0] & 0xffffffffffffff00;
    }
    puStack_1e8 = (undefined *)0x0;
    lStack_1e0 = 0;
    uStack_1d8 = 0;
    lVar19 = func_0x000130032df0(auStack_58);
    lVar18 = lVar19 + 1;
    puVar20 = (undefined *)0x0;
    if (lVar18 != 0) {
      puVar20 = (undefined *)func_0x000130031503(&puStack_1e8,0,lVar18,1);
      puStack_1e8 = puVar20;
    }
    lStack_1e0 = lVar18;
    func_0x000130032dae(puVar20,auStack_58,lVar19);
    lVar12 = lStack_1e0;
    puVar20 = puStack_1e8;
    puStack_1e8[lVar19] = 0;
    lVar18 = 0;
    puVar24 = *(undefined8 **)(lVar22 + 0x18);
    pcVar21 = (char *)*puVar24;
    while (pcVar21 != (char *)0x0) {
      if (*pcVar21 == '-') {
        pcVar21 = pcVar21 + 1;
      }
      puVar27 = &UNK_13004416d;
      if (lVar12 != 0) {
        puVar27 = puVar20;
      }
      iVar14 = func_0x000130032dea(puVar27,pcVar21);
      if (iVar14 == 0) {
        if (puVar20 != (undefined *)0x0) {
          lStack_1e0 = 0;
          func_0x000130031551(puVar20);
        }
        func_0x000130031893(3,0x20,(int)lVar18 == 0);
        func_0x00013003194d(0xffffffffffffffff,0xffffffffffffffff,0);
        goto code_r0x000130024a86;
      }
      lVar18 = lVar18 + 1;
      pcVar21 = (char *)puVar24[lVar18];
    }
    if (*under_debugger_exref != (code)0x0) {
      pcVar9 = (code *)swi(3);
      (*pcVar9)();
      return;
    }
    func_0x0001300314f7(0x2860);
code_r0x0001300259e1:
    if (*under_debugger_exref == (code)0x0) {
      func_0x0001300314f7(0x280c);
      pcVar9 = (code *)swi(3);
      (*pcVar9)();
      return;
    }
    pcVar9 = (code *)swi(3);
    (*pcVar9)();
    return;
  case 0x57:
code_r0x00013002588b:
    lVar22 = param_3[1];
    uStack_208 = (undefined *)CONCAT71(uVar11,1);
    func_0x000130031923(*param_3,0x20,(char)lVar22,4);
    if ((char)lVar22 == '\x01') {
      puStack_1e8 = &UNK_13005f0c0;
      uStack_1d8 = uStack_1d8 & 0xffffffffffffff00;
      lStack_1e0 = param_1;
      FUN_130026ae0(&puStack_1e8,&UNK_13005c868,0x3b);
    }
    goto code_r0x00013002578e;
  case 0x58:
code_r0x0001300258e0:
    func_0x000130031545(*param_3,0x20);
    break;
  case 0x5e:
    FUN_130030a00(*param_3);
    goto code_r0x00013002578e;
  case 0x5f:
    func_0x00013003156f(param_1 + 0x78,&UNK_13005fcb8,0,1);
    goto code_r0x00013002578e;
  case 0x60:
    lStack_1f8 = (longlong)(int)param_3[4];
    lStack_200 = param_3[3];
    uStack_208 = (undefined *)param_3[2];
    FUN_1300311a0(param_1,param_3[5],*param_3,(char)param_3[1]);
    break;
  case 0x62:
    break;
  case 99:
    FUN_130020be0(*param_3,param_3[1],param_3[2]);
    break;
  case 100:
    lVar22 = param_3[1];
    if (((*(short *)(lVar22 + 0x18) == 4) || (*(short *)(lVar22 + 0x18) == 5)) &&
       ((*(undefined4 *)*param_3 = 0, *(char *)(lVar22 + 0x79) == '\x05' ||
        (*(char *)(lVar22 + 0x51) == '\x05')))) break;
code_r0x00013002578e:
  }
code_r0x000130025790:
  FUN_130032010(uStack_48 ^ (ulonglong)auStack_228);
  return;
}

