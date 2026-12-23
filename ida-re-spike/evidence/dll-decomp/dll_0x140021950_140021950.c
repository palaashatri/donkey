// requested: 0x140021950
// resolved: FUN_140021950 @ 140021950


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_140021950(longlong param_1,undefined8 param_2)

{
  code *pcVar1;
  char cVar2;
  byte bVar3;
  char cVar4;
  int iVar5;
  longlong lVar6;
  ulonglong *puVar7;
  ulonglong uVar8;
  undefined *puVar9;
  longlong *plVar10;
  undefined4 *puVar11;
  ulonglong uVar12;
  uint uVar13;
  longlong lVar14;
  ulonglong uVar15;
  undefined8 uVar16;
  ushort uVar17;
  undefined1 auStack_118 [32];
  longlong lStack_f8;
  byte bStack_f0;
  longlong lStack_e8;
  char cStack_e0;
  undefined8 *puStack_d8;
  longlong lStack_d0;
  ulonglong uStack_c8;
  undefined *puStack_c0;
  longlong lStack_b8;
  undefined8 uStack_b0;
  longlong lStack_a8;
  ulonglong uStack_a0;
  ulonglong uStack_98;
  undefined4 uStack_88;
  char cStack_84;
  char cStack_83;
  undefined2 uStack_82;
  undefined8 uStack_80;
  undefined2 uStack_78;
  short sStack_76;
  undefined4 uStack_74;
  longlong lStack_70;
  longlong lStack_68;
  longlong lStack_60;
  undefined4 uStack_58;
  undefined2 uStack_54;
  ushort uStack_52;
  ushort uStack_50;
  ushort uStack_4e;
  ushort uStack_4c;
  undefined2 uStack_4a;
  ulonglong uStack_38;
  
  uStack_38 = _DAT_14006e100 ^ (ulonglong)auStack_118;
  iVar5 = func_0x000140049448(param_2,&UNK_1400673fc);
  if ((iVar5 == 0) && (param_1 != 0)) {
    cVar2 = func_0x000140047f2a(3,0x20);
    cStack_e0 = cVar2;
    bVar3 = func_0x000140047f2a(3,4);
    _uStack_88 = CONCAT26(1,CONCAT15(cVar2 + '\x01',CONCAT14(bVar3 + 1,0x464c457f)));
    uStack_80 = 0;
    uStack_78 = 2;
    bStack_f0 = bVar3;
    lVar6 = func_0x000140048014();
    switch(*(undefined4 *)(lVar6 + 4)) {
    case 0:
      sStack_76 = 3;
      if (bVar3 != 0) {
        sStack_76 = 0x3e;
      }
      break;
    default:
      FUN_140001cd0(&UNK_140067400);
      goto code_r0x0001400223e9;
    case 2:
      sStack_76 = 7;
      break;
    case 7:
      sStack_76 = 4;
      break;
    case 9:
      sStack_76 = 0x46;
      break;
    case 0xb:
      sStack_76 = 0x35;
      break;
    case 0xc:
      sStack_76 = 8;
      break;
    case 0xd:
      sStack_76 = 0x28;
      if (bVar3 != 0) {
        sStack_76 = 0xb7;
      }
      break;
    case 0xf:
      sStack_76 = bVar3 + 0x14;
      break;
    case 0x12:
      sStack_76 = 0x2a;
      break;
    case 0x15:
      sStack_76 = 0x2e;
      break;
    case 0x17:
      sStack_76 = 2;
      if (bVar3 != 0) {
        sStack_76 = 0x2b;
      }
      break;
    case 0x18:
      sStack_76 = -0x6fda;
      break;
    case 0x19:
      sStack_76 = 0xf;
      break;
    case 0x1b:
      sStack_76 = 0x2c;
      break;
    case 0x1f:
      sStack_76 = 0x32;
      break;
    case 0x20:
      sStack_76 = 0x13;
      break;
    case 0x25:
      sStack_76 = 0x58;
      break;
    case 0x2a:
      sStack_76 = 0x43;
      break;
    case 0x2b:
      sStack_76 = 0x54;
      break;
    case 0x3f:
      sStack_76 = 0xc3;
    }
    lVar6 = 0x34;
    if (bVar3 != 0) {
      lVar6 = 0x40;
    }
    lStack_a8 = 0;
    uStack_a0 = 0;
    uStack_98 = 0;
    puStack_d8 = (undefined8 *)0x0;
    lStack_d0 = 0;
    uStack_c8 = 0;
    lStack_e8 = lVar6;
    puVar7 = (ulonglong *)func_0x0001400481a0();
    if (puVar7 != (ulonglong *)0x0) {
      do {
        cVar2 = func_0x000140047f36(*puVar7);
        if ((cVar2 == '\x01') || (cVar2 = func_0x000140047f36(*puVar7), cVar2 == '\n')) {
          puStack_c0 = (undefined *)0x0;
          lStack_b8 = 0;
          uStack_b0 = 0;
          func_0x000140048026(&puStack_c0,puVar7,0);
          puVar9 = &UNK_14004b800;
          if (lStack_b8 != 0) {
            puVar9 = puStack_c0;
          }
          FUN_1400027c0(&UNK_140067420,puVar9);
          if (puStack_c0 != (undefined *)0x0) {
            lStack_b8 = 0;
            func_0x000140047ef4();
            puStack_c0 = (undefined *)0x0;
            uStack_b0 = 0;
          }
        }
        else {
          uVar8 = *puVar7;
          if (uVar8 < puVar7[1]) {
            do {
              cVar2 = func_0x000140047f3c(uVar8);
              uVar12 = uVar8;
              if (cVar2 == '\0') {
                uVar12 = func_0x0001400481b2(uVar8,puVar7[1],&UNK_14002a660,0);
                if ((uVar12 == 0xffffffffffffffff) || (puVar7[1] <= uVar12)) break;
                FUN_1400027c0(&UNK_140067480,uVar8,uVar12);
              }
              cVar2 = func_0x000140047f3c(uVar12);
              if (cVar2 == '\0') {
                if (*under_debugger_exref == (code)0x0) {
                  func_0x000140047ff0(0x4e98);
                  pcVar1 = (code *)swi(3);
                  (*pcVar1)();
                  return;
                }
                pcVar1 = (code *)swi(3);
                (*pcVar1)();
                return;
              }
              uVar8 = func_0x0001400481b2(uVar12,puVar7[1],&UNK_14002a670,0);
              if ((uVar8 == 0xffffffffffffffff) || (puVar7[1] < uVar8)) {
                uVar8 = puVar7[1];
              }
              if (uStack_98 < uStack_a0 + 1) {
                lStack_a8 = func_0x000140047f00(&lStack_a8);
              }
              puVar11 = (undefined4 *)(uStack_a0 * 0x38 + lStack_a8);
              uStack_a0 = uStack_a0 + 1;
              *(longlong *)(puVar11 + 2) = lVar6;
              *(ulonglong *)(puVar11 + 4) = uVar12;
              *(ulonglong *)(puVar11 + 6) = uVar12;
              lVar14 = uVar8 - uVar12;
              *(longlong *)(puVar11 + 10) = lVar14;
              *(longlong *)(puVar11 + 8) = lVar14;
              uVar16 = func_0x000140025e00((char)puVar7[5]);
              *(undefined8 *)(puVar11 + 0xc) = uVar16;
              puVar11[1] = *(byte *)((longlong)puVar7 + 0x2a) & 7;
              *puVar11 = 1;
              lVar6 = lVar6 + lVar14;
            } while (uVar8 < puVar7[1]);
          }
          else {
            puStack_c0 = (undefined *)0x0;
            lStack_b8 = 0;
            uStack_b0 = 0;
            func_0x000140048026(&puStack_c0,puVar7,0);
            puVar9 = &UNK_14004b800;
            if (lStack_b8 != 0) {
              puVar9 = puStack_c0;
            }
            FUN_1400027c0(&UNK_140067450,puVar9);
            if (puStack_c0 != (undefined *)0x0) {
              lStack_b8 = 0;
              func_0x000140047ef4();
              puStack_c0 = (undefined *)0x0;
              uStack_b0 = 0;
            }
          }
        }
        puVar7 = (ulonglong *)func_0x000140048194(*puVar7);
      } while (puVar7 != (ulonglong *)0x0);
      lVar6 = lStack_e8;
      bVar3 = bStack_f0;
    }
    uVar17 = 0x28;
    lVar14 = 0x20;
    if (uStack_a0 == 0) {
      FUN_140001cd0(&UNK_1400674b0);
      if (puStack_d8 != (undefined8 *)0x0) {
        lStack_d0 = 0;
        func_0x000140047ef4();
        puStack_d8 = (undefined8 *)0x0;
        uStack_c8 = 0;
      }
      if (lStack_a8 != 0) {
        uStack_a0 = 0;
        func_0x000140047ef4();
      }
    }
    else {
      if (uStack_c8 < lStack_d0 + 1U) {
        puStack_d8 = (undefined8 *)func_0x000140047f00(&puStack_d8,puStack_d8,lStack_d0 + 1U,0x40);
      }
      lStack_d0 = lStack_d0 + 1;
      *puStack_d8 = 0;
      puStack_d8[1] = 0;
      puStack_d8[2] = 0;
      puStack_d8[3] = 0;
      puStack_d8[4] = 0;
      puStack_d8[5] = 0;
      puStack_d8[6] = 0;
      puStack_d8[7] = 0;
      lStack_70 = func_0x000140047f90(0x10);
      uStack_74 = 1;
      if (lStack_70 == -1) {
        lStack_70 = 0;
      }
      uStack_58 = 0;
      uStack_54 = (undefined2)lVar6;
      uStack_50 = (ushort)uStack_a0;
      uStack_52 = 0x20;
      if (bVar3 != 0) {
        lVar14 = 0x38;
        uStack_52 = 0x38;
        uVar17 = 0x40;
      }
      uStack_4c = (ushort)lStack_d0;
      lStack_68 = lVar6;
      uStack_4e = uVar17;
      if (0xff00 < uStack_4c) {
        if (*under_debugger_exref == (code)0x0) {
          func_0x000140047ff0(0x4e77);
          pcVar1 = (code *)swi(3);
          (*pcVar1)();
          return;
        }
        pcVar1 = (code *)swi(3);
        (*pcVar1)();
        return;
      }
      uStack_4a = 0;
      lStack_60 = (uStack_a0 & 0xffff) * lVar14 + lVar6;
      func_0x00014004814c(param_1,0,0);
      func_0x000140048140(param_1,&uStack_88,0x10);
      cVar2 = cStack_e0;
      lStack_f8._0_2_ = uStack_78;
      func_0x000140048152(param_1,&lStack_f8,2,cStack_e0);
      lStack_f8._0_4_ = CONCAT22(lStack_f8._2_2_,sStack_76);
      func_0x000140048152(param_1,&lStack_f8,2,cVar2);
      lStack_f8._0_4_ = uStack_74;
      func_0x000140048152(param_1,&lStack_f8,4,cVar2);
      FUN_1400236e0(param_1,lStack_70,cVar2);
      FUN_1400236e0(param_1,lStack_68,cVar2);
      FUN_1400236e0(param_1,lStack_60,cVar2);
      lStack_f8._0_4_ = uStack_58;
      func_0x000140048152(param_1,&lStack_f8,4,cVar2);
      lStack_f8._0_2_ = uStack_54;
      func_0x000140048152(param_1,&lStack_f8,2,cVar2);
      lStack_f8._0_2_ = uStack_52;
      func_0x000140048152(param_1,&lStack_f8,2,cVar2);
      lStack_f8._0_2_ = uStack_50;
      func_0x000140048152(param_1,&lStack_f8,2,cVar2);
      lStack_f8._0_2_ = uStack_4e;
      func_0x000140048152(param_1,&lStack_f8,2,cVar2);
      lStack_f8._0_2_ = uStack_4c;
      func_0x000140048152(param_1,&lStack_f8,2,cVar2);
      lStack_f8._0_4_ = CONCAT22(lStack_f8._2_2_,uStack_4a);
      func_0x000140048152(param_1,&lStack_f8,2,cVar2);
      lVar6 = func_0x000140048146(param_1);
      if (lVar6 != lStack_68) {
        if (*under_debugger_exref == (code)0x0) {
          func_0x000140047ff0(0x4e22);
          pcVar1 = (code *)swi(3);
          (*pcVar1)();
          return;
        }
        pcVar1 = (code *)swi(3);
        (*pcVar1)();
        return;
      }
      uVar8 = (ulonglong)uStack_50;
      lStack_e8 = (ulonglong)uStack_4c * (ulonglong)uStack_4e + uVar8 * uStack_52;
      iVar5 = 0;
      if (uStack_50 != 0) {
        lVar6 = 0;
        do {
          puVar11 = (undefined4 *)(lStack_a8 + lVar6);
          *(longlong *)(puVar11 + 2) = *(longlong *)(puVar11 + 2) + lStack_e8;
          lStack_f8._0_4_ = *puVar11;
          func_0x000140048152(param_1,&lStack_f8,4,cVar2);
          if (bStack_f0 != 0) {
            lStack_f8._0_4_ = puVar11[1];
            func_0x000140048152(param_1,&lStack_f8,4,cVar2);
          }
          FUN_1400236e0(param_1,*(undefined8 *)(puVar11 + 2),cVar2);
          FUN_1400236e0(param_1,*(undefined8 *)(puVar11 + 4),cVar2);
          FUN_1400236e0(param_1,*(undefined8 *)(puVar11 + 6),cVar2);
          FUN_1400236e0(param_1,*(undefined8 *)(puVar11 + 8),cVar2);
          FUN_1400236e0(param_1,*(undefined8 *)(puVar11 + 10),cVar2);
          if (bStack_f0 == 0) {
            lStack_f8._0_4_ = puVar11[1];
            func_0x000140048152(param_1,&lStack_f8,4,cVar2);
          }
          FUN_1400236e0(param_1,*(undefined8 *)(puVar11 + 0xc),cVar2);
          iVar5 = iVar5 + 1;
          lVar6 = lVar6 + 0x38;
          uVar8 = (ulonglong)uStack_50;
        } while (iVar5 < (int)(uint)uStack_50);
      }
      iVar5 = 0;
      if (uStack_4c != 0) {
        lVar6 = 0;
        do {
          puVar11 = (undefined4 *)((longlong)puStack_d8 + lVar6);
          lStack_f8._0_4_ = *puVar11;
          func_0x000140048152(param_1,&lStack_f8,4,cVar2);
          lStack_f8._0_4_ = puVar11[1];
          func_0x000140048152(param_1,&lStack_f8,4,cVar2);
          lStack_e8 = *(longlong *)(puVar11 + 2);
          cVar4 = func_0x000140047f2a(3,4);
          if (cVar4 == '\0') {
            lStack_f8._0_4_ = (undefined4)lStack_e8;
            func_0x000140048152(param_1,&lStack_f8,4,cVar2);
          }
          else {
            func_0x000140048152(param_1,&lStack_e8,8,cVar2);
          }
          lStack_e8 = *(longlong *)(puVar11 + 4);
          cVar4 = func_0x000140047f2a(3,4);
          if (cVar4 == '\0') {
            lStack_f8._0_4_ = (undefined4)lStack_e8;
            uVar16 = 4;
            plVar10 = &lStack_f8;
          }
          else {
            uVar16 = 8;
            plVar10 = &lStack_e8;
          }
          func_0x000140048152(param_1,plVar10,uVar16,cVar2);
          lStack_e8 = *(longlong *)(puVar11 + 6);
          cVar4 = func_0x000140047f2a(3,4);
          if (cVar4 == '\0') {
            lStack_f8._0_4_ = (undefined4)lStack_e8;
            uVar16 = 4;
            plVar10 = &lStack_f8;
          }
          else {
            uVar16 = 8;
            plVar10 = &lStack_e8;
          }
          func_0x000140048152(param_1,plVar10,uVar16,cVar2);
          lStack_e8 = *(longlong *)(puVar11 + 8);
          cVar4 = func_0x000140047f2a(3,4);
          if (cVar4 == '\0') {
            lStack_f8._0_4_ = (undefined4)lStack_e8;
            func_0x000140048152(param_1,&lStack_f8,4,cVar2);
          }
          else {
            func_0x000140048152(param_1,&lStack_e8,8,cVar2);
          }
          lStack_f8._0_4_ = puVar11[10];
          func_0x000140048152(param_1,&lStack_f8,4,cVar2);
          lStack_f8._0_4_ = puVar11[0xb];
          func_0x000140048152(param_1,&lStack_f8,4,cVar2);
          lStack_e8 = *(longlong *)(puVar11 + 0xc);
          cVar4 = func_0x000140047f2a(3,4);
          if (cVar4 == '\0') {
            lStack_f8._0_4_ = (undefined4)lStack_e8;
            uVar16 = 4;
            plVar10 = &lStack_f8;
          }
          else {
            uVar16 = 8;
            plVar10 = &lStack_e8;
          }
          func_0x000140048152(param_1,plVar10,uVar16,cVar2);
          lStack_e8 = *(longlong *)(puVar11 + 0xe);
          cVar4 = func_0x000140047f2a(3,4);
          if (cVar4 == '\0') {
            lStack_f8._0_4_ = (undefined4)lStack_e8;
            uVar16 = 4;
            plVar10 = &lStack_f8;
          }
          else {
            uVar16 = 8;
            plVar10 = &lStack_e8;
          }
          func_0x000140048152(param_1,plVar10,uVar16,cVar2);
          iVar5 = iVar5 + 1;
          lVar6 = lVar6 + 0x40;
        } while (iVar5 < (int)(uint)uStack_4c);
        uVar8 = (ulonglong)uStack_50;
      }
      uVar12 = 0;
      if ((short)uVar8 != 0) {
        uVar15 = uVar12;
        do {
          lVar6 = lStack_a8 + uVar12;
          if (*(longlong *)(lVar6 + 0x20) != 0) {
            func_0x00014004814c(param_1,*(undefined8 *)(lVar6 + 8),0);
            func_0x0001400481fa(param_1,*(undefined8 *)(lVar6 + 8),*(longlong *)(lVar6 + 0x10),
                                *(longlong *)(lVar6 + 0x20) + *(longlong *)(lVar6 + 0x10));
            uVar8 = (ulonglong)uStack_50;
          }
          uVar13 = (int)uVar15 + 1;
          uVar15 = (ulonglong)uVar13;
          uVar12 = uVar12 + 0x38;
        } while ((int)uVar13 < (int)uVar8);
      }
      if (puStack_d8 != (undefined8 *)0x0) {
        lStack_d0 = 0;
        func_0x000140047ef4();
        puStack_d8 = (undefined8 *)0x0;
        uStack_c8 = 0;
      }
      if (lStack_a8 != 0) {
        uStack_a0 = 0;
        func_0x000140047ef4();
      }
    }
  }
code_r0x0001400223e9:
  FUN_140048360(uStack_38 ^ (ulonglong)auStack_118);
  return;
}

