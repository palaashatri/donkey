// requested: lex_undefine_macro
// resolved: lex_undefine_macro @ 10035cc00


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void lex_undefine_macro(longlong param_1,undefined8 param_2)

{
  longlong lVar1;
  longlong *plVar2;
  longlong lVar3;
  code *pcVar4;
  undefined8 ****ppppuVar5;
  ulonglong uVar6;
  int iVar7;
  undefined8 uVar8;
  ulonglong uVar9;
  undefined8 ****ppppuVar10;
  ulonglong uVar11;
  ulonglong uVar12;
  longlong *plVar13;
  longlong *plVar14;
  longlong *plVar15;
  ulonglong uVar16;
  undefined1 auStack_98 [32];
  undefined8 uStack_78;
  undefined8 ****ppppuStack_68;
  undefined8 uStack_60;
  ulonglong uStack_58;
  ulonglong uStack_50;
  ulonglong uStack_48;
  
  uStack_48 = _DAT_101fb7140 ^ (ulonglong)auStack_98;
  if (*(char *)(param_1 + 0x2d0) != '\0') {
    if (under_debugger == '\0') {
      interr(0x12f);
      pcVar4 = (code *)swi(3);
      (*pcVar4)();
      return;
    }
    pcVar4 = (code *)swi(3);
    (*pcVar4)();
    return;
  }
  lVar1 = *(longlong *)(param_1 + 0x288);
  ppppuStack_68 = (undefined8 ****)0x0;
  uStack_60 = 0;
  uStack_58 = 0;
  uStack_50 = 0;
  uVar8 = func_0x0001015f0e20(param_2);
  FUN_100085fb0(&ppppuStack_68,param_2,uVar8);
  uVar6 = uStack_50;
  uVar11 = uStack_58;
  ppppuVar5 = ppppuStack_68;
  ppppuVar10 = &ppppuStack_68;
  if (0xf < uStack_50) {
    ppppuVar10 = ppppuStack_68;
  }
  uVar16 = 0xcbf29ce484222325;
  uVar12 = 0xcbf29ce484222325;
  uVar9 = 0;
  if (uStack_58 != 0) {
    do {
      uVar12 = (uVar12 ^ *(byte *)((longlong)ppppuVar10 + uVar9)) * 0x100000001b3;
      uVar9 = uVar9 + 1;
    } while (uVar9 < uStack_58);
  }
  uVar12 = *(ulonglong *)(lVar1 + 0x30) & uVar12;
  plVar15 = *(longlong **)(*(longlong *)(lVar1 + 0x18) + 8 + uVar12 * 0x10);
  plVar2 = *(longlong **)(lVar1 + 8);
  if (plVar15 != plVar2) {
    plVar14 = *(longlong **)(*(longlong *)(lVar1 + 0x18) + uVar12 * 0x10);
    while( true ) {
      plVar13 = plVar15 + 2;
      if (0xf < (ulonglong)plVar15[5]) {
        plVar13 = (longlong *)*plVar13;
      }
      ppppuVar10 = &ppppuStack_68;
      if (0xf < uVar6) {
        ppppuVar10 = ppppuVar5;
      }
      if ((uVar11 == plVar15[4]) &&
         ((uVar11 == 0 || (iVar7 = func_0x0001015f0dde(ppppuVar10,plVar13,uVar11), iVar7 == 0))))
      goto code_r0x000100358efc;
      if (plVar15 == plVar14) break;
      plVar15 = (longlong *)plVar15[1];
    }
  }
  plVar15 = (longlong *)0x0;
code_r0x000100358efc:
  if (plVar15 == (longlong *)0x0) {
    plVar15 = plVar2;
  }
  if (0xf < uVar6) {
    ppppuVar10 = ppppuVar5;
    if ((0xfff < uVar6 + 1) &&
       (ppppuVar10 = (undefined8 ****)ppppuVar5[-1],
       0x1f < (ulonglong)((longlong)ppppuVar5 + (-8 - (longlong)ppppuVar10)))) {
      uStack_78 = 0;
      _invoke_watson(0,0,0,0);
      pcVar4 = (code *)swi(3);
      (*pcVar4)();
      return;
    }
    func_0x0001015ef9d4(ppppuVar10);
  }
  lVar1 = *(longlong *)(param_1 + 0x288);
  plVar2 = *(longlong **)(lVar1 + 8);
  if (plVar15 != plVar2) {
    plVar14 = plVar15 + 2;
    if (0xf < (ulonglong)plVar15[5]) {
      plVar14 = (longlong *)plVar15[2];
    }
    uVar11 = 0;
    if (plVar15[4] != 0) {
      do {
        uVar16 = (uVar16 ^ *(byte *)(uVar11 + (longlong)plVar14)) * 0x100000001b3;
        uVar11 = uVar11 + 1;
      } while (uVar11 < (ulonglong)plVar15[4]);
    }
    plVar14 = (longlong *)
              ((*(ulonglong *)(lVar1 + 0x30) & uVar16) * 0x10 + *(longlong *)(lVar1 + 0x18));
    if ((longlong *)plVar14[1] == plVar15) {
      if ((longlong *)*plVar14 == plVar15) {
        *plVar14 = (longlong)plVar2;
        plVar14[1] = (longlong)plVar2;
      }
      else {
        plVar14[1] = plVar15[1];
      }
    }
    else if ((longlong *)*plVar14 == plVar15) {
      *plVar14 = *plVar15;
    }
    lVar3 = *plVar15;
    *(longlong *)(lVar1 + 0x10) = *(longlong *)(lVar1 + 0x10) + -1;
    *(longlong *)plVar15[1] = lVar3;
    *(longlong *)(lVar3 + 8) = plVar15[1];
    if (plVar15[6] != 0) {
      plVar15[7] = 0;
      func_0x0001003afc60();
      plVar15[6] = 0;
      plVar15[8] = 0;
    }
    FUN_1000891c0(plVar15 + 2);
    func_0x0001015ef9d4(plVar15,0x50);
  }
  FUN_1015efaf0(uStack_48 ^ (ulonglong)auStack_98);
  return;
}

