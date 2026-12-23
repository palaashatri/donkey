// requested: gen_fix_fixups
// resolved: gen_fix_fixups @ 10009dc20


void gen_fix_fixups(ulonglong param_1,longlong param_2,ulonglong param_3)

{
  char cVar1;
  undefined8 *puVar2;
  longlong lVar3;
  code *pcVar4;
  uint uVar5;
  ulonglong uVar6;
  longlong *plVar7;
  longlong lVar8;
  longlong *plVar9;
  longlong lVar10;
  ulonglong uVar11;
  undefined8 *puVar12;
  undefined8 *puVar13;
  longlong *plVar14;
  undefined8 *puVar15;
  ulonglong uVar16;
  longlong lVar17;
  bool bVar18;
  longlong lStackX_18;
  ulonglong uStack_58;
  longlong lStack_50;
  longlong lStack_48;
  longlong lStack_40;
  longlong lStack_38;
  
                    /* 0x9dc20  515  gen_fix_fixups */
  lVar3 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  lStackX_18 = param_2;
  if ((param_1 == 0xffffffffffffffff) && (param_3 == 0)) {
    plVar7 = (longlong *)FUN_10013a830(lVar3 + 0x538);
    lStackX_18 = *plVar7;
    param_1 = lStackX_18 - param_2 & *(ulonglong *)(*(longlong *)(lVar3 + 0x18) + 0x10);
    lVar8 = FUN_10013b2c0(lVar3 + 0x538,0xffffffffffffffff);
    param_3 = *(longlong *)(lVar8 + 8) - lStackX_18 &
              *(ulonglong *)(*(longlong *)(lVar3 + 0x18) + 0x10);
  }
  if (*(longlong *)(lVar3 + 0x7d8) == 0) {
    uVar6 = 0xffffffffffffffff;
  }
  else {
    uVar6 = *(ulonglong *)(**(longlong **)(lVar3 + 2000) + 0x20);
  }
joined_r0x00010009b25c:
  do {
    if (uVar6 == 0xffffffffffffffff) {
      return;
    }
    lVar8 = 0;
    uStack_58 = (uStack_58 >> 0x10 & 0xffff) << 0x10;
    lStack_50 = 0;
    lStack_48 = 0xffffffffffffffff;
    lStack_40 = 0;
    lStack_38 = 0;
    plVar7 = *(longlong **)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 2000);
    plVar9 = (longlong *)plVar7[1];
    cVar1 = *(char *)((longlong)plVar9 + 0x19);
    plVar14 = plVar7;
    while (cVar1 == '\0') {
      if ((ulonglong)plVar9[4] < uVar6) {
        plVar9 = plVar9 + 2;
      }
      else {
        plVar14 = plVar9;
      }
      plVar9 = (longlong *)*plVar9;
      cVar1 = *(char *)((longlong)plVar9 + 0x19);
    }
    if (((*(char *)((longlong)plVar14 + 0x19) != '\0') || (uVar6 < (ulonglong)plVar14[4])) ||
       (plVar14 == plVar7)) {
      if (under_debugger == '\0') {
        interr(0x204);
        pcVar4 = (code *)swi(3);
        (*pcVar4)();
        return;
      }
      pcVar4 = (code *)swi(3);
      (*pcVar4)();
      return;
    }
    uStack_58 = plVar14[5];
    lStack_50 = plVar14[6];
    uVar5 = (uint)uStack_58;
    lStack_48 = plVar14[7];
    lStack_40 = plVar14[8];
    lStack_38 = plVar14[9];
    lVar17 = *(longlong *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x620);
    if ((uVar5 & 0xffff) >> 0xf == 0) {
      if ((ushort)((short)uStack_58 - 1U) < 0x10) {
        lVar17 = *(longlong *)(&UNK_1019945e0 + (ulonglong)(uVar5 & 0xffff) * 8);
        goto code_r0x00010009b36d;
      }
    }
    else if (((uStack_58 & 0x7fff) != 0) &&
            ((ulonglong)(uVar5 & 0x7fff) < *(ulonglong *)(lVar17 + 0x18))) {
      lVar17 = *(longlong *)(*(longlong *)(lVar17 + 0x10) + (ulonglong)(uVar5 & 0x7fff) * 0x10);
code_r0x00010009b36d:
      if (lVar17 != 0) {
        if ((uStack_58 >> 0x20 & 1) == 0) {
          if (lStack_48 != -1) {
            lVar8 = sel2para();
            lVar8 = lVar8 << 4;
          }
        }
        else {
          lVar8 = lStack_50;
        }
        uVar16 = lStack_40 + lVar8 & *(ulonglong *)(*(longlong *)(lVar3 + 0x18) + 0x10);
        if ((uStack_58 & 0x100000000) == 0) {
code_r0x00010009b424:
          uVar11 = func_0x00010020cb50(lVar3,uVar16,param_1,lStackX_18,param_3,0,0);
          if (uVar11 == uVar16) goto code_r0x00010009b496;
        }
        else {
          lVar10 = func_0x00010020cb50(lVar3,lVar8,param_1,lStackX_18,param_3,0,0);
          bVar18 = lVar10 == lVar8;
          lVar8 = lVar10;
          if (bVar18) goto code_r0x00010009b424;
          lStack_50 = lVar10;
          uVar11 = func_0x00010020cb50(lVar3,uVar16,param_1,lStackX_18,param_3,0,0);
        }
        lVar8 = uVar11 - lVar8;
        if (*(int *)(*(longlong *)(lVar3 + 0x18) + 0x18) != 8) {
          lVar8 = (longlong)(int)lVar8;
        }
        if (lVar8 != lStack_40) {
          lStack_40 = lVar8;
          if (*(code **)(lVar17 + 0x30) == (code *)0x0) {
            FUN_10009d600(*(longlong *)(lVar3 + 0x18),lVar17,uVar6);
          }
          else {
            (**(code **)(lVar17 + 0x30))(lVar17,uVar6,&uStack_58);
          }
        }
        FUN_10009d090(*(undefined8 *)(lRam0000000101fddb40 + 0x668),uVar6,&uStack_58);
      }
    }
code_r0x00010009b496:
    puVar2 = *(undefined8 **)(lVar3 + 2000);
    puVar12 = (undefined8 *)puVar2[1];
    puVar15 = puVar2;
    if (*(char *)((longlong)puVar12 + 0x19) != '\0') {
code_r0x00010009b4db:
      uVar6 = 0xffffffffffffffff;
      goto joined_r0x00010009b25c;
    }
    do {
      if (uVar6 < (ulonglong)puVar12[4]) {
        puVar13 = (undefined8 *)*puVar12;
        puVar15 = puVar12;
      }
      else {
        puVar13 = (undefined8 *)puVar12[2];
      }
      puVar12 = puVar13;
    } while (*(char *)((longlong)puVar13 + 0x19) == '\0');
    if (puVar15 == puVar2) goto code_r0x00010009b4db;
    bVar18 = (ulonglong)puVar15[4] <= uVar6;
    uVar6 = puVar15[4];
    if (bVar18) {
      if (under_debugger == '\0') {
        interr(0x60b);
        pcVar4 = (code *)swi(3);
        (*pcVar4)();
        return;
      }
      pcVar4 = (code *)swi(3);
      (*pcVar4)();
      return;
    }
  } while( true );
}

