// requested: 0x13001e4c0
// resolved: FUN_13001e4c0 @ 13001e4c0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_13001e4c0(longlong param_1,longlong param_2,ulonglong *param_3)

{
  longlong *plVar1;
  undefined1 *puVar2;
  byte *pbVar3;
  undefined4 *puVar4;
  undefined8 *puVar5;
  code *pcVar6;
  ulonglong uVar7;
  char cVar8;
  undefined1 uVar9;
  undefined2 uVar10;
  uint uVar11;
  int iVar12;
  undefined4 uVar13;
  longlong lVar14;
  longlong lVar15;
  undefined *puVar16;
  char *pcVar17;
  longlong lVar18;
  undefined8 uVar19;
  short sVar20;
  undefined *puVar21;
  byte bVar22;
  ulonglong uVar23;
  undefined *puVar24;
  undefined1 auStack_238 [32];
  ulonglong uStack_218;
  ulonglong uStack_210;
  ulonglong uStack_208;
  undefined1 auStack_1f8 [8];
  longlong lStack_1f0;
  undefined *puStack_1e8;
  longlong lStack_1e0;
  undefined8 uStack_1d8;
  undefined1 auStack_1c8 [16];
  longlong lStack_1b8;
  undefined2 uStack_1b0;
  ushort uStack_1ae;
  char cStack_1a7;
  undefined1 uStack_58;
  undefined7 uStack_57;
  ulonglong uStack_48;
  
  uStack_48 = _DAT_130052180 ^ (ulonglong)auStack_238;
  uVar23 = 0;
  if (1000 < param_2) {
    if (param_2 < 0xbb9) {
      if (param_2 == 3000) {
        uVar23 = *param_3;
        uStack_218 = CONCAT44(uStack_218._4_4_,0x53);
        func_0x00013002bacf(*(undefined8 *)(param_1 + 0x98),0xffffffffffffffff,uVar23,0);
        FUN_13001da40(param_1,uVar23);
      }
      else {
        if (0x7d1 < param_2) {
          switch(param_2) {
          case 0x7d2:
            lVar18 = func_0x00013002bb11();
            if (lVar18 == 0) {
              if (*under_debugger_exref != (code)0x0) {
                pcVar6 = (code *)swi(3);
                (*pcVar6)();
                return;
              }
              func_0x00013002bae7(0x27de);
              goto code_r0x00013001f694;
            }
            break;
          default:
            goto code_r0x00013001e6fc;
          case 0x7d4:
            bVar22 = FUN_1300135f0(param_1,*param_3,(int)param_3[1]);
            goto joined_r0x00013001f46d;
          case 0x7d8:
            FUN_13000fcd0(param_1,*param_3,param_3[1],(int)param_3[2]);
            break;
          case 0x7d9:
            func_0x00013000fcc0(param_1,*param_3);
            break;
          case 0x7da:
            func_0x000130010080(param_1,*param_3,param_3[1],(int)param_3[3]);
            break;
          case 0x7db:
            FUN_130017bd0(param_1 + 0x78,*param_3,param_3[1],(int)param_3[2]);
            break;
          case 0x7dc:
            uVar23 = *param_3;
            uVar7 = param_3[1];
            cVar8 = FUN_13001d470();
            if (cVar8 != '\0') {
              uVar9 = func_0x00013002baf3(8);
              FUN_13001d360(param_1,uVar9,0);
            }
            FUN_130018710(param_1,uVar23,uVar7);
            break;
          case 0x7df:
            puVar4 = (undefined4 *)*param_3;
            uVar13 = FUN_13001a910(param_1,param_3[1],param_3[2]);
            *puVar4 = uVar13;
            break;
          case 0x7e0:
            FUN_13001a8e0(param_1,*param_3,param_3[1],param_3[2]);
            break;
          case 0x7e4:
            uVar23 = *param_3;
            uVar7 = param_3[1];
            iVar12 = FUN_130009220(param_1 + 0x78);
            if (((int)uVar7 == 0xb0) || ((int)uVar7 == 0x100)) {
              *(longlong *)(uVar23 + 8) = (longlong)iVar12;
            }
            else if ((*(int *)(param_1 + 0x78) == 0) || (*(int *)(param_1 + 0x78) == 4)) {
              lVar18 = FUN_130009220(param_1 + 0x78);
              *(longlong *)(uVar23 + 8) = lVar18 << 2;
            }
          }
          goto code_r0x00013001e6fe;
        }
        if (param_2 == 0x7d1) {
          FUN_13001db40(*param_3,param_3[1],(char)param_3[2]);
          goto code_r0x00013001e6fe;
        }
        if (param_2 == 0x3e9) {
          puVar5 = (undefined8 *)*param_3;
          uVar19 = FUN_130017df0(param_1,param_3[1]);
          *puVar5 = uVar19;
          goto code_r0x00013001e6fe;
        }
        if (param_2 == 0x3ef) {
          uStack_208 = param_3[5];
          uStack_210 = param_3[4];
          uStack_218 = CONCAT44(uStack_218._4_4_,(int)param_3[3]);
          FUN_130018000(param_1,*param_3,param_3[1],(int)param_3[2]);
          goto code_r0x00013001e6fe;
        }
        if ((param_2 == 0x3f0) &&
           ((*(int *)(param_1 + 0x78) == 1 || (*(int *)(param_1 + 0x78) == 2)))) {
          FUN_130018920(param_1,*param_3,param_3[1],param_3[2]);
          goto code_r0x00013001e6fe;
        }
      }
      goto code_r0x00013001e6fc;
    }
    switch(param_2) {
    case 0xbb9:
      if (*(char *)(param_1 + 0x184) == '\0') {
        *(undefined1 *)(param_1 + 0x184) = 1;
        FUN_13001d250(param_1 + 0x104);
        uVar9 = func_0x00013002baf3(8);
        FUN_13001d360(param_1,uVar9,1);
      }
      uStack_218 = uStack_218 & 0xffffffffffffff00;
      func_0x00013002bd0f(*param_3 & 0xfffffffffffffffe,0x43,1,2);
      goto code_r0x00013001e6fc;
    case 0xbba:
      FUN_130020250(param_1,*param_3,1);
      break;
    case 0xbbb:
      uStack_218 = (ulonglong)uStack_218._1_7_ << 8;
      func_0x00013002bd0f(*param_3 & 0xfffffffffffffffe,0x43,0,2);
      goto code_r0x00013001e6fc;
    case 0xbbc:
      goto code_r0x00013001f56b;
    case 0xbbd:
      bVar22 = FUN_130024d20(*param_3,param_1,param_3[1]);
      goto joined_r0x00013001f46d;
    case 0xbbe:
      FUN_130024f10(param_3[1],param_1,*param_3);
      break;
    case 0xbbf:
      FUN_130024f90(param_3[2],*param_3,param_3[1]);
      break;
    case 0xbc0:
      FUN_130024600(*param_3,param_3[1],param_3[2]);
      break;
    case 0xbc1:
      break;
    case 0xbc2:
      bVar22 = *(byte *)(param_1 + 0x100) & 1;
joined_r0x00013001f46d:
      if (bVar22 != 0) break;
    default:
      goto code_r0x00013001e6fc;
    case 0xbc4:
      *(undefined8 *)*param_3 = *(undefined8 *)(param_1 + 0x160);
      break;
    case 0xbc5:
      uStack_218 = (ulonglong)uStack_218._1_7_ << 8;
      func_0x00013002bd0f(*param_3,0x44,param_3[1],3);
      break;
    case 0xbc6:
      puVar5 = (undefined8 *)*param_3;
      uVar19 = func_0x00013002bb7d(param_3[1],0x44);
      *puVar5 = uVar19;
      break;
    case 0xbc7:
      break;
    case 0xbc8:
      *(ulonglong *)(param_1 + 0x178) = *param_3;
      break;
    case 0xbc9:
      *(int *)(param_1 + 0x180) = (int)*param_3;
    }
    goto code_r0x00013001e6fe;
  }
  if (param_2 == 1000) {
    puVar5 = (undefined8 *)*param_3;
    uStack_218 = param_3[4];
    uVar19 = FUN_130018a30(param_1,param_3[1],(int)param_3[2],param_3[3]);
    *puVar5 = uVar19;
    goto code_r0x00013001e6fe;
  }
  puVar24 = &UNK_13002e979;
  switch(param_2) {
  case 0:
    func_0x00013002be2f(3,param_1 + 0x80,&LPH,0);
    func_0x00013002bba1(param_1 + 0x98,&UNK_130045e28,0,1);
    FUN_130026ba0(param_1);
    uVar19 = FUN_130027040(param_1);
    *(undefined8 *)(param_1 + 0x270) = uVar19;
    goto code_r0x00013001e6fc;
  case 1:
    *(undefined8 *)(param_1 + 0x148) = 0;
    FUN_13001d1c0(param_1 + 0xa0);
    FUN_130026e10(param_1);
    func_0x00013002be35(3,param_1 + 0x80);
    func_0x00013002be53(uRam0000000130052310);
    func_0x000130027f90(*(undefined8 *)(param_1 + 0x270));
    goto code_r0x00013001e6fc;
  case 2:
    *(int *)(param_1 + 0xb8) = (int)*param_3;
    if ((char)param_3[1] == '\0') {
      uVar9 = FUN_13001d810();
      func_0x00013002bde7(3,0x20,uVar9);
    }
    FUN_1300070a0(param_1);
    FUN_13001ccc0(param_1);
    goto code_r0x00013001e6fc;
  case 3:
    FUN_13001d470(param_1);
    uVar19 = 0;
    uVar11 = (uint)*param_3;
    goto code_r0x00013001e6f4;
  case 4:
    FUN_13001cda0(*param_3,*(undefined8 *)(param_1 + 0x10),0);
    if (*(longlong *)(param_1 + 0xa8) != 0) {
      lVar18 = 0;
      do {
        uVar19 = *(undefined8 *)(lVar18 + *(longlong *)(param_1 + 0xa0));
        cVar8 = func_0x00013002badb(uVar19);
        if ((cVar8 != '\0') && (uVar11 = func_0x00013002bb23(uVar19,4), (uVar11 & 0xc000) != 0x4000)
           ) {
          puVar24 = &UNK_13002e979;
          if (*(longlong *)(lVar18 + 0x10 + *(longlong *)(param_1 + 0xa0)) != 0) {
            puVar24 = *(undefined **)(lVar18 + 8 + *(longlong *)(param_1 + 0xa0));
          }
          func_0x00013002bcd9(uVar19,puVar24,0x1000);
        }
        uVar23 = uVar23 + 1;
        lVar18 = lVar18 + 0x58;
      } while (uVar23 < *(ulonglong *)(param_1 + 0xa8));
    }
    if (((*(char *)(param_1 + 0x184) != '\0') || (iVar12 = func_0x00013002baf3(5), iVar12 == 2)) ||
       (iVar12 = func_0x00013002baf3(5), iVar12 == 5)) {
      FUN_13001d430(&UNK_130044c30);
    }
    func_0x00013002be5f(0,0x44,*(undefined8 *)(param_1 + 0x160));
    FUN_13001d510(param_1);
    FUN_13001df80(param_1,1);
    if (*(char *)(param_1 + 0x184) == '\0') {
      FUN_13001d250(param_1 + 0x104);
    }
    bVar22 = func_0x00013002baf3(8);
    uVar11 = (uint)bVar22;
    uVar19 = 1;
code_r0x00013001e6f4:
    FUN_13001d360(param_1,uVar11,uVar19);
    goto code_r0x00013001e6fc;
  case 5:
code_r0x00013001e84d:
    lVar18 = func_0x00013002babd(*(undefined8 *)(param_1 + 0x98),0,0x41);
    uVar19 = func_0x00013002bad5(lVar18 + -1);
    *(undefined8 *)(param_1 + 0x160) = uVar19;
    uVar10 = func_0x00013002babd(*(undefined8 *)(param_1 + 0x98),0xffffffffffffffff,0x41);
    *(undefined2 *)(param_1 + 0xbc) = uVar10;
    uVar13 = func_0x00013002babd(*(undefined8 *)(param_1 + 0x98),0xfffffffffffffffd,0x41);
    *(undefined4 *)(param_1 + 0x104) = uVar13;
    lVar18 = func_0x00013002babd(*(undefined8 *)(param_1 + 0x98),0xfffffffffffffffc,0x41);
    if (lVar18 == 0) {
      func_0x00013002bba1(&lStack_1f0,&UNK_130045178,0,0);
      cVar8 = func_0x00013002bdf9(&lStack_1f0);
      if (cVar8 != '\0') {
        lVar18 = func_0x00013002babd(lStack_1f0,0,0x41);
        lVar18 = func_0x00013002bad5(lVar18 + -1);
        if (lVar18 != -1) {
          func_0x00013002bba1(&uStack_58,&UNK_130045178,0,0);
          lVar18 = func_0x00013002babd(CONCAT71(uStack_57,uStack_58),0xffffffffffffffff,0x41);
          func_0x00013002bba7(CONCAT71(uStack_57,uStack_58),0xffffffffffffffff,0x41);
          uStack_218 = CONCAT44(uStack_218._4_4_,0x41);
          lStack_1f0 = lVar18;
          func_0x00013002bacf(*(undefined8 *)(param_1 + 0x98),0xfffffffffffffffc,&lStack_1f0,8);
          goto code_r0x00013001e994;
        }
      }
      lVar18 = 0;
    }
code_r0x00013001e994:
    *(longlong *)(param_1 + 0x178) = lVar18;
    iVar12 = func_0x00013002babd(*(undefined8 *)(param_1 + 0x98),0xfffffffffffffffb,0x41);
    *(int *)(param_1 + 0x180) = iVar12 + -1;
    FUN_13001df80(param_1,0);
    uVar9 = func_0x00013002baf3(8);
    FUN_13001d360(param_1,uVar9,0);
    *(undefined8 *)(param_1 + 0x148) = 0;
    func_0x00013002bac9(*(undefined8 *)(param_1 + 0x98),param_1 + 0x140,0xffffffffffffffff,0x53);
    if (*(longlong *)(param_1 + 0x148) != 0) {
      puVar24 = *(undefined **)(param_1 + 0x140);
    }
    FUN_13001da40(param_1,puVar24);
    FUN_13001ccc0(param_1);
    FUN_13001d510(param_1);
  default:
    goto code_r0x00013001e6fc;
  case 8:
    plVar1 = (longlong *)param_3[3];
    uStack_218 = CONCAT71(uStack_218._1_7_,(char)param_3[4]);
    lVar18 = FUN_1300202d0(param_1,*param_3,(int)param_3[1],param_3[2]);
    if ((lVar18 != 0) && (plVar1 != (longlong *)0x0)) {
      *plVar1 = lVar18;
    }
    break;
  case 10:
    uVar23 = *param_3;
    cVar8 = FUN_13001d470(param_1);
    if (cVar8 != '\0') {
      uVar9 = func_0x00013002baf3(8);
      FUN_13001d360(param_1,uVar9,0);
    }
    FUN_130004a50(param_1,uVar23,0);
    break;
  case 0xb:
    FUN_130011de0(param_1,*param_3);
    break;
  case 0xc:
    FUN_13001af50(*param_3);
    break;
  case 0xd:
    FUN_13001ae70(param_1,*param_3);
    break;
  case 0xe:
    FUN_13001afe0(param_1,*param_3,param_3[1]);
    break;
  case 0xf:
    _guard_check_icall(*param_3,param_3[1]);
    break;
  case 0x10:
    FUN_13001ad10(param_1,*param_3);
    break;
  case 0x11:
    func_0x00013001bb10(*param_3);
    break;
  case 0x12:
    FUN_13001bd70(*param_3);
    break;
  case 0x13:
    func_0x00013001c260(*param_3,param_3[1]);
    break;
  case 0x19:
    uVar23 = *param_3;
    *(undefined8 *)
     (uVar23 + 0x38 + (longlong)(0x43 - *(int *)(*(longlong *)(param_1 + 0x10) + 0x44)) * 8) = 0;
    *(undefined8 *)
     (uVar23 + 0x38 + (longlong)(0x44 - *(int *)(*(longlong *)(param_1 + 0x10) + 0x44)) * 8) =
         0xffffffffffffffff;
    func_0x00013002bdff(*(undefined8 *)(uVar23 + 0x30),0);
    goto code_r0x00013001e6fc;
  case 0x1c:
    FUN_130011880(param_1,*param_3);
    break;
  case 0x20:
    FUN_130016150(param_1,*param_3,(int)param_3[1]);
    break;
  case 0x21:
    func_0x000130014ff0(*(undefined2 *)(*param_3 + 0x18));
    break;
  case 0x22:
    func_0x00013002bcc7(*(undefined2 *)(*param_3 + 0x18),2);
    break;
  case 0x24:
    FUN_1300177e0(param_1,*param_3);
    break;
  case 0x25:
    uVar23 = *param_3;
    uVar7 = param_3[1];
    uVar10 = FUN_130009110(param_1,auStack_1f8,*(undefined8 *)(uVar23 + 0x10),0);
    cVar8 = func_0x000130009bd0(param_1,uVar10,auStack_1f8[0]);
    if ((cVar8 != '\0') ||
       ((((char)uVar7 != '\0' &&
         (cVar8 = func_0x000130009b30(param_1,uVar10,auStack_1f8[0]), cVar8 != '\0')) ||
        (cVar8 = func_0x000130009bd0(param_1,*(undefined2 *)(uVar23 + 0x18),
                                     CONCAT31((uint3)((uint)(int)*(char *)(uVar23 + 0x21) >> 10),
                                              (char)((uint)(int)*(char *)(uVar23 + 0x21) >> 2)) &
                                     0xffffff01), cVar8 != '\0')))) break;
    if ((char)uVar7 != '\0') {
      bVar22 = func_0x000130009b30(param_1,*(undefined2 *)(uVar23 + 0x18),
                                   CONCAT31((uint3)((uint)(int)*(char *)(uVar23 + 0x21) >> 10),
                                            (char)((uint)(int)*(char *)(uVar23 + 0x21) >> 2)) &
                                   0xffffff01);
      goto joined_r0x00013001f46d;
    }
    goto code_r0x00013001e6fc;
  case 0x28:
    FUN_1300186b0(param_1,*param_3,param_3[1]);
    break;
  case 0x2b:
    FUN_130014a50(param_1,*param_3);
    break;
  case 0x2d:
    plVar1 = (longlong *)*param_3;
    puVar2 = (undefined1 *)param_3[1];
    pbVar3 = (byte *)param_3[2];
    func_0x0001300014d0(auStack_1c8);
    iVar12 = func_0x00013002bcbb(auStack_1c8,*plVar1);
    uVar10 = uStack_1b0;
    if (iVar12 != 0) {
      bVar22 = (byte)((uint)(int)cStack_1a7 >> 2) & 1;
      cVar8 = func_0x000130009bd0(param_1,uStack_1b0,bVar22);
      if ((cVar8 == '\0') && (cVar8 = func_0x000130009b30(param_1,uVar10,bVar22), cVar8 == '\0')) {
        uVar10 = FUN_130009110(param_1,auStack_1f8,*plVar1,0);
        cVar8 = func_0x0001300097a0(param_1,uVar10,auStack_1f8[0]);
        if (cVar8 == '\0') break;
        bVar22 = func_0x000130009de0(param_1,uVar10,auStack_1f8[0]);
      }
      else {
        bVar22 = func_0x000130009de0(param_1,uStack_1b0,
                                     CONCAT31((uint3)((uint)(int)cStack_1a7 >> 10),
                                              (char)((uint)(int)cStack_1a7 >> 2)) & 0xffffff01);
        *plVar1 = (ulonglong)uStack_1ae + lStack_1b8;
        iVar12 = func_0x00013002bcbb(auStack_1c8);
        if ((iVar12 == 0) || (cVar8 = func_0x000130014b10(uStack_1b0), cVar8 != '\0')) {
          *plVar1 = -1;
        }
      }
      *puVar2 = 1;
      *pbVar3 = bVar22 ^ 1;
    }
    break;
  case 0x2e:
    puVar4 = (undefined4 *)*param_3;
    uVar23 = param_3[1];
    pcVar17 = (char *)param_3[2];
    *puVar4 = 0;
    if (pcVar17[1] == '\x04') {
      if (*(short *)(pcVar17 + 6) == 0x1d) {
code_r0x00013001f0b2:
        *puVar4 = 1;
        break;
      }
      lVar18 = func_0x00013002bb4d(*(undefined8 *)(uVar23 + 0x10));
      if ((lVar18 == 0) || ((*(byte *)(lVar18 + 0x10) & 0x10) == 0)) break;
      sVar20 = 0x1e;
      if ((*(byte *)(uVar23 + 0x21) & 4) != 0) {
        sVar20 = 0x11;
      }
      if (*(short *)(pcVar17 + 6) != sVar20) break;
    }
    else {
      if (((pcVar17[1] != '\x05') || (*pcVar17 != '\x02')) ||
         (cVar8 = func_0x000130014a30(*(undefined2 *)(uVar23 + 0x18)), cVar8 == '\0')) break;
      lVar18 = func_0x00013002bb4d(*(undefined8 *)(uVar23 + 0x10));
      if (*(short *)(uVar23 + 0x2e) == 0x1d) break;
      if ((lVar18 != 0) && ((*(byte *)(lVar18 + 0x10) & 0x10) != 0)) {
        sVar20 = 0x1e;
        if ((*(byte *)(uVar23 + 0x21) & 4) != 0) {
          sVar20 = 0x11;
        }
        if (*(short *)(uVar23 + 0x2e) == sVar20) break;
      }
      if ((*(char *)(uVar23 + 0x51) == '\x01') && (*(short *)(uVar23 + 0x56) == 0x1d))
      goto code_r0x00013001f0b2;
      if ((lVar18 == 0) || ((*(byte *)(lVar18 + 0x10) & 0x10) == 0)) break;
      sVar20 = 0x1e;
      if ((*(byte *)(uVar23 + 0x21) & 4) != 0) {
        sVar20 = 0x11;
      }
      if (*(short *)(uVar23 + 0x56) != sVar20) break;
    }
    *puVar4 = 0;
    break;
  case 0x34:
    FUN_130018600(param_1,*param_3);
    break;
  case 0x37:
    FUN_1300153e0(param_1,*param_3,param_3[1]);
    break;
  case 0x3b:
    FUN_130024500(param_1,*param_3,0);
    break;
  case 0x3c:
    *(undefined4 *)*param_3 = 0;
    break;
  case 0x3f:
    func_0x00013002be95(param_3[1],*param_3,(int)param_3[2]);
    goto code_r0x00013001e6fc;
  case 0x41:
    func_0x00013002be95(param_3[1],*param_3,0);
    goto code_r0x00013001e6fc;
  case 0x50:
    lVar18 = func_0x00013002bb4d(*param_3);
    if (lVar18 != 0) {
      FUN_130024500(param_1,lVar18,1);
    }
    break;
  case 0x51:
    puVar5 = (undefined8 *)*param_3;
    uVar19 = FUN_130010090(param_1,param_3[1]);
    *puVar5 = uVar19;
    break;
  case 0x52:
    FUN_1300068a0(*param_3,param_3[1],param_3[2]);
    break;
  case 0x56:
    lVar18 = *(longlong *)(param_1 + 0x10);
    lVar14 = func_0x00013002bddb(1,&uStack_58,0x10);
    if (lVar14 == 0) {
      uStack_58 = 0;
    }
    puStack_1e8 = (undefined *)0x0;
    lStack_1e0 = 0;
    uStack_1d8 = 0;
    lVar15 = func_0x00013002d20e(&uStack_58);
    lVar14 = lVar15 + 1;
    puVar16 = (undefined *)0x0;
    if (lVar14 != 0) {
      puVar16 = (undefined *)func_0x00013002bab7(&puStack_1e8,0,lVar14,1);
      puStack_1e8 = puVar16;
    }
    lStack_1e0 = lVar14;
    func_0x00013002d1cc(puVar16,&uStack_58,lVar15);
    puVar16 = puStack_1e8;
    puStack_1e8[lVar15] = 0;
    uVar23 = 0;
    puVar5 = *(undefined8 **)(lVar18 + 0x18);
    pcVar17 = (char *)*puVar5;
    while (pcVar17 != (char *)0x0) {
      if (*pcVar17 == '-') {
        pcVar17 = pcVar17 + 1;
      }
      puVar21 = &UNK_13002e979;
      if (lStack_1e0 != 0) {
        puVar21 = puVar16;
      }
      iVar12 = func_0x00013002d208(puVar21,pcVar17);
      if (iVar12 == 0) {
        if (puVar16 != (undefined *)0x0) {
          lStack_1e0 = 0;
          func_0x00013002baab(puVar16);
        }
        *(int *)(param_1 + 0xb8) = (int)uVar23;
        uVar9 = FUN_13001d810(uVar23 & 0xffffffff);
        func_0x00013002bde7(3,0x20,uVar9);
        FUN_1300070a0(param_1);
        func_0x00013002be95(0xffffffffffffffff,0xffffffffffffffff,0);
        goto code_r0x00013001e84d;
      }
      uVar23 = uVar23 + 1;
      pcVar17 = (char *)puVar5[uVar23];
    }
code_r0x00013001f694:
    if (*under_debugger_exref == (code)0x0) {
      func_0x00013002bae7(0x2860);
      pcVar6 = (code *)swi(3);
      (*pcVar6)();
      return;
    }
    pcVar6 = (code *)swi(3);
    (*pcVar6)();
    return;
  case 0x57:
    uVar23 = *param_3;
    uVar7 = param_3[1];
    if (((char)uVar7 != '\0') && (*(char *)(param_1 + 0x184) == '\0')) {
      *(undefined1 *)(param_1 + 0x184) = 1;
      FUN_13001d250(param_1 + 0x104);
      uVar9 = func_0x00013002baf3(8);
      FUN_13001d360(param_1,uVar9,1);
    }
    uStack_218 = uStack_218 & 0xffffffffffffff00;
    func_0x00013002bd0f(uVar23 & 0xfffffffffffffffe,0x43,(char)uVar7,2);
    goto code_r0x00013001e6fc;
  case 0x58:
code_r0x00013001f56b:
    func_0x00013002bb7d(*param_3 & 0xfffffffffffffffe,0x43);
    break;
  case 0x5b:
    if (*param_3 != 0) {
      FUN_130018260(param_1,*param_3,param_3[1]);
    }
    break;
  case 0x5e:
    FUN_130028da0(*param_3);
    goto code_r0x00013001e6fc;
  case 0x5f:
    func_0x00013002bba1(param_1 + 0x98,&UNK_130045e28,0,1);
    goto code_r0x00013001e6fc;
  case 0x60:
    uStack_208 = (ulonglong)(int)param_3[4];
    uStack_210 = param_3[3];
    uStack_218 = param_3[2];
    FUN_1300010e0(param_1,param_3[5],*param_3,(char)param_3[1]);
    break;
  case 0x62:
    break;
  case 100:
    uVar23 = param_3[1];
    sVar20 = *(short *)(uVar23 + 0x18);
    if ((((sVar20 == 0x1e) || (sVar20 == 0x1f)) || (sVar20 == 0x20)) || (sVar20 == 0x21)) {
      *(undefined4 *)*param_3 = 0;
      if (*(char *)(uVar23 + 0x79) == '\x05') break;
      cVar8 = *(char *)(uVar23 + 0x51);
    }
    else {
      if (sVar20 != 0xcc) goto code_r0x00013001e6fc;
      *(undefined4 *)*param_3 = 1;
      cVar8 = *(char *)(uVar23 + 0x51);
    }
    if (cVar8 == '\x05') break;
code_r0x00013001e6fc:
  }
code_r0x00013001e6fe:
  FUN_13002c000(uStack_48 ^ (ulonglong)auStack_238);
  return;
}

