// requested: 0x130005990
// resolved: FUN_130005990 @ 130005990


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_130005990(longlong param_1,longlong param_2)

{
  bool bVar1;
  char cVar2;
  byte bVar3;
  uint uVar4;
  int iVar5;
  int iVar6;
  undefined8 uVar7;
  undefined8 *puVar8;
  longlong lVar9;
  longlong *plVar10;
  byte *pbVar11;
  undefined2 *puVar12;
  longlong lVar13;
  ulonglong uVar14;
  ulonglong uVar15;
  char *pcVar16;
  short sVar17;
  short sVar18;
  longlong lVar19;
  ushort uVar20;
  ulonglong *puVar21;
  undefined *puVar22;
  byte bVar23;
  bool bVar24;
  undefined1 auStack_5a8 [32];
  ulonglong uStack_588;
  undefined8 uStack_580;
  undefined1 auStack_578 [8];
  ulonglong uStack_570;
  undefined8 uStack_568;
  longlong lStack_560;
  undefined8 uStack_558;
  uint uStack_550;
  undefined4 uStack_54c;
  undefined8 uStack_548;
  uint uStack_540;
  ulonglong uStack_538;
  undefined *puStack_530;
  longlong lStack_528;
  undefined8 uStack_520;
  undefined4 uStack_518;
  undefined2 uStack_514;
  undefined8 uStack_510;
  undefined8 uStack_508;
  undefined8 uStack_500;
  undefined8 uStack_4f8;
  undefined4 uStack_4f0;
  undefined8 uStack_4e8;
  undefined8 uStack_4e0;
  undefined4 uStack_4d8;
  undefined1 uStack_4d4;
  undefined8 uStack_4d0;
  undefined4 uStack_4c8;
  undefined8 uStack_4c0;
  longlong lStack_4b8;
  undefined8 uStack_4b0;
  undefined8 uStack_4a8;
  undefined1 auStack_498 [24];
  short sStack_480;
  ushort uStack_47e;
  char cStack_46f;
  ushort uStack_46a;
  char cStack_447;
  ushort uStack_442;
  ulonglong uStack_440;
  int iStack_438;
  undefined4 uStack_434;
  char cStack_41f;
  uint uStack_418;
  undefined1 auStack_328 [24];
  short sStack_310;
  char cStack_307;
  char cStack_2ff;
  ushort uStack_2fa;
  char cStack_2d7;
  int iStack_2d0;
  char cStack_2af;
  int iStack_2a8;
  undefined1 auStack_1b8 [24];
  short sStack_1a0;
  ulonglong uStack_48;
  
  uStack_48 = _DAT_130020240 ^ (ulonglong)auStack_5a8;
  uVar20 = *(ushort *)(param_2 + 0x18);
  bVar1 = false;
  if (((int)(uint)uVar20 < iRam00000001300201b8) || (iRam00000001300201bc <= (int)(uint)uVar20)) {
    uVar4 = 0;
    uStack_540 = 0;
  }
  else {
    uVar4 = *(uint *)(lRam00000001300201c0 + 8 +
                     (longlong)(int)((uint)uVar20 - iRam00000001300201b8) * 0x10);
    uStack_540 = uVar4 & 1;
    if ((uVar4 >> 8 & 1) != 0) {
      FUN_130006ba0(param_1,param_2,param_2 + 0x28,1);
    }
  }
  if ((uVar4 >> 9 & 1) != 0) {
    FUN_130006ba0(param_1,param_2,param_2 + 0x50,1);
  }
  if ((uVar4 >> 10 & 1) != 0) {
    FUN_130006ba0(param_1,param_2,param_2 + 0x78,1);
  }
  if ((uVar4 & 4) != 0) {
    FUN_130006ba0(param_1,param_2,param_2 + 0x28,0);
  }
  if ((uVar4 & 8) != 0) {
    FUN_130006ba0(param_1,param_2,param_2 + 0x50,0);
  }
  if ((*(short *)(param_2 + 0x18) == 0x5d) &&
     ((cVar2 = *(char *)(param_2 + 0x51), cVar2 == '\x05' || (cVar2 == '\x02')))) {
    if ((*(char *)(param_2 + 0x29) == '\x01') && (*(short *)(param_2 + 0x2e) == 0x1d)) {
      uVar7 = func_0x000130014247(*(undefined8 *)(param_2 + 0x10),0);
      cVar2 = func_0x000130014265(uVar7,1);
      if (cVar2 != '\0') {
        func_0x000130014277(*(undefined8 *)(param_2 + 0x10),1);
      }
    }
    else {
      puVar21 = (ulonglong *)(param_2 + 0x58);
      if (cVar2 != '\x05') {
        puVar21 = (ulonglong *)(param_2 + 0x60);
      }
      uVar15 = *puVar21;
      if ((0x20 < uVar15) && (cVar2 = func_0x0001300141f3(uVar15), cVar2 != '\0')) {
        uVar7 = func_0x000130014247(*(undefined8 *)(param_2 + 0x10),0);
        cVar2 = func_0x00013001425f(uVar7,1);
        if ((cVar2 == '\0') && (lVar9 = func_0x00013001423b(), lVar9 != 0)) {
          cVar2 = *(char *)(lVar9 + 0xb8);
          if ((cVar2 == '\x03') || (cVar2 == '\t')) {
            bVar24 = true;
          }
          else {
            bVar24 = false;
          }
          if (cVar2 == '\x02') {
            func_0x000130001000(auStack_498);
            lVar9 = (ulonglong)*(ushort *)(param_2 + 0x1a) + *(longlong *)(param_2 + 0x10);
            iVar5 = func_0x000130014205(auStack_498,lVar9);
            if (((0 < iVar5) && ((sStack_480 - 0x61U & 0xfffd) == 0)) && (cStack_46f == '\x01')) {
              bVar23 = *(byte *)(param_2 + 0x2e);
              if (sStack_480 == 99) {
                if (uStack_46a == 0x1e) {
                  if (cStack_447 != '\x01') goto code_r0x000130005c74;
                  bVar24 = uStack_442 == bVar23;
                }
                else {
                  bVar24 = uStack_46a == bVar23;
                }
              }
              else {
                if (sStack_480 != 0x61) goto code_r0x000130005c74;
                bVar24 = uStack_46a == bVar23;
              }
              if (bVar24) {
                uStack_580 = 0;
                uStack_588 = 0;
                func_0x0001300142dd(*(undefined8 *)(param_2 + 0x10),1,0x82,uVar15);
                puVar8 = (undefined8 *)func_0x00013001427d(*(undefined8 *)(param_2 + 0x10));
                if ((puVar8 != (undefined8 *)0x0) &&
                   ((ulonglong)puVar8[1] <= (ulonglong)uStack_47e + lVar9)) {
                  func_0x000130014283(*puVar8);
                }
                func_0x000130014289(*(undefined8 *)(param_2 + 0x10),lVar9,0x15);
                func_0x0001300142cb(lVar9,lVar9 + 1,0x14);
              }
            }
          }
          else if (bVar24) {
            uStack_580 = 0;
            uStack_588 = 0;
            func_0x0001300142dd(*(undefined8 *)(param_2 + 0x10),1,0x82,uVar15);
            func_0x0001300142a7(param_2,uVar15,(int)*(char *)(param_2 + 0x52),1);
          }
        }
      }
    }
  }
code_r0x000130005c74:
  if ((((((*(short *)(param_2 + 0x18) == 0x1df) && (*(char *)(param_2 + 0x21) == '\x03')) &&
        ((*(char *)(param_2 + 0x51) == '\x01' && (*(char *)(param_2 + 0x79) == '\x05')))) &&
       (((uVar20 = *(ushort *)(param_2 + 0x56), uVar20 == 0x1f || (uVar20 == 0x1c)) ||
        ((puVar8 = (undefined8 *)func_0x00013001427d(*(undefined8 *)(param_2 + 0x10)),
         puVar8 != (undefined8 *)0x0 &&
         ((uVar4 = FUN_13000b660(param_1,*puVar8), -1 < (int)uVar4 && (uVar20 == uVar4)))))))) &&
      ((cVar2 = func_0x0001300141ed(10,0x200), cVar2 != '\0' &&
       ((iVar5 = func_0x0001300142c5(), iVar5 == 0x28 &&
        (lVar9 = func_0x00013001427d(*(undefined8 *)(param_2 + 0x10)), lVar9 != 0)))))) &&
     ((*(longlong *)(lVar9 + 0x20) != 0 || (*(short *)(lVar9 + 0x28) != 0)))) {
    uStack_558 = *(undefined8 *)(param_2 + 0x80);
    lStack_560 = *(longlong *)(param_2 + 0x80);
    uStack_550 = *(uint *)(param_2 + 0x90);
    uStack_54c = *(undefined4 *)(param_2 + 0x94);
    uStack_548 = *(undefined8 *)(param_2 + 0x98);
    uStack_568._2_6_ = (undefined6)((ulonglong)*(undefined8 *)(param_2 + 0x78) >> 0x10);
    uStack_568._0_1_ = (undefined1)*(undefined8 *)(param_2 + 0x78);
    uStack_568._0_2_ = CONCAT11(4,(undefined1)uStack_568);
    uStack_568 = (ulonglong *)CONCAT26(uVar20,(undefined6)uStack_568);
    cVar2 = func_0x0001300142ad(param_2,&uStack_568,uStack_558,1);
    if (cVar2 != '\0') {
      uVar7 = func_0x000130014247(*(undefined8 *)(param_2 + 0x10),0);
      cVar2 = func_0x00013001426b(uVar7,2);
      if (cVar2 == '\0') {
        func_0x000130014271(*(undefined8 *)(param_2 + 0x10),2);
      }
    }
  }
  if (((((*(short *)(param_2 + 0x18) == 0x72) && (*(char *)(param_2 + 0x29) == '\x01')) &&
       (*(char *)(param_2 + 0x51) == '\x01')) &&
      ((*(short *)(param_2 + 0x56) == 0x1f && (*(char *)(param_2 + 0x79) == '\x05')))) &&
     ((((*(short *)(param_2 + 0x2e) != 0x1f &&
        ((*(short *)(param_2 + 0x2e) != 0x1c &&
         (cVar2 = func_0x0001300141ed(10,0x200), cVar2 != '\0')))) &&
       (iVar5 = func_0x0001300142c5(), iVar5 == 0x28)) &&
      ((lVar9 = func_0x00013001427d(*(undefined8 *)(param_2 + 0x10)), lVar9 != 0 &&
       ((*(longlong *)(lVar9 + 0x20) != 0 || (*(short *)(lVar9 + 0x28) != 0)))))))) {
    uStack_558 = *(undefined8 *)(param_2 + 0x80);
    lStack_560 = *(longlong *)(param_2 + 0x80);
    uStack_550 = *(uint *)(param_2 + 0x90);
    uStack_54c = *(undefined4 *)(param_2 + 0x94);
    uStack_548 = *(undefined8 *)(param_2 + 0x98);
    uStack_568._2_6_ = (undefined6)((ulonglong)*(undefined8 *)(param_2 + 0x78) >> 0x10);
    uStack_568._0_1_ = (undefined1)*(undefined8 *)(param_2 + 0x78);
    uStack_568._0_2_ = CONCAT11(4,(undefined1)uStack_568);
    uStack_568 = (ulonglong *)CONCAT26(0x1f,(undefined6)uStack_568);
    cVar2 = func_0x0001300142ad(param_2,&uStack_568,uStack_558,1);
    if (cVar2 != '\0') {
      uVar7 = func_0x000130014247(*(undefined8 *)(param_2 + 0x10),0);
      cVar2 = func_0x00013001426b(uVar7,2);
      if (cVar2 == '\0') {
        func_0x000130014271(*(undefined8 *)(param_2 + 0x10),2);
      }
    }
  }
  if (*(short *)(param_2 + 0x18) == 99) {
    if (((*(char *)(param_2 + 0x29) == '\x01') && (*(short *)(param_2 + 0x2e) == 0x1e)) &&
       (*(char *)(param_2 + 0x51) == '\x01')) {
      bVar1 = true;
      goto code_r0x000130005edd;
    }
    if (((*(char *)(param_2 + 0x29) != '\x01') || (*(short *)(param_2 + 0x2e) == 0x1e)) ||
       (*(char *)(param_2 + 0x51) != '\0')) goto code_r0x000130005edd;
code_r0x000130005ee7:
    bVar23 = 1;
  }
  else {
code_r0x000130005edd:
    if (bVar1) goto code_r0x000130005ee7;
    bVar23 = 0;
  }
  if ((*(short *)(param_2 + 0x18) == 0x61) && (*(char *)(param_2 + 0x29) == '\x01')) {
    bVar24 = true;
    uStack_518 = 0x800000;
    uStack_514 = 0;
    uStack_510 = 0xffffffffffffffff;
    uStack_508 = 0;
    uStack_500 = 0xffffffffffffffff;
    uStack_4f8 = 0xffffffffffffffff;
    uStack_4f0 = 0;
    uStack_4e8 = 0;
    uStack_4e0 = 0;
    uStack_4d8 = 0xffffffff;
    uStack_4d4 = 0;
    uStack_4d0 = 0;
    uStack_4c8 = 2;
    uStack_4c0 = 0xffffffffffffffff;
    lStack_4b8 = 0;
    uStack_4b0 = 0;
    uStack_4a8 = 0;
    cVar2 = FUN_13000e770(param_1,&uStack_518,param_2);
    if (cVar2 == '\0') {
      bVar3 = *(byte *)(param_2 + 0x2e);
      func_0x000130001000(auStack_498);
      lVar9 = func_0x0001300142b9(auStack_498,*(undefined8 *)(param_2 + 0x10));
      if (lVar9 != -1) {
        uVar20 = (ushort)bVar3;
        if (sStack_480 == 0x5e) {
          if ((((cStack_46f == '\x01') && (uStack_46a == uVar20)) && (cStack_447 == '\x04')) &&
             ((uStack_442 == 0 && (uVar15 = CONCAT44(uStack_434,iStack_438), uVar15 != 0)))) {
code_r0x0001300060d8:
            if (((uVar15 != 0xffffffffffffffff) &&
                (cVar2 = func_0x0001300141f3(uVar15), cVar2 != '\0')) &&
               ((iVar5 = func_0x000130014253(uVar15), iVar5 != 0 &&
                (cVar2 = func_0x0001300141f3(iVar5), cVar2 != '\0')))) {
              func_0x0001300142a1(param_2,iVar5,0,0x13);
              if (lStack_4b8 != 0) {
                uStack_4b0 = 0;
                func_0x000130014217();
              }
              goto code_r0x000130005fa4;
            }
          }
        }
        else if (((sStack_480 == 5) && ((cStack_46f == '\x01' && (uStack_46a == uVar20)))) &&
                ((cStack_447 == '\x04' && (uStack_442 == uVar20)))) {
          func_0x000130001000(auStack_328);
          lVar9 = func_0x0001300142b9(auStack_328,lVar9);
          if ((((lVar9 != -1) && (sStack_310 == 0x5e)) && (cStack_2ff == '\x01')) &&
             ((uStack_2fa == uVar20 && (cStack_2d7 == '\x05')))) {
            uVar15 = (ulonglong)(uint)(iStack_2d0 * 0x1000 + iStack_438);
            goto code_r0x0001300060d8;
          }
        }
      }
      if (lStack_4b8 != 0) {
        uStack_4b0 = 0;
        func_0x000130014217();
      }
      goto code_r0x000130006146;
    }
    func_0x000130014235(*(undefined8 *)(param_2 + 0x10),&uStack_518);
    func_0x000130014295(*(undefined8 *)(param_2 + 0x10),&uStack_518);
    if (lStack_4b8 != 0) {
      uStack_4b0 = 0;
      func_0x000130014217();
    }
  }
  else {
    bVar24 = false;
code_r0x000130006146:
    if ((bVar23 != 0) || (bVar24)) {
      pbVar11 = (byte *)(param_2 + 0x56);
      if (!bVar1) {
        pbVar11 = (byte *)(param_2 + 0x2e);
      }
      bVar3 = *pbVar11;
      uStack_568 = (ulonglong *)0x0;
      lStack_560 = 0;
      uStack_558 = 0;
      uStack_550 = uStack_550 & 0xffffff00;
      uStack_588 = uStack_588 & 0xffffffff00000000;
      cVar2 = FUN_1300137f0(&uStack_568,bVar3,*(undefined8 *)(param_2 + 0x10),param_1);
      if (((cVar2 == '\0') || (1 < (byte)((char)uStack_550 - 10U))) || ((char)uStack_550 == '\0')) {
code_r0x000130006247:
        func_0x000130001000(auStack_498);
        lVar9 = func_0x0001300142b9(auStack_498,*(undefined8 *)(param_2 + 0x10));
        if (lVar9 != -1) {
          uVar20 = (ushort)bVar3;
          if (sStack_480 == 0x5d) {
            if ((cStack_46f == '\x01') && (uStack_46a == uVar20)) {
              if (cStack_447 != '\x05') {
                if (cStack_447 != '\x02') goto code_r0x0001300064c9;
                uStack_440 = CONCAT44(uStack_434,iStack_438);
              }
code_r0x000130006355:
              uVar15 = uStack_440;
              if (uStack_440 != 0xffffffffffffffff) goto code_r0x00013000635f;
            }
          }
          else if ((((sStack_480 == 0x76) && (cStack_46f == '\x01')) && (uStack_46a == uVar20)) &&
                  (((cStack_447 == '\x01' && (uStack_442 == uVar20)) && (cStack_41f == '\x05')))) {
            func_0x000130001000(auStack_328);
            lVar9 = func_0x0001300142b9(auStack_328,lVar9);
            if (((lVar9 != -1) && (sStack_310 == 0x5e)) &&
               ((cStack_2ff == '\x01' && ((uStack_2fa == uVar20 && (cStack_2d7 == '\x05')))))) {
              uStack_440 = (ulonglong)(iStack_2d0 << 0xc | uStack_418);
              goto code_r0x000130006355;
            }
          }
        }
code_r0x0001300064c9:
        cVar2 = func_0x0001300142d7(0xc,*(undefined8 *)(param_2 + 0x10));
        if (cVar2 == '\0') {
          puStack_530 = (undefined *)0x0;
          lStack_528 = 0;
          uStack_520 = 0;
          puVar12 = (undefined2 *)(param_2 + 0x56);
          if (!bVar1) {
            puVar12 = (undefined2 *)(param_2 + 0x2e);
          }
          puVar22 = &UNK_130016674;
          if (bVar23 != 0) {
            puVar22 = &UNK_13001666c;
          }
          FUN_130007d10(&puStack_530,&UNK_130016680,puVar22,*puVar12);
          puVar22 = &UNK_1300166a0;
          if (lStack_528 != 0) {
            puVar22 = puStack_530;
          }
          func_0x0001300142d1(0xc,*(undefined8 *)(param_2 + 0x10),puVar22);
          if (puStack_530 != (undefined *)0x0) {
            lStack_528 = 0;
            func_0x000130014217();
          }
        }
      }
      else {
        if (lStack_560 != 1) {
          puVar21 = uStack_568;
          do {
            puVar21 = puVar21 + 3;
            if (puVar21 == uStack_568 + lStack_560 * 3) goto code_r0x0001300061e4;
          } while (*puVar21 == *uStack_568);
          goto code_r0x000130006247;
        }
code_r0x0001300061e4:
        uVar4 = (uint)*uStack_568;
        uVar15 = (ulonglong)uVar4;
        cVar2 = func_0x0001300141f3(uVar15);
        if (cVar2 == '\0') {
          puVar22 = &UNK_130016660;
          if (bVar23 != 0) {
            puVar22 = &UNK_130016650;
          }
          FUN_130007c60(*(undefined8 *)(param_2 + 0x10),uVar15,puVar22);
          goto code_r0x000130006247;
        }
        if ((uVar4 & 1) != 0) goto code_r0x000130006247;
        uVar4 = func_0x000130014247(uVar4,4);
        if (((uVar4 & 0x600) == 0x200) && (uVar14 = func_0x000130014241(uVar15), uVar14 != uVar15))
        goto code_r0x000130006247;
code_r0x00013000635f:
        cVar2 = func_0x00013001424d(uVar15);
        if (cVar2 != '\0') {
          uVar4 = func_0x000130014247(uVar15,0);
          if ((uVar4 & 0x600) == 0x600) {
code_r0x00013000642e:
            func_0x0001300142a1(param_2,uVar15,0,(bVar23 ^ 1) * '\x02' + '\x11');
            if (bVar23 != 0) {
              FUN_130005740(uVar15);
            }
            uVar4 = func_0x000130014247(uVar15,0);
            if ((uVar4 & 0x600) != 0x600) {
              func_0x000130014259(uVar15,0,1,0);
              func_0x0001300142b3(uVar15,0);
            }
            func_0x0001300142cb(uVar15,uVar15 + 1,0x14);
            uStack_588 = CONCAT44(uStack_588._4_4_,0x364);
            uStack_570 = uVar15;
            func_0x00013001422f(*(undefined8 *)(param_1 + 0x78),*(undefined8 *)(param_2 + 0x10),
                                &uStack_570,8);
          }
          else {
            func_0x000130001000(auStack_328);
            iVar5 = func_0x000130014205(auStack_328,uVar15);
            if (bVar23 == 0) {
              if (0 < iVar5) {
                if ((sStack_310 - 0x1aU & 0xfffd) == 0) {
                  if ((byte)(cStack_307 - 6U) < 8) {
                    bVar3 = cStack_307 - 6;
                  }
                  else {
                    bVar3 = cStack_307 - 0xe;
                    if (7 < (byte)(cStack_307 - 0xeU)) {
                      bVar3 = 0;
                    }
                  }
                  if ((bVar3 & 2) != 0) goto code_r0x00013000642e;
                }
                if ((sStack_310 == 0x1e0) ||
                   ((((sStack_310 == 0x72 && (cStack_307 == '\x03')) && (cStack_2af == '\x05')) &&
                    (iStack_2a8 < 0)))) goto code_r0x00013000642e;
              }
            }
            else if (0 < iVar5) goto code_r0x00013000642e;
          }
        }
      }
      func_0x000130001000(auStack_1b8);
      lVar9 = func_0x0001300142b9(auStack_1b8,*(undefined8 *)(param_2 + 0x10));
      if (((lVar9 != -1) && (sStack_1a0 == 0x5d)) &&
         (puVar8 = (undefined8 *)func_0x00013001427d(lVar9), puVar8 != (undefined8 *)0x0)) {
        if (((ulonglong)puVar8[1] <= *(ulonglong *)(param_2 + 0x10)) ||
           ((ulonglong)puVar8[1] <
            (ulonglong)*(ushort *)(param_2 + 0x1a) + *(longlong *)(param_2 + 0x10))) {
          func_0x000130014283(*puVar8);
        }
      }
      if (uStack_568 != (ulonglong *)0x0) {
        lStack_560 = 0;
        func_0x000130014217();
      }
    }
  }
code_r0x000130005fa4:
  plVar10 = (longlong *)func_0x00013001427d(*(undefined8 *)(param_2 + 0x10));
  if (plVar10 != (longlong *)0x0) {
    cVar2 = func_0x0001300141ed(10,0x1000);
    if ((cVar2 == '\0') || (iVar5 = func_0x0001300142c5(), iVar5 != 0x28)) {
      cVar2 = func_0x0001300141ed(10,0x1000);
      if (cVar2 != '\0') goto code_r0x0001300065d4;
    }
    else {
      cVar2 = func_0x0001300142ef(plVar10,*(undefined8 *)(param_2 + 0x10));
      if (cVar2 == '\0') {
code_r0x0001300065d4:
        FUN_130007db0(param_1,plVar10,param_2);
      }
    }
    if (((*(longlong *)(param_2 + 0x10) == *plVar10) &&
        (((*(short *)(param_2 + 0x18) == 0x1a || (*(short *)(param_2 + 0x18) == 0x1c)) &&
         (*(char *)(param_2 + 0x51) == '\x03')))) && (*(short *)(param_2 + 0x56) == 0x1f)) {
      auStack_578[0] = 1;
    }
    else {
      if (((*(short *)(param_2 + 0x18) != 0x19) && (*(short *)(param_2 + 0x18) != 0x1b)) ||
         ((*(char *)(param_2 + 0x51) != '\x03' || (*(short *)(param_2 + 0x56) != 0x1f))))
      goto code_r0x00013000664d;
      auStack_578[0] = 2;
    }
    uStack_588 = CONCAT44(uStack_588._4_4_,0x100);
    func_0x00013001422f(*(undefined8 *)(param_1 + 0x68),*(longlong *)(param_2 + 0x10),auStack_578,1)
    ;
  }
code_r0x00013000664d:
  if (((*(short *)(param_2 + 0x18) == 0x5d) && (*(char *)(param_2 + 0x29) == '\x01')) &&
     (*(short *)(param_2 + 0x2e) == 0x1d)) {
    if (*(char *)(param_2 + 0x51) == '\x05') {
      plVar10 = (longlong *)(param_2 + 0x58);
    }
    else {
      if (*(char *)(param_2 + 0x51) != '\x02') goto code_r0x0001300066a2;
      plVar10 = (longlong *)(param_2 + 0x60);
    }
    lVar9 = *plVar10;
    lVar19 = (ulonglong)*(ushort *)(param_2 + 0x1a) + *(longlong *)(param_2 + 0x10);
    lVar13 = func_0x000130014211(lVar19,0x22);
    if (lVar13 != lVar9) {
      FUN_13000c970(param_1,lVar19,lVar9);
    }
  }
code_r0x0001300066a2:
  if (*(short *)(param_2 + 0x18) != 0x1f) goto code_r0x0001300068c9;
  if ((((*(char *)(param_2 + 0x21) == '\x02') && (*(char *)(param_2 + 0x29) == '\x01')) &&
      (*(short *)(param_2 + 0x2e) == 0x1d)) &&
     (lVar9 = func_0x000130014211(*(undefined8 *)(param_2 + 0x10),0x22), lVar9 != -1)) {
    uVar15 = *(longlong *)(param_2 + 0x10) + lVar9;
    lVar9 = (ulonglong)*(ushort *)(param_2 + 0x1a) + *(longlong *)(param_2 + 0x10);
    uVar14 = func_0x000130014211(lVar9,0x22);
    if (uVar14 != (uVar15 & 0xffffffff)) {
      FUN_13000c970(param_1,lVar9,uVar15 & 0xffffffff);
    }
  }
  if (*(short *)(param_2 + 0x18) != 0x1f) goto code_r0x0001300068c9;
  if (((*(char *)(param_2 + 0x21) == '\0') && (*(char *)(param_2 + 0x29) == '\x01')) &&
     ((*(short *)(param_2 + 0x2e) == 0x1d &&
      ((*(char *)(param_2 + 0x51) == '\x01' && (*(char *)(param_2 + 0x79) == '\x01')))))) {
    sVar18 = *(short *)(param_2 + 0x56);
    if ((sVar18 != 0x1d) ||
       (sVar17 = *(short *)(param_2 + 0x7e), *(short *)(param_2 + 0x7e) == 0x1d)) {
      if ((*(short *)(param_2 + 0x7e) != 0x1d) || (sVar18 == 0x1d)) goto code_r0x0001300067bb;
      sVar17 = sVar18;
    }
    iVar5 = func_0x0001300142f5(&uStack_570,*(undefined8 *)(param_2 + 0x10),sVar17);
    if ((iVar5 == 1) &&
       (lVar9 = func_0x000130014211(*(undefined8 *)(param_2 + 0x10),0x22), lVar9 != -1)) {
      uVar4 = (int)uStack_570 + (int)lVar9;
      lVar9 = (ulonglong)*(ushort *)(param_2 + 0x1a) + *(longlong *)(param_2 + 0x10);
      uVar15 = func_0x000130014211(lVar9,0x22);
      if (uVar15 != uVar4) {
        FUN_13000c970(param_1,lVar9,uVar4);
      }
    }
  }
code_r0x0001300067bb:
  if ((((((*(short *)(param_2 + 0x18) == 0x1f) && (*(char *)(param_2 + 0x21) == '\0')) &&
        (*(char *)(param_2 + 0x29) == '\x01')) &&
       ((*(short *)(param_2 + 0x2e) != 0x1d && (*(char *)(param_2 + 0x51) == '\x01')))) &&
      (*(char *)(param_2 + 0x79) == '\x01')) && ((*(byte *)(param_1 + 0xa8) & 8) != 0)) {
    sVar18 = *(short *)(param_2 + 0x56);
    if ((sVar18 == 0x1d) && (*(short *)(param_2 + 0x7e) != 0x1d)) {
      iVar5 = 1;
      sVar18 = *(short *)(param_2 + 0x7e);
    }
    else {
      if ((*(short *)(param_2 + 0x7e) != 0x1d) || (sVar18 == 0x1d)) goto code_r0x0001300068c9;
      iVar5 = 2;
    }
    lVar9 = func_0x000130014211(*(undefined8 *)(param_2 + 0x10),0x22);
    if ((lVar9 != -1) &&
       (iVar6 = func_0x0001300142f5(&uStack_570,*(undefined8 *)(param_2 + 0x10),sVar18), iVar6 == 1)
       ) {
      uVar15 = (ulonglong)(uint)((int)uStack_570 + (int)lVar9);
      cVar2 = func_0x0001300141f3();
      if (cVar2 != '\0') {
        pcVar16 = (char *)(param_2 + 0x52);
        if (iVar5 != 1) {
          pcVar16 = (char *)(param_2 + 0x7a);
        }
        func_0x0001300142a7(param_2,uVar15,(int)*pcVar16,1);
        uStack_588 = CONCAT44(uStack_588._4_4_,0x364);
        uStack_538 = uVar15;
        func_0x00013001422f(*(undefined8 *)(param_1 + 0x78),*(undefined8 *)(param_2 + 0x10),
                            &uStack_538,8);
      }
    }
  }
code_r0x0001300068c9:
  if (((*(short *)(param_2 + 0x18) == 0x47) && (*(char *)(param_2 + 0x51) == '\x05')) &&
     (*(longlong *)(param_2 + 0x58) == 0x380)) {
    uStack_568 = (ulonglong *)0x0;
    lStack_560 = 0;
    uStack_558 = 0;
    uStack_550 = uStack_550 & 0xffffff00;
    uStack_588 = uStack_588 & 0xffffffff00000000;
    cVar2 = FUN_1300137f0(&uStack_568,*(undefined2 *)(param_2 + 0x2e),
                          *(undefined8 *)(param_2 + 0x10),param_1);
    if (((cVar2 != '\0') && ((byte)((char)uStack_550 - 10U) < 2)) && ((char)uStack_550 != '\0')) {
      if (lStack_560 == 1) {
code_r0x00013000696e:
        uVar15 = *uStack_568 & 0xfffffffc;
        lVar13 = (ulonglong)*(ushort *)(param_2 + 0x1a) + *(longlong *)(param_2 + 0x10);
        lVar9 = func_0x000130014211(lVar13,0x23);
        if ((lVar9 == -1) && (*(longlong *)(param_1 + 0xb0) == -1)) {
          FUN_13000cb90(param_1,lVar13,uVar15);
        }
        cVar2 = func_0x0001300141f3(uVar15);
        if (cVar2 != '\0') {
          uStack_588 = CONCAT44(uStack_588._4_4_,0x364);
          uStack_538 = uVar15;
          func_0x00013001422f(*(undefined8 *)(param_1 + 0x78),*(undefined8 *)(param_2 + 0x10),
                              &uStack_538,8);
        }
      }
      else {
        puVar21 = uStack_568;
        do {
          puVar21 = puVar21 + 3;
          if (puVar21 == uStack_568 + lStack_560 * 3) goto code_r0x00013000696e;
        } while (*puVar21 == *uStack_568);
      }
    }
    lVar9 = func_0x000130014229(*(undefined8 *)(param_1 + 0x78),*(undefined8 *)(param_2 + 0x10),
                                0x364);
    if ((lVar9 != -1) && (cVar2 = func_0x0001300141f3(lVar9), cVar2 != '\0')) {
      func_0x00013001428f(*(undefined8 *)(param_2 + 0x10),lVar9,1);
    }
    if (uStack_568 != (ulonglong *)0x0) {
      lStack_560 = 0;
      func_0x000130014217();
    }
  }
  if (uStack_540 == 0) {
    func_0x000130014289(*(longlong *)(param_2 + 0x10),
                        (ulonglong)*(ushort *)(param_2 + 0x1a) + *(longlong *)(param_2 + 0x10),0x15)
    ;
  }
  FUN_130014520(uStack_48 ^ (ulonglong)auStack_5a8);
  return;
}

