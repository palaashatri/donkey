// requested: get_udm_by_fullname
// resolved: get_udm_by_fullname @ 100200540


/* WARNING: Removing unreachable block (ram,0x0001001f8fbd) */

longlong get_udm_by_fullname(longlong param_1,longlong param_2)

{
  undefined *puVar1;
  char cVar2;
  longlong lVar3;
  undefined *puVar4;
  longlong *plVar5;
  longlong lVar6;
  longlong lVar7;
  longlong lVar8;
  undefined *puVar9;
  undefined8 auStackX_18 [2];
  undefined *puStack_f8;
  undefined *puStack_f0;
  undefined8 uStack_e8;
  undefined *puStack_e0;
  undefined *puStack_d8;
  undefined8 uStack_d0;
  undefined8 uStack_c8;
  undefined8 uStack_c0;
  longlong lStack_b8;
  longlong lStack_b0;
  undefined8 uStack_a8;
  longlong lStack_a0;
  undefined8 uStack_98;
  undefined8 uStack_90;
  undefined8 uStack_88;
  undefined8 uStack_80;
  undefined8 uStack_58;
  undefined4 uStack_50;
  undefined8 uStack_48;
  undefined1 uStack_40;
  
                    /* 0x200540  827  get_udm_by_fullname */
  lVar6 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  puStack_e0 = (undefined *)0x0;
  puStack_d8 = (undefined *)0x0;
  uStack_d0 = 0;
  puVar9 = (undefined *)0x0;
  if ((param_2 != 0) && (lVar3 = func_0x0001015f0dd2(param_2,0x2e), lVar3 != 0)) {
    lVar8 = lVar3 - param_2;
    puStack_f8 = (undefined *)0x0;
    puStack_f0 = (undefined *)0x0;
    uStack_e8 = 0;
    if (lVar8 != 0) {
      puVar9 = (undefined *)(lVar8 + 1);
      if (puVar9 != (undefined *)0x0) {
        puStack_f8 = (undefined *)qvector_reserve(&puStack_f8,0,puVar9,1);
      }
      puStack_f0 = puVar9;
      func_0x0001015f0dc6(puStack_f8,param_2,lVar8);
      puStack_f8[lVar8] = 0;
    }
    uStack_d0 = uStack_e8;
    puVar9 = puStack_f8;
    puStack_e0 = puStack_f8;
    puStack_d8 = puStack_f0;
    lVar3 = lVar3 + 1;
    if (lVar3 != 0) {
      auStackX_18[0] = 0;
      puVar4 = &UNK_10198c24b;
      if (puStack_f0 != (undefined *)0x0) {
        puVar4 = puStack_f8;
      }
      puVar1 = *(undefined **)(lVar6 + 8);
      if (puVar4 == (undefined *)0x0) {
code_r0x0001001f914a:
        lVar6 = -1;
      }
      else {
        uStack_e8 = CONCAT62(uStack_e8._2_6_,0x100);
        puStack_f0 = puVar4;
        if (puVar1 == (undefined *)0x0) {
          puStack_f8 = (undefined *)get_idati();
        }
        else {
          puStack_f8 = puVar1;
        }
        cVar2 = create_tinfo(auStackX_18,0x3d,0x3d,&puStack_f8);
        if ((cVar2 == '\0') ||
           (plVar5 = (longlong *)get_tinfo_property(auStackX_18[0],0x135), plVar5 == (longlong *)0x0
           )) goto code_r0x0001001f914a;
        uStack_c8 = 0;
        uStack_c0 = 0;
        lStack_b8 = 0;
        lStack_b0 = 0;
        uStack_a8 = 0;
        lStack_a0 = 0;
        uStack_98 = 0;
        uStack_90 = 0;
        uStack_88 = 0;
        uStack_80 = 0;
        uStack_58 = 1;
        uStack_50 = 0xffffffff;
        uStack_48 = 0;
        uStack_40 = 0;
        lVar6 = func_0x0001015f0e20(lVar3);
        if (lVar6 == 0) {
          lStack_b0 = 0;
        }
        else {
          lVar8 = lVar6 + 1;
          lVar7 = 0;
          if (lVar8 != 0) {
            lVar7 = qvector_reserve(&lStack_b8,0,lVar8,1);
            lStack_b8 = lVar7;
          }
          lStack_b0 = lVar8;
          func_0x0001015f0dc6(lVar7,lVar3,lVar6);
          *(undefined1 *)(lStack_b8 + lVar6) = 0;
        }
        lVar6 = udt_type_data_t__find_member(plVar5,&uStack_c8,0x8000003);
        if ((-1 < lVar6) && (param_1 != 0)) {
          FUN_1000c5bc0(param_1,lVar6 * 0x90 + *plVar5);
        }
        clear_tinfo_t(&uStack_88);
        if (lStack_a0 != 0) {
          uStack_98 = 0;
          func_0x0001003afc60();
          lStack_a0 = 0;
          uStack_90 = 0;
        }
        if (lStack_b8 != 0) {
          lStack_b0 = 0;
          func_0x0001003afc60();
          lStack_b8 = 0;
          uStack_a8 = 0;
        }
      }
      clear_tinfo_t(auStackX_18);
      goto code_r0x0001001f9164;
    }
  }
  lVar6 = -1;
code_r0x0001001f9164:
  if (puVar9 != (undefined *)0x0) {
    func_0x0001003afc60(puVar9);
  }
  return lVar6;
}

