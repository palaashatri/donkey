// requested: navstack_t_get_all_current
// resolved: navstack_t_get_all_current @ 100103f90


/* WARNING: Removing unreachable block (ram,0x00010010027f) */
/* WARNING: Removing unreachable block (ram,0x00010010028d) */
/* WARNING: Removing unreachable block (ram,0x00010010029b) */
/* WARNING: Removing unreachable block (ram,0x0001001002ee) */
/* WARNING: Removing unreachable block (ram,0x0001001002fc) */

void navstack_t_get_all_current(undefined8 *param_1,longlong *param_2)

{
  undefined8 uVar1;
  undefined8 uVar2;
  undefined8 uVar3;
  undefined8 uVar4;
  longlong *plVar5;
  longlong lVar6;
  longlong lVar7;
  longlong *plVar8;
  char cVar9;
  longlong lVar10;
  longlong lVar11;
  longlong lVar12;
  undefined8 uVar13;
  undefined8 *puVar14;
  ulonglong uVar15;
  undefined *puVar16;
  undefined *puStack_170;
  longlong lStack_168;
  undefined8 uStack_160;
  longlong *plStack_158;
  longlong lStack_150;
  undefined8 uStack_148;
  undefined8 uStack_140;
  undefined8 uStack_138;
  undefined8 uStack_130;
  undefined4 uStack_128;
  undefined4 uStack_124;
  longlong *plStack_120;
  longlong lStack_118;
  longlong lStack_110;
  undefined8 uStack_108;
  longlong lStack_100;
  longlong lStack_f8;
  undefined8 uStack_f0;
  undefined8 uStack_e8;
  undefined8 uStack_e0;
  undefined8 uStack_d8;
  undefined8 uStack_d0;
  undefined8 uStack_c8;
  longlong *plStack_c0;
  longlong lStack_b8;
  longlong lStack_b0;
  longlong lStack_a8;
  longlong lStack_a0;
  longlong lStack_98;
  longlong lStack_90;
  undefined8 *puStack_88;
  
  puStack_170 = (undefined *)0x0;
  lStack_168 = 0;
  uStack_160 = 0;
  lVar10 = func_0x000100364380(*param_1,&puStack_170,0x48);
  while (0 < lVar10) {
    lVar10 = 0;
    uStack_148 = 0;
    uStack_140 = 0;
    uStack_138 = 0;
    uStack_130 = 0xffffffffffffffff;
    uStack_128 = 0;
    plStack_120 = (longlong *)0x0;
    lStack_118 = 0;
    lStack_110 = 0;
    uStack_108 = 0;
    lStack_100 = 0;
    lStack_f8 = 0;
    uStack_f0 = 0;
    puVar16 = &UNK_10198c24b;
    if (lStack_168 != 0) {
      puVar16 = puStack_170;
    }
    cVar9 = FUN_1000fac60(&uStack_148,**(undefined8 **)(lRam0000000101fddb40 + 0x668),*param_1,
                          puVar16);
    lVar6 = lStack_118;
    plVar5 = plStack_120;
    uVar4 = uStack_130;
    uVar3 = uStack_138;
    uVar2 = uStack_140;
    uVar13 = uStack_148;
    lStack_150 = lStack_118;
    if (cVar9 != '\0') {
      plStack_c0 = (longlong *)0x0;
      uStack_e8 = uStack_148;
      uStack_e0 = uStack_140;
      uStack_d8 = uStack_138;
      uStack_d0 = uStack_130;
      uVar1 = CONCAT44(uStack_124,uStack_128);
      uStack_c8 = uVar1;
      if (plStack_120 != (longlong *)0x0) {
        plStack_c0 = (longlong *)(**(code **)(*plStack_120 + 0x10))();
      }
      plVar8 = plStack_c0;
      lVar7 = lStack_110;
      lStack_b8 = 0;
      lStack_b0 = 0;
      lStack_a8 = 0;
      if (lStack_110 == 0) {
        lVar11 = 0;
      }
      else {
        lVar11 = qalloc_or_throw(lStack_110);
        lStack_a8 = lVar7;
        lStack_b8 = lVar11;
        func_0x0001015f0de4(lVar11,lVar6,lVar7);
        lStack_b0 = lVar7;
      }
      lVar7 = lStack_b0;
      lVar6 = lStack_f8;
      lStack_a0 = 0;
      lStack_98 = 0;
      lStack_90 = 0;
      if (lStack_f8 != 0) {
        lVar10 = qalloc_or_throw(lStack_f8);
        lStack_90 = lVar6;
        lStack_a0 = lVar10;
        func_0x0001015f0de4(lVar10,lStack_100,lVar6);
        lStack_98 = lVar6;
      }
      lVar6 = lStack_98;
      uVar15 = param_2[1] + 1;
      if ((ulonglong)param_2[2] < uVar15) {
        lVar12 = qvector_reserve(param_2,*param_2,uVar15,0x60);
        *param_2 = lVar12;
      }
      puVar14 = (undefined8 *)(param_2[1] * 0x60 + *param_2);
      *puVar14 = 0;
      puVar14[1] = 0;
      puVar14[2] = 0;
      puVar14[3] = 0xffffffffffffffff;
      *(undefined4 *)(puVar14 + 4) = 0;
      puVar14[5] = 0;
      puStack_88 = puVar14;
      if (puVar14 != &uStack_e8) {
        *puVar14 = uVar13;
        puVar14[1] = uVar2;
        puVar14[2] = uVar3;
        puVar14[3] = uVar4;
        puVar14[4] = uVar1;
        if (plVar8 != (longlong *)0x0) {
          uVar13 = (**(code **)(*plVar8 + 0x10))();
          puVar14[5] = uVar13;
        }
      }
      puVar14[6] = 0;
      puVar14[7] = 0;
      puVar14[8] = 0;
      plStack_158 = param_2 + 1;
      if (lVar7 != 0) {
        uVar13 = qalloc_or_throw(lVar7);
        puVar14[6] = uVar13;
        puVar14[8] = lVar7;
        func_0x0001015f0de4(uVar13,lVar11,lVar7);
        puVar14[7] = lVar7;
      }
      puVar14[9] = 0;
      puVar14[10] = 0;
      puVar14[0xb] = 0;
      if (lVar6 != 0) {
        uVar13 = qalloc_or_throw(lVar6);
        puVar14[9] = uVar13;
        puVar14[0xb] = lVar6;
        func_0x0001015f0de4(uVar13,lVar10,lVar6);
        puVar14[10] = lVar6;
      }
      param_2[1] = param_2[1] + 1;
      if (plVar8 != (longlong *)0x0) {
        func_0x0001003afc60(plVar8);
      }
      if (lVar11 != 0) {
        func_0x0001003afc60(lVar11);
      }
      if (lVar10 != 0) {
        func_0x0001003afc60(lVar10);
      }
    }
    lVar6 = lStack_100;
    lVar10 = lStack_150;
    if (plVar5 != (longlong *)0x0) {
      func_0x0001003afc60(plVar5);
    }
    if (lVar10 != 0) {
      func_0x0001003afc60(lVar10);
    }
    if (lVar6 != 0) {
      func_0x0001003afc60(lVar6);
    }
    puVar16 = &UNK_10198c24b;
    if (lStack_168 != 0) {
      puVar16 = puStack_170;
    }
    lVar10 = netnode_qhashnext(*param_1,&puStack_170,puVar16,0x48);
  }
  if (puStack_170 != (undefined *)0x0) {
    lStack_168 = 0;
    func_0x0001003afc60();
  }
  return;
}

