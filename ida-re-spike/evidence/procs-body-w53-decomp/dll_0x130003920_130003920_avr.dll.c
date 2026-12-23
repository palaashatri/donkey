// requested: 0x130003920
// resolved: FUN_130003920 @ 130003920


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_130003920(longlong param_1,longlong param_2,longlong *param_3)

{
  char cVar1;
  undefined2 uVar2;
  uint uVar3;
  int iVar4;
  ulonglong uVar5;
  longlong lVar6;
  undefined8 *puVar7;
  longlong lVar8;
  longlong lVar9;
  undefined8 uVar10;
  undefined *puVar11;
  ulonglong uVar12;
  undefined *puVar13;
  longlong unaff_GS_OFFSET;
  undefined1 auStack_108 [32];
  undefined *puStack_e8;
  undefined4 uStack_e0;
  undefined8 auStack_d8 [2];
  undefined1 auStack_c8 [144];
  ulonglong uStack_38;
  
  uStack_38 = _DAT_13000b100 ^ (ulonglong)auStack_108;
  if (3000 < param_2) goto code_r0x000130003ee6;
  if (param_2 == 3000) {
    *(int *)(param_1 + 0x140) = (int)*param_3;
    *(char *)(param_1 + 0x15c) = (char)param_3[1];
    *(undefined1 *)(param_1 + 0x15d) = 1;
    goto code_r0x000130003ee6;
  }
  switch(param_2) {
  case 0:
    func_0x0001300053d8(param_1 + 0x78,&UNK_1300088c0,0,1);
    func_0x00013000547a(3,param_1 + 0xe8,&LPH,0);
    *(code **)(param_1 + 0x120) = FUN_1300033a0;
    uVar2 = func_0x000130005504();
    *(undefined2 *)(param_1 + 0x138) = uVar2;
    uVar3 = func_0x0001300053fc(&UNK_1300084b0);
    *(uint *)(param_1 + 0x13c) = uVar3;
    *(uint *)(param_1 + 0x118) = uVar3 | 0x40;
    break;
  case 1:
    *(undefined4 *)(param_1 + 0x118) = 0x40;
    func_0x000130005402(*(undefined4 *)(param_1 + 0x13c));
    func_0x00013000550a(*(undefined2 *)(param_1 + 0x138));
    func_0x000130005480(3,param_1 + 0xe8);
    FUN_130003540(param_1 + 0xa0);
    func_0x0001300054a4(uRam000000013000b180);
    break;
  default:
    goto code_r0x000130003ee6;
  case 4:
    puVar7 = (undefined8 *)func_0x000130005426();
    if (puVar7 != (undefined8 *)0x0) {
      if (*(int *)(param_1 + 0x140) == 0) {
        func_0x000130005438(puVar7,&UNK_130008700,0);
      }
      auStack_d8[0] = func_0x0001300053f0(*puVar7);
      puStack_e8 = (undefined *)CONCAT44(puStack_e8._4_4_,0x41);
      func_0x0001300053e4(*(undefined8 *)(param_1 + 0x78),0xffffffffffffffff,auStack_d8,8);
    }
    if (((*(int *)(param_1 + 0x140) == 0) || (cVar1 = FUN_1300047d0(param_1), cVar1 == '\0')) &&
       (FUN_130004af0(param_1,4), *(int *)(param_1 + 0x140) == 0)) {
      lVar6 = func_0x00013000536c(0x14);
      uVar12 = lVar6 + 0xfffffU & 0xfffffffffff00000;
      if ((*(int *)(param_1 + 0x158) != 0) &&
         (lVar6 = FUN_130003350(0,&UNK_1300088f4,&UNK_1300088c8), lVar6 != 0)) {
        uStack_e0 = 0;
        puStack_e8 = &UNK_13000802c;
        func_0x00013000541a(uVar12 >> 4,uVar12,*(uint *)(param_1 + 0x158) + uVar12,&UNK_130008688);
        lVar6 = func_0x0001300054f8(lVar6,0);
        if (lVar6 != 0) {
          uVar5 = func_0x0001300054f2(lVar6);
          puStack_e8 = (undefined *)((ulonglong)puStack_e8 & 0xffffffff00000000);
          if (*(uint *)(param_1 + 0x158) < uVar5) {
            uVar5 = (ulonglong)*(uint *)(param_1 + 0x158);
          }
          func_0x0001300054bc(lVar6,0,uVar12,uVar5 + uVar12);
          func_0x0001300054fe(lVar6);
          break;
        }
      }
    }
    goto code_r0x000130003ee6;
  case 5:
  case 0x56:
    lVar6 = func_0x0001300053de(**(undefined8 **)(param_1 + 0xd8),param_1 + 0x88,0xffffffffffffffff,
                                0x53);
    if (0 < lVar6) {
      FUN_130003190(param_1 + 0x80,0);
    }
    puVar7 = (undefined8 *)func_0x00013000542c(&UNK_1300086f4);
    if (puVar7 != (undefined8 *)0x0) {
      *(undefined8 *)(param_1 + 0x148) = *puVar7;
      break;
    }
    goto code_r0x000130003ee6;
  case 8:
    lVar6 = param_3[2];
    puVar7 = (undefined8 *)param_3[3];
    lVar8 = param_3[4];
    if (*param_3 == 0) {
      FUN_130004af0(param_1,4);
    }
    else {
      iVar4 = func_0x0001300065b0(*param_3,&UNK_130008848);
      if (iVar4 == 0) {
        if ((int)param_3[1] == 1) {
          if ((lVar6 == 0) || (lVar9 = func_0x0001300065b6(lVar6), lVar9 == 0)) {
            *(undefined8 *)(param_1 + 0x90) = 0;
          }
          else {
            FUN_130002130(param_1 + 0x88,lVar6,lVar9);
          }
          if ((char)lVar8 != '\0') {
            puVar11 = &UNK_130007599;
            if (*(longlong *)(param_1 + 0x90) == 0) {
              puVar13 = &UNK_130007599;
            }
            else {
              puVar13 = *(undefined **)(param_1 + 0x88);
              if (puVar13 == (undefined *)0x0) break;
            }
            lVar6 = func_0x0001300065b6(puVar13);
            if (lVar6 == 0) {
              *(undefined8 *)(param_1 + 0x90) = 0;
            }
            else {
              FUN_130002130(param_1 + 0x88,puVar13,lVar6);
            }
            if (*(longlong *)(param_1 + 0x90) != 0) {
              puVar11 = *(undefined **)(param_1 + 0x88);
            }
            puStack_e8 = (undefined *)CONCAT44(puStack_e8._4_4_,0x53);
            func_0x0001300053e4(**(undefined8 **)(param_1 + 0xd8),0xffffffffffffffff,puVar11,0);
            FUN_130003190(param_1 + 0x80,0);
          }
          break;
        }
        uVar10 = 2;
      }
      else {
        uVar10 = 1;
      }
      if (puVar7 != (undefined8 *)0x0) {
        *puVar7 = uVar10;
      }
    }
    break;
  case 10:
    FUN_130001010(param_1,*param_3);
    break;
  case 0xb:
    FUN_130001b30(param_1,*param_3);
    break;
  case 0xc:
    func_0x000130002260(param_1,*param_3);
    break;
  case 0xd:
    FUN_1300021a0(param_1,*param_3);
    break;
  case 0xe:
    FUN_130002290(param_1,*param_3,param_3[1]);
    break;
  case 0xf:
    _guard_check_icall(*param_3,param_3[1]);
    break;
  case 0x11:
    FUN_130002500(*param_3);
    break;
  case 0x13:
    func_0x0001300028c0(*param_3,param_3[1]);
    break;
  case 0x15:
    lVar6 = *param_3;
    lVar8 = func_0x000130005372(*(undefined8 *)(param_1 + 0x78),*(undefined8 *)(lVar6 + 0x10),0x141)
    ;
    if (lVar8 != 0) {
      func_0x000130005396(auStack_c8,0x88,*(undefined8 *)(lVar6 + 0x10),0);
      puStack_e8 = auStack_c8;
      FUN_130002480(lVar6,0xffff,&UNK_130008010,
                    *(undefined8 *)(*(longlong *)(param_1 + 0x18) + 0x20));
      break;
    }
code_r0x000130003ee6:
    break;
  case 0x5e:
    FUN_130005140(*param_3);
    break;
  case 0x5f:
    func_0x0001300053d8(param_1 + 0x78,&UNK_1300088c0,0,1);
    break;
  case 0x60:
    if ((*(int *)(*(longlong *)(*(longlong *)(unaff_GS_OFFSET + 0x58) + (ulonglong)__tls_index * 8)
                 + 4) < iRam000000013000b1f0) &&
       (FUN_130005710(0x13000b1f0), iRam000000013000b1f0 == -1)) {
      uRam000000013000b190 = *(undefined8 *)(param_1 + 0x78);
      uRam000000013000b1a0 = 0xffffffffffffffff;
      uRam000000013000b198 = 0x53;
      uRam000000013000b1a8 = *(undefined8 *)(param_1 + 0x78);
      uRam000000013000b1b0 = 0x2241;
      uRam000000013000b1b8 = 0xffffffffffffffff;
      uRam000000013000b1c0 = *(undefined8 *)(param_1 + 0x78);
      uRam000000013000b1c8 = 0x241;
      uRam000000013000b1d0 = 0;
      uRam000000013000b1d8 = *(undefined8 *)(param_1 + 0x78);
      uRam000000013000b1e0 = 0x1066;
      uRam000000013000b1e8 = 0;
      FUN_1300056a4(0x13000b1f0);
    }
    func_0x00013000551c(param_3,0x13000b190,4);
  }
  FUN_1300055c0(uStack_38 ^ (ulonglong)auStack_108);
  return;
}

