// requested: apply_tinfo
// resolved: apply_tinfo @ 1002708c0


ulonglong apply_tinfo(undefined8 param_1,undefined8 param_2,uint param_3)

{
  undefined8 *puVar1;
  ulonglong uVar2;
  char cVar3;
  byte bVar4;
  undefined1 uVar5;
  int iVar6;
  ulonglong uVar7;
  ulonglong uVar8;
  longlong lVar9;
  undefined8 uVar10;
  byte bVar11;
  ulonglong uVar12;
  ulonglong *puVar13;
  undefined4 uVar14;
  undefined8 in_stack_fffffffffffffe10;
  ulonglong uStack_1e8;
  ulonglong uStack_1e0;
  ulonglong uStack_1d8;
  undefined8 uStack_1d0;
  ulonglong auStack_1c8 [5];
  undefined8 uStack_1a0;
  undefined4 uStack_198;
  undefined1 auStack_190 [56];
  undefined8 uStack_158;
  undefined8 auStack_148 [34];
  
                    /* 0x2708c0  61  apply_tinfo */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  uStack_1d8 = uStack_1d8 & 0xffffffff00000000;
  if (((param_3 & 1) == 0) && (uVar7 = func_0x00010007c440(param_1), ((uint)uVar7 >> 0x19 & 1) != 0)
     ) {
    return uVar7 & 0xffffffffffffff00;
  }
  auStack_1c8[0] = 0;
  uStack_1a0 = 1;
  uStack_198 = 0xffffffff;
  uStack_1e8 = 0;
  copy_tinfo_t(&uStack_1e8,param_2);
  FUN_1000cfb50(auStack_1c8,&uStack_1e8);
  uVar7 = FUN_10006d8f0(puVar1,param_1,4);
  uVar12 = (ulonglong)((uint)uVar7 & 0x600);
  if (((uVar12 == 0x600) && (cVar3 = is_spec_ea(param_1), cVar3 == '\0')) &&
     (bVar4 = get_tinfo_property(uStack_1e8,2), (bVar4 & 0xf) != 0xc)) {
    FUN_10006e3c0(&uStack_1e8,&uStack_1d8);
    bVar4 = get_tinfo_property(uStack_1d8,2);
    uVar8 = uStack_1e8;
    if ((bVar4 & 0xf) != 0xc) {
      clear_tinfo_t(&uStack_1d8);
      goto code_r0x000100263fe3;
    }
    uStack_1e8 = uStack_1d8;
    uStack_1d8 = uVar8;
    clear_tinfo_t(&uStack_1d8);
  }
  func_0x00010007ecb0(param_1,0xc2000000,(param_3 & 1) << 0x19);
  cVar3 = FUN_100204480(puVar1,param_1,&uStack_1e8,1,1);
  if ((cVar3 != '\0') &&
     (uVar8 = func_0x0001000e1ea0(0,uStack_1e8,0), uStack_1d8 = uVar8, (char)uStack_1e8 != '\0')) {
code_r0x000100264080:
    bVar4 = get_tinfo_property(uStack_1e8,2);
    if (((4 < uVar8) && (((bVar4 & 0xf) != 0xc && ((bVar4 & 0xf) != 0xd)))) &&
       (cVar3 = is_spec_ea(param_1), cVar3 != '\0')) goto code_r0x0001002645cf;
    uVar14 = (undefined4)((ulonglong)in_stack_fffffffffffffe10 >> 0x20);
    switch(bVar4 & 0xf) {
    case 0:
    case 1:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
      goto code_r0x0001002641aa;
    case 2:
      cVar3 = is_spec_ea(param_1);
      if (cVar3 == '\0') {
        iVar6 = getinf(99);
        if ((iVar6 == 0xb0) || (iVar6 == 0x100)) {
          uStack_1e0 = 0;
          uStack_1d8 = 0;
          uStack_1d0 = 0;
          copy_tinfo_t(&uStack_1d8,&uStack_1e8);
          cVar3 = create_tinfo(&uStack_1e0,0xb,0xb,&uStack_1d8);
          clear_tinfo_t(&uStack_1d8);
          if ((cVar3 == '\0') ||
             (cVar3 = FUN_100204480(puVar1,param_1,&uStack_1e0,1,1), cVar3 == '\0')) {
            uVar7 = 0;
          }
          else {
            uVar7 = 1;
          }
          clear_tinfo_t(&uStack_1e0);
          goto code_r0x000100263fe5;
        }
        if ((((bVar4 & 0x3f) == 0x32) || ((bVar4 & 0x3f) == 0x12)) &&
           (cVar3 = FUN_10026bd00(puVar1,param_1,uVar8,uVar7,&uStack_1e8,CONCAT44(uVar14,param_3)),
           cVar3 != '\0')) break;
      }
code_r0x0001002641aa:
      if ((uVar12 == 0) && (cVar3 = FUN_100265770(param_1,uStack_1d8,uVar8), cVar3 == '\0'))
      goto code_r0x000100263fe3;
      if (((uVar7 & 0xf00000) == 0) && ((bVar4 & 0x30) == 0x30)) {
        if ((bVar4 & 0xf) == 2) {
          func_0x00010007ead0(param_1,0x33333303300000,0);
        }
        else if ((bVar4 & 0xf) == 7) {
          FUN_100074640(puVar1,param_1,0);
        }
      }
      break;
    case 9:
      if (((uVar12 == 0) || ((cVar3 = func_0x0001000707f0(uVar7), cVar3 != '\0' && (uVar8 == 4))))
         || (((cVar3 = func_0x00010004bc00(uVar7), cVar3 != '\0' && (uVar8 == 8)) ||
             ((cVar3 = func_0x00010002c4b0(uVar7), cVar3 != '\0' &&
              (cVar3 = is_problem_present(0xd,param_1), cVar3 != '\0')))))) {
        bVar11 = bVar4 & 0x30;
        if ((bVar4 & 0x30) == 0) {
          create_data(param_1,0x80000000,uVar8,0xffffffffffffffff);
        }
        else if (bVar11 == 0x10) {
code_r0x000100264385:
          create_data(param_1,0x90000000,uVar8,0xffffffffffffffff);
        }
        else if (bVar11 == 0x20) {
          lVar9 = FUN_1000bd4e0(puVar1[2]);
          if (lVar9 == *(longlong *)(puVar1[2] + 0x78)) {
            create_data(param_1,0x40000000,uVar8,0xffffffffffffffff);
          }
          else {
            if (lVar9 == 8) goto code_r0x000100264385;
            create_data(param_1,0,uVar8,0xffffffffffffffff);
          }
        }
        else {
          if (bVar11 != 0x30) goto code_r0x000100263fe3;
          uVar10 = 0x40000000;
          if ((*(uint *)(puVar1[2] + 8) & 0x8000000) == 0) {
            uVar10 = 0x10000000;
          }
          create_data(param_1,uVar10,uVar8,0xffffffffffffffff);
        }
      }
      break;
    case 10:
      if ((((uVar12 == 0) || ((cVar3 = func_0x00010002fe70(uVar7), cVar3 != '\0' && (uVar8 == 4))))
          || ((cVar3 = func_0x00010002fe40(uVar7), cVar3 != '\0' && (uVar8 == 8)))) &&
         (cVar3 = FUN_100265770(param_1,uStack_1d8,uVar8), cVar3 == '\0'))
      goto code_r0x000100263fe3;
      if (((uVar7 & 0xf00000) == 0) && (lVar9 = FUN_1000c1230(puVar1,param_1,0), lVar9 != -1)) {
        uVar5 = func_0x0001000c3ed0(param_1);
        op_offset(param_1,0,uVar5,0xffffffffffffffff,lVar9,0);
      }
      uStack_1e0 = 0;
      uStack_1d8 = CONCAT44(uStack_1d8._4_4_,4);
      uStack_1e0 = get_tinfo_property(uStack_1e8,9);
      copy_tinfo_t(&uStack_1e8,&uStack_1e0);
      clear_tinfo_t(&uStack_1e0);
      bVar4 = get_tinfo_property(uStack_1e8,2);
      if ((bVar4 & 0xf) == 0xc) {
        uVar10 = 1;
        goto code_r0x0001002644aa;
      }
      break;
    case 0xb:
      if (uVar12 != 0) break;
      uStack_1d8 = CONCAT44(uStack_1d8._4_4_,1);
      uStack_1e0 = uVar12;
      uStack_1e0 = get_tinfo_property(uStack_1e8,0x121);
      copy_tinfo_t(&uStack_1e8,&uStack_1e0);
      clear_tinfo_t(&uStack_1e0);
      uStack_1d8 = func_0x0001000e1ea0(0,uStack_1e8,0);
      if ((char)uStack_1e8 == '\0') goto code_r0x000100263fe3;
      goto code_r0x000100264080;
    case 0xc:
      uVar10 = 0;
code_r0x0001002644aa:
      cVar3 = FUN_100263830(*puVar1,param_1,&uStack_1e8,param_3,uVar10);
joined_r0x0001002645c9:
      if (cVar3 == '\0') goto code_r0x000100263fe3;
      break;
    case 0xd:
      puVar13 = &uStack_1e8;
      cVar3 = FUN_100267650(puVar1,&uStack_1d8,&uStack_1e0,auStack_148,puVar13,0);
      if (cVar3 == '\0') goto code_r0x000100263fe3;
      cVar3 = is_spec_ea(param_1);
      uVar2 = uStack_1e0;
      if (cVar3 == '\0') {
        cVar3 = func_0x00010002fea0(uStack_1e0);
        if (cVar3 != '\0') {
          if (uVar12 != 0x600) {
            cVar3 = create_data(param_1,0x60000800,uVar8,auStack_148[0]);
            goto joined_r0x0001002645c9;
          }
          goto code_r0x000100263fe3;
        }
        if (((uint)uVar2 & 0xf00000) != 0x800000) {
          if (uVar12 == 0) {
            uStack_158 = 0;
            cVar3 = FUN_100068080(puVar1,param_1,uVar2,uVar8,0xffffffffffffffff,auStack_190);
            goto joined_r0x0001002645c9;
          }
          break;
        }
        if ((uVar12 == 0) && (cVar3 = FUN_100265770(param_1,uStack_1d8,uVar8), cVar3 == '\0'))
        goto code_r0x000100263fe3;
        if ((uVar7 & 0xf00000) == 0) {
          FUN_1000e8940(puVar1,param_1,0,auStack_148[0],(ulonglong)puVar13 & 0xffffffffffffff00);
        }
      }
      break;
    default:
      goto code_r0x000100263fe3;
    }
code_r0x0001002645cf:
    FUN_1001f5530(auStack_1c8,param_1,uVar8,param_2);
    uVar7 = 1;
    goto code_r0x000100263fe5;
  }
code_r0x000100263fe3:
  uVar7 = 0;
code_r0x000100263fe5:
  clear_tinfo_t(&uStack_1e8);
  return uVar7;
}

