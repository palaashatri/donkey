// requested: get_fixups
// resolved: get_fixups @ 10009ddd0


ulonglong get_fixups(longlong *param_1,undefined8 *param_2,longlong param_3)

{
  ulonglong *puVar1;
  longlong lVar2;
  char cVar3;
  undefined8 *puVar4;
  longlong *plVar5;
  longlong lVar6;
  longlong lVar7;
  code *pcVar8;
  ulonglong uVar9;
  longlong lVar10;
  longlong lVar11;
  int iVar12;
  undefined8 *puVar13;
  longlong *plVar14;
  undefined8 *puVar15;
  longlong lVar16;
  ulonglong uVar17;
  undefined8 *puVar18;
  longlong *plVar19;
  ulonglong uVar20;
  undefined8 *puVar21;
  uint uVar22;
  
                    /* 0x9ddd0  622  get_fixups */
  lVar7 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  puVar21 = (undefined8 *)((longlong)param_2 + -7);
  if (param_2 < (undefined8 *)0x7) {
    puVar21 = (undefined8 *)0x0;
  }
code_r0x00010009bb22:
  do {
    do {
      puVar4 = *(undefined8 **)(lVar7 + 2000);
      puVar15 = (undefined8 *)puVar4[1];
      puVar13 = puVar15;
      puVar18 = puVar4;
      if (*(char *)((longlong)puVar15 + 0x19) == '\0') {
        do {
          if (puVar21 < (undefined8 *)puVar13[4]) {
            puVar15 = (undefined8 *)*puVar13;
            puVar18 = puVar13;
          }
          else {
            puVar15 = (undefined8 *)puVar13[2];
          }
          puVar13 = puVar15;
        } while (*(char *)((longlong)puVar15 + 0x19) == '\0');
        if (puVar18 == puVar4) goto code_r0x00010009bb65;
        puVar15 = (undefined8 *)puVar18[4];
        if (puVar15 <= puVar21) {
          if (under_debugger == '\0') {
            interr(0x60b);
            pcVar8 = (code *)swi(3);
            uVar17 = (*pcVar8)();
            return uVar17;
          }
          pcVar8 = (code *)swi(3);
          uVar17 = (*pcVar8)();
          return uVar17;
        }
        puVar21 = puVar15;
      }
      else {
code_r0x00010009bb65:
        puVar21 = (undefined8 *)0xffffffffffffffff;
      }
      if ((undefined8 *)((longlong)param_2 + param_3) <= puVar21) {
        if ((param_1 == (longlong *)0x0) || (param_1[1] == 0)) {
          return (ulonglong)puVar15 & 0xffffffffffffff00;
        }
code_r0x00010009bd2b:
        return CONCAT71((int7)((ulonglong)puVar15 >> 8),1);
      }
      plVar5 = (longlong *)(*(longlong **)(lRam0000000101fddb40 + 0x668))[0xfa];
      plVar14 = (longlong *)plVar5[1];
      cVar3 = *(char *)((longlong)plVar14 + 0x19);
      plVar19 = plVar5;
      while (cVar3 == '\0') {
        if ((undefined8 *)plVar14[4] < puVar21) {
          plVar14 = plVar14 + 2;
        }
        else {
          plVar19 = plVar14;
        }
        plVar14 = (longlong *)*plVar14;
        cVar3 = *(char *)((longlong)plVar14 + 0x19);
      }
    } while (((*(char *)((longlong)plVar19 + 0x19) != '\0') || (puVar21 < (undefined8 *)plVar19[4]))
            || (plVar19 == plVar5));
    lVar10 = plVar19[7];
    lVar11 = plVar19[8];
    uVar17 = plVar19[5];
    uVar9 = plVar19[6];
    lVar2 = plVar19[9];
    puVar15 = (undefined8 *)(uVar17 >> 0x20);
  } while (((ulonglong)puVar15 & 4) != 0);
  if (puVar21 < param_2) {
    lVar16 = *(longlong *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x620);
    if (((uint)uVar17 & 0xffff) >> 0xf == 0) {
      if ((ushort)((short)uVar17 - 1U) < 0x10) {
        lVar16 = *(longlong *)(&UNK_1019945e0 + (uVar17 & 0xffff) * 8);
        goto code_r0x00010009bc54;
      }
code_r0x00010009bc5f:
      uVar22 = 0xffffffff;
    }
    else {
      if (((uVar17 & 0x7fff) == 0) ||
         (uVar20 = (ulonglong)((uint)uVar17 & 0x7fff), *(ulonglong *)(lVar16 + 0x18) <= uVar20))
      goto code_r0x00010009bc5f;
      lVar16 = *(longlong *)(*(longlong *)(lVar16 + 0x10) + uVar20 * 0x10);
code_r0x00010009bc54:
      if (lVar16 == 0) goto code_r0x00010009bc5f;
      uVar22 = (uint)*(byte *)(lVar16 + 0x14);
    }
    iVar12 = nbits(puVar21);
    iVar12 = (int)uVar22 / ((int)((iVar12 + 7 >> 0x1f & 7U) + iVar12 + 7) >> 3);
    if ((iVar12 < 2) ||
       (puVar15 = (undefined8 *)((longlong)iVar12 + (longlong)puVar21), puVar15 <= param_2))
    goto code_r0x00010009bb22;
  }
  if (param_1 == (longlong *)0x0) goto code_r0x00010009bd2b;
  if ((ulonglong)param_1[2] < param_1[1] + 1U) {
    lVar16 = qvector_reserve(param_1,*param_1,param_1[1] + 1U,0x30);
    *param_1 = lVar16;
  }
  lVar16 = param_1[1];
  lVar6 = *param_1;
  *(undefined2 *)(lVar6 + 8 + lVar16 * 0x30) = 0;
  *(undefined4 *)(lVar6 + 0xc + lVar16 * 0x30) = 0;
  *(undefined8 *)(lVar6 + 0x10 + lVar16 * 0x30) = 0;
  *(undefined8 *)(lVar6 + 0x18 + lVar16 * 0x30) = 0xffffffffffffffff;
  *(undefined8 *)(lVar6 + 0x20 + lVar16 * 0x30) = 0;
  *(undefined8 *)(lVar6 + 0x28 + lVar16 * 0x30) = 0;
  param_1[1] = param_1[1] + 1;
  puVar1 = (ulonglong *)(lVar6 + 8 + lVar16 * 0x30);
  *puVar1 = uVar17;
  puVar1[1] = uVar9;
  *(undefined8 **)(lVar6 + lVar16 * 0x30) = puVar21;
  plVar5 = (longlong *)(lVar6 + 0x18 + lVar16 * 0x30);
  *plVar5 = lVar10;
  plVar5[1] = lVar11;
  *(longlong *)(lVar6 + 0x28 + lVar16 * 0x30) = lVar2;
  goto code_r0x00010009bb22;
}

