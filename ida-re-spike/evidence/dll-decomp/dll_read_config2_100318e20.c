// requested: read_config2
// resolved: read_config2 @ 100318e20


/* WARNING: Removing unreachable block (ram,0x000100318eea) */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined8
read_config2(longlong param_1,int param_2,longlong param_3,undefined8 param_4,undefined8 param_5,
            undefined8 param_6,undefined8 param_7,undefined8 param_8)

{
  code *pcVar1;
  bool bVar2;
  undefined8 uVar3;
  undefined8 uVar4;
  char cVar5;
  int iVar6;
  longlong lVar7;
  longlong lVar8;
  longlong lVar9;
  longlong lVar10;
  undefined8 uVar11;
  undefined *puVar12;
  longlong *plVar13;
  ulonglong uVar14;
  undefined1 auStack_f423d [999205];
  undefined1 auStack_318 [32];
  undefined8 uStack_2f8;
  undefined8 uStack_2f0;
  char acStack_2e8 [8];
  longlong *plStack_2e0;
  ulonglong uStack_2d8;
  ulonglong uStack_2d0;
  longlong lStack_2c8;
  longlong lStack_2c0;
  longlong lStack_2b8;
  ulonglong uStack_2b0;
  longlong lStack_2a8;
  longlong lStack_2a0;
  undefined8 uStack_298;
  undefined8 uStack_290;
  longlong lStack_288;
  longlong lStack_280;
  longlong lStack_278;
  undefined1 auStack_268 [272];
  undefined1 auStack_158 [248];
  undefined *puStack_60;
  ulonglong uStack_48;
  undefined8 uStack_38;
  undefined8 uStack_30;
  
                    /* 0x318e20  1494  read_config2 */
  if (param_2 != 0) {
    uStack_48 = _DAT_101fb7140 ^ (ulonglong)auStack_318;
    uStack_298 = param_5;
    uStack_290 = param_8;
    lStack_2a0 = param_3;
    if (param_1 != 0) {
      uVar11 = 0;
      if (param_3 != 0) {
        uVar11 = param_4;
      }
      lVar8 = get_file_ext(param_1);
      if (lVar8 == 0) {
        lVar8 = set_file_ext(auStack_268,0x104,param_1,&UNK_101998ba8);
      }
      else {
        lVar8 = qstrncpy(auStack_268,param_1,0x104);
      }
      plStack_2e0 = (longlong *)0x0;
      uStack_2d8 = 0;
      uStack_2d0 = 0;
      if (param_2 == 0) {
        if (under_debugger == '\0') {
          interr(0xac6);
          pcVar1 = (code *)swi(3);
          uVar11 = (*pcVar1)();
          return uVar11;
        }
        pcVar1 = (code *)swi(3);
        uVar11 = (*pcVar1)();
        return uVar11;
      }
      if (param_2 == 2) {
        lStack_2c8 = 0;
        lStack_2c0 = 0;
        lStack_2b8 = 0;
        if (lVar8 != 0) {
          lVar10 = func_0x0001015f0e20(lVar8);
          lVar9 = lVar10 + 1;
          lVar7 = 0;
          if (lVar9 != 0) {
            lVar7 = qvector_reserve(&lStack_2c8,0,lVar9,1);
            lStack_2c8 = lVar7;
          }
          lStack_2c0 = lVar9;
          func_0x0001015f0dc6(lVar7,lVar8,lVar10);
          *(undefined1 *)(lStack_2c8 + lVar10) = 0;
        }
        lVar10 = lStack_2b8;
        lVar9 = lStack_2c0;
        lVar8 = lStack_2c8;
        if ((&lStack_2c8 < plStack_2e0) || (plStack_2e0 + uStack_2d0 * 3 <= &lStack_2c8)) {
          if (uStack_2d0 < uStack_2d8 + 1) {
            plStack_2e0 = (longlong *)qvector_reserve(&plStack_2e0,plStack_2e0,uStack_2d8 + 1,0x18);
          }
          plVar13 = plStack_2e0 + uStack_2d8 * 3;
          *plVar13 = lStack_2c8;
          lStack_2c8 = 0;
          plVar13[1] = lStack_2c0;
          lStack_2c0 = 0;
          plVar13[2] = lStack_2b8;
          lStack_2b8 = 0;
        }
        else {
          lStack_288 = lStack_2c8;
          lStack_2c8 = 0;
          lStack_280 = lStack_2c0;
          lStack_2c0 = 0;
          lStack_2b8 = 0;
          lStack_278 = lVar10;
          if (uStack_2d0 < uStack_2d8 + 1) {
            plStack_2e0 = (longlong *)qvector_reserve(&plStack_2e0,plStack_2e0,uStack_2d8 + 1,0x18);
          }
          plStack_2e0[uStack_2d8 * 3] = lVar8;
          plStack_2e0[uStack_2d8 * 3 + 1] = lVar9;
          plStack_2e0[uStack_2d8 * 3 + 2] = lVar10;
        }
        uStack_2d8 = uStack_2d8 + 1;
        if (lStack_2c8 != 0) {
          lStack_2c0 = 0;
          qfree();
        }
      }
      else {
        FUN_1003b5a30(&plStack_2e0,lVar8);
      }
      lVar8 = 0;
      if (uStack_2d8 != 0) {
        lVar9 = FUN_100316a80(param_6,param_7);
        bVar2 = true;
        uVar14 = 0;
        if (uStack_2d8 != 0) {
          do {
            puVar12 = &UNK_10198c24b;
            if (*(longlong *)((longlong)plStack_2e0 + lVar8 + 8) != 0) {
              puVar12 = *(undefined **)((longlong)plStack_2e0 + lVar8);
            }
            cVar5 = qdirname(auStack_158,0x104,puVar12);
            if (cVar5 != '\0') {
              set_header_path(auStack_158,!bVar2);
              bVar2 = false;
            }
            uVar14 = uVar14 + 1;
            lVar8 = lVar8 + 0x18;
          } while (uVar14 < uStack_2d8);
        }
        lVar8 = lStack_2a0;
        uStack_2b0 = 0;
        if (uStack_2d8 != 0) {
          lStack_2a8 = 0;
          do {
            puVar12 = &UNK_10198c24b;
            if (*(longlong *)((longlong)plStack_2e0 + lStack_2a8 + 8) != 0) {
              puVar12 = *(undefined **)((longlong)plStack_2e0 + lStack_2a8);
            }
            iVar6 = lex_init_file(lVar9,puVar12);
            if (iVar6 != 0) {
              uVar11 = qstrerror(iVar6);
              FUN_100318430(lVar9,&UNK_10198f5c4,uVar11);
              break;
            }
            if ((debug & 0x80) != 0) {
              FUN_10004bc80(&UNK_1019b7430,puVar12);
            }
            lVar10 = func_0x000100357e20(lVar9);
            uVar4 = uStack_290;
            uVar3 = uStack_298;
            *(undefined8 *)(lVar10 + 8) = 0;
            acStack_2e8[0] = '\0';
            do {
              uStack_2f0 = uVar4;
              uStack_2f8 = uVar3;
              cVar5 = FUN_100316d80(acStack_2e8,lVar9,lVar8,uVar11);
              if (cVar5 == '\0') break;
            } while (acStack_2e8[0] == '\0');
            uStack_2b0 = uStack_2b0 + 1;
            lStack_2a8 = lStack_2a8 + 0x18;
          } while (uStack_2b0 < uStack_2d8);
        }
        if (lVar9 != 0) {
          FUN_100316ce0(lVar9);
        }
      }
      if (plStack_2e0 != (longlong *)0x0) {
        plVar13 = plStack_2e0;
        if (uStack_2d8 != 0) {
          lVar8 = 0;
          uVar14 = uStack_2d8;
          do {
            if (*(longlong *)((longlong)plVar13 + lVar8) != 0) {
              *(undefined8 *)((longlong)plVar13 + lVar8 + 8) = 0;
              qfree();
              *(undefined8 *)((longlong)plVar13 + lVar8) = 0;
              *(undefined8 *)((longlong)plVar13 + lVar8 + 0x10) = 0;
              plVar13 = plStack_2e0;
            }
            lVar8 = lVar8 + 0x18;
            uVar14 = uVar14 - 1;
          } while (uVar14 != 0);
        }
        uStack_2d8 = 0;
        qfree(plVar13);
      }
    }
    uVar11 = FUN_1015efaf0(uStack_48 ^ (ulonglong)auStack_318);
    return uVar11;
  }
  puStack_60 = &UNK_100318e65;
  lVar8 = FUN_100316a80(param_6,param_7);
  puStack_60 = &UNK_100318e70;
  lVar9 = func_0x000100357e20(lVar8);
  if (param_1 != 0) {
    puStack_60 = &UNK_100318e80;
    lVar10 = func_0x0001015f0e20(param_1);
    if (lVar10 != 0) {
      puStack_60 = &UNK_100318e93;
      FUN_10002b4d0(lVar9,param_1,lVar10);
      goto code_r0x000100318e9d;
    }
  }
  *(undefined8 *)(lVar9 + 8) = 0;
code_r0x000100318e9d:
  puStack_60 = &UNK_100318eab;
  iVar6 = lex_init_string(lVar8,param_1,0);
  if (iVar6 == 0) {
    do {
      uStack_30 = param_8;
      uStack_38 = param_5;
      puStack_60 = &UNK_100318edd;
      cVar5 = FUN_100316d80(auStack_f423d + 0xf424d,lVar8,param_3,param_4);
    } while (cVar5 != '\0');
  }
  else {
    puStack_60 = &UNK_100318ef3;
    uVar11 = qstrerror(iVar6);
    puStack_60 = &UNK_100318f05;
    FUN_100318430(lVar8,&UNK_10198f5c4,uVar11);
  }
  if (lVar8 != 0) {
    puStack_60 = &UNK_100318f17;
    FUN_100316ce0(lVar8);
  }
  return 0;
}

