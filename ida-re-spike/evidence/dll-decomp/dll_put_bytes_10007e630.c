// requested: put_bytes
// resolved: put_bytes @ 10007e630


void put_bytes(ulonglong param_1,longlong param_2,longlong param_3)

{
  longlong *plVar1;
  ulonglong *puVar2;
  undefined8 *puVar3;
  code *pcVar4;
  char cVar5;
  int iVar6;
  longlong lVar7;
  ulonglong uVar8;
  ulonglong uVar9;
  ulonglong *puVar10;
  ulonglong *puVar11;
  ulonglong uVar12;
  ulonglong *puVar13;
  undefined8 uVar14;
  ulonglong *puVar15;
  ulonglong *puVar16;
  ulonglong uStack_88;
  ulonglong uStack_80;
  undefined8 *puStack_78;
  undefined8 *puStack_70;
  undefined *puStack_68;
  longlong lStack_60;
  longlong lStack_58;
  undefined8 uStack_50;
  undefined8 uStack_48;
  
                    /* 0x7e630  1327  put_bytes */
  puVar3 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  plVar1 = puVar3 + 2;
  if ((*(int *)(*plVar1 + 0x10) == *(int *)(*plVar1 + 0x14)) ||
     (cVar5 = FUN_1000835c0(), cVar5 == '\x02')) {
    lVar7 = *plVar1;
    iVar6 = *(int *)(lVar7 + 0x10);
  }
  else {
    lVar7 = *plVar1;
    iVar6 = *(int *)(lVar7 + 0x14);
  }
  if (iVar6 == 8) {
    if ((*(int *)(lVar7 + 0x10) == *(int *)(lVar7 + 0x14)) ||
       (cVar5 = FUN_1000835c0(puVar3,(param_1 + param_3) - 1), cVar5 == '\x02')) {
      iVar6 = *(int *)(puVar3[2] + 0x10);
    }
    else {
      iVar6 = *(int *)(puVar3[2] + 0x14);
    }
    if ((iVar6 == 8) && (cVar5 = func_0x0001000c07f0(puVar3), cVar5 == '\0')) {
      puStack_78 = (undefined8 *)&UNK_101992db8;
      puStack_68 = &UNK_101992dc0;
      lStack_58 = param_2 + param_3;
      uStack_50 = 0;
      uStack_48 = 0xffffffffffffffff;
      puStack_70 = puVar3;
      lStack_60 = param_2;
      if (param_1 + param_3 <= param_1) {
code_r0x000100075f83:
        iVar6 = getinf(4);
        setinf(4,iVar6 + 1);
        FUN_1000791c0(puVar3);
        func_0x00010002c4a0(*puVar3,param_1,param_1 + param_3);
        return;
      }
      puVar13 = (ulonglong *)puVar3[0x70];
      puVar11 = puVar13 + puVar3[0x71] * 2;
      puVar15 = *(ulonglong **)(puVar3[99] + 0x10);
      puVar2 = puVar15 + *(longlong *)(puVar3[99] + 0x18) * 3;
      puVar10 = (ulonglong *)0x0;
      puVar16 = (ulonglong *)0x0;
      cVar5 = func_0x0001000c07b0(puVar3);
      uVar12 = param_1;
      if (cVar5 != '\0') {
        FUN_1000c0820(puVar3,0);
        puVar10 = (ulonglong *)puVar3[0x56];
        puVar16 = puVar10 + puVar3[0x57] * 2;
      }
      do {
        for (; (puVar13 != puVar11 && (puVar13[1] <= uVar12)); puVar13 = puVar13 + 2) {
        }
        for (; (puVar15 != puVar2 && (puVar15[1] <= uVar12)); puVar15 = puVar15 + 3) {
        }
        if (puVar10 != (ulonglong *)0x0) {
          for (; (puVar10 != puVar16 && (puVar10[1] <= uVar12)); puVar10 = puVar10 + 2) {
          }
        }
        uVar8 = 0xffffffffffffffff;
        if (puVar13 != puVar11) {
          uVar8 = *puVar13;
        }
        uStack_88 = 0xffffffffffffffff;
        if (puVar15 != puVar2) {
          uStack_88 = *puVar15;
        }
        if ((puVar10 == (ulonglong *)0x0) || (puVar10 == puVar16)) {
          uVar9 = 0xffffffffffffffff;
        }
        else {
          uVar9 = *puVar10;
        }
        if (uVar8 < uVar12) {
          uVar8 = uVar12;
        }
        if (uStack_88 < uVar12) {
          uStack_88 = uVar12;
        }
        if (uVar9 < uVar12) {
          uVar9 = uVar12;
        }
        if (uStack_88 < uVar8) {
          if ((uStack_88 != uVar9) && (uVar9 <= uStack_88)) {
            uStack_80 = uStack_88;
            goto code_r0x000100075ec0;
          }
          uStack_80 = puVar15[1];
          if (uVar8 < puVar15[1]) {
            uStack_80 = uVar8;
          }
          uVar14 = 0;
        }
        else if ((uVar8 == uVar9) || (uVar8 < uVar9)) {
          uStack_80 = 0xffffffffffffffff;
          if (puVar13 != puVar11) {
            uStack_80 = puVar13[1];
          }
          uVar14 = 1;
          uStack_88 = uVar8;
        }
        else {
          uStack_80 = uVar8;
code_r0x000100075ec0:
          if (puVar10 != (ulonglong *)0x0) {
            if (puVar10[1] < uStack_80) {
              uStack_80 = puVar10[1];
            }
          }
          uVar14 = 2;
          uStack_88 = uVar9;
        }
        if (uStack_88 < uVar12) {
          if (under_debugger == '\0') {
            interr(0x3c,uStack_88,uVar14);
            pcVar4 = (code *)swi(3);
            (*pcVar4)();
            return;
          }
          pcVar4 = (code *)swi(3);
          (*pcVar4)();
          return;
        }
        uVar12 = uStack_80;
        if (param_3 + param_1 < uStack_80) {
          uVar12 = param_3 + param_1;
        }
        uStack_80 = uVar12;
        if (uVar12 <= uStack_88) goto code_r0x000100075f83;
        if ((code *)*puStack_78 == (code *)&UNK_100079d20) {
          lVar7 = FUN_100079d30(puStack_70,&uStack_88,uVar14,&puStack_78);
        }
        else {
          lVar7 = (*(code *)*puStack_78)(&puStack_78,&uStack_88);
        }
        if ((lVar7 != -1) || (param_3 + param_1 <= uVar12)) goto code_r0x000100075f83;
      } while( true );
    }
  }
  FUN_1000724c0(puVar3,param_1,param_2,param_3,FUN_100075c70);
  return;
}

