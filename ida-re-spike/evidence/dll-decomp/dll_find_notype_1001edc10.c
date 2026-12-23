// requested: find_notype
// resolved: find_notype @ 1001edc10


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void find_notype(ulonglong param_1,uint param_2,int *param_3)

{
  undefined8 uVar1;
  char cVar2;
  char cVar3;
  uint uVar4;
  ulonglong uVar5;
  longlong lVar6;
  int iVar7;
  uint uVar8;
  undefined8 uVar9;
  ulonglong uVar10;
  longlong lVar11;
  ulonglong uVar12;
  bool bVar13;
  undefined1 auStack_2a8 [32];
  ulonglong uStack_288;
  undefined1 *puStack_280;
  char cStack_278;
  uint uStack_274;
  uint uStack_270;
  ulonglong uStack_268;
  ulonglong uStack_260;
  int *piStack_258;
  undefined1 auStack_248 [368];
  longlong alStack_d8 [16];
  ulonglong uStack_58;
  
                    /* 0x1edc10  459  find_notype */
  uVar1 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  uStack_58 = _DAT_101fb7140 ^ (ulonglong)auStack_2a8;
  uVar8 = param_2 & 0x20;
  uStack_274 = param_2 & 0x10;
  uStack_270 = uVar8;
  piStack_258 = param_3;
  if (((param_2 >> 0xb & 1) == 0) ||
     (cVar2 = (*_callui)(9,0,&uStack_260,&uStack_268), cVar2 == '\0')) {
    cVar2 = '\0';
    uVar12 = 0xffffffffffffffff;
  }
  else {
    cVar2 = '\x01';
    param_1 = uStack_268;
    uVar12 = uStack_260;
    if ((param_2 & 1) != 0) {
      param_1 = uStack_260;
      uVar12 = uStack_268;
    }
  }
  lVar11 = (ulonglong)((byte)param_2 & 1) * 0x20000 + -0x10000;
  uVar10 = param_1 + lVar11;
  cStack_278 = cVar2;
  if (uStack_274 != 0) goto code_r0x0001001e9a2a;
  (*_callui)(0x19);
  while ((uStack_274 != 0 || (cVar3 = (*_callui)(0x1b), cVar3 == '\0'))) {
code_r0x0001001e9a2a:
    if ((param_2 & 1) == 0) {
      param_1 = FUN_100075170(uVar1,param_1);
    }
    else {
      param_1 = FUN_100073bc0();
    }
    if (param_1 == 0xffffffffffffffff) break;
    if (cVar2 != '\0') {
      if ((param_2 & 1) == 0) {
        bVar13 = param_1 < uVar12;
      }
      else {
        bVar13 = uVar12 <= param_1;
      }
      if (bVar13) break;
    }
    if (uVar8 == 0) {
      if ((param_2 & 1) == 0) {
        if (param_1 <= uVar10) goto code_r0x0001001e9a84;
      }
      else if (uVar10 <= param_1) {
code_r0x0001001e9a84:
        show_auto(param_1,0);
        uVar10 = uVar10 + lVar11;
      }
    }
    uVar5 = FUN_10006d8f0(uVar1,param_1,1);
    if ((uVar5 >> 8 & 1) == 0) {
      if ((param_2 & 1) == 0) {
        if (param_1 != 0) {
          uVar5 = param_1 - 1;
          uVar9 = 0x14;
          param_1 = 0;
          goto code_r0x0001001e9af0;
        }
        param_1 = 0xffffffffffffffff;
      }
      else if (param_1 == 0xffffffffffffffff) {
        param_1 = 0xffffffffffffffff;
      }
      else {
        param_1 = param_1 + 1;
        uVar9 = 4;
        uVar5 = ~param_1;
code_r0x0001001e9af0:
        param_1 = FUN_1001ec0b0(param_1,uVar5,0,uVar9);
      }
      if (param_1 == 0xffffffffffffffff) break;
      if (cVar2 != '\0') {
        if ((param_2 & 1) == 0) {
          bVar13 = param_1 < uVar12;
        }
        else {
          bVar13 = uVar12 <= param_1;
        }
        if (bVar13) break;
      }
      uVar5 = FUN_10006d8f0(uVar1,param_1,1);
      if (((uint)uVar5 & 0x600) != 0x200) goto code_r0x0001001e9b4f;
    }
    else {
code_r0x0001001e9b4f:
      uVar8 = (uint)uVar5;
      if (((uVar8 & 0x600) == 0x600) && ((uVar5 >> 0x1e & 1) != 0)) {
        func_0x000100048a90(auStack_248);
        iVar7 = 0;
        do {
          puStack_280 = auStack_248;
          uStack_288 = uVar5;
          lVar6 = FUN_1000b8b10(uVar1,alStack_d8,param_1,iVar7);
          if ((((lVar6 != 0) && (alStack_d8[0] != 0)) &&
              (cVar2 = func_0x00010007cda0(param_1,uVar5,iVar7), cVar2 == '\0')) &&
             (cVar2 = func_0x00010007d1b0(param_1,uVar5,iVar7), cVar2 == '\0')) {
            if (iVar7 == 0) {
              uVar4 = uVar8 & 0xf00000;
              if ((((uVar4 != 0x300000) && (uVar4 != 0x400000)) && (uVar4 != 0x500000)) &&
                 (((uVar4 != 0x800000 && (uVar4 != 0x900000)) &&
                  ((uVar4 != 0xb00000 && ((uVar4 != 0xa00000 && (uVar4 != 0xc00000)))))))) {
                bVar13 = uVar4 == 0xd00000;
code_r0x0001001e9c91:
                if (!bVar13) {
                  if (piStack_258 != (int *)0x0) {
                    *piStack_258 = iVar7;
                  }
                  goto code_r0x0001001e9cc4;
                }
              }
            }
            else {
              uVar4 = uVar8 & 0xf000000;
              if (((((uVar4 != 0x3000000) && (uVar4 != 0x4000000)) &&
                   ((uVar4 != 0x5000000 && ((uVar4 != 0x8000000 && (uVar4 != 0x9000000)))))) &&
                  (uVar4 != 0xb000000)) && ((uVar4 != 0xa000000 && (uVar4 != 0xc000000)))) {
                bVar13 = uVar4 == 0xd000000;
                goto code_r0x0001001e9c91;
              }
            }
          }
          iVar7 = iVar7 + 1;
        } while (iVar7 < 2);
        cVar2 = cStack_278;
      }
    }
    uVar8 = uStack_270;
  }
code_r0x0001001e9cc4:
  FUN_1015efaf0(uStack_58 ^ (ulonglong)auStack_2a8);
  return;
}

