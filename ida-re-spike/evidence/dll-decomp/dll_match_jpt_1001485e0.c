// requested: match_jpt
// resolved: match_jpt @ 1001485e0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined1 match_jpt(longlong param_1)

{
  ulonglong *puVar1;
  ulonglong uVar2;
  undefined8 uVar3;
  undefined8 uVar4;
  char cVar5;
  ulonglong uVar6;
  ulonglong *puVar7;
  longlong lVar8;
  ulonglong *puVar9;
  uint uVar10;
  
  uVar4 = _UNK_10198f998;
  uVar3 = _UNK_10198f990;
  *(undefined **)(param_1 + 0x218) = &UNK_1001417e4;
  *(undefined **)(param_1 + 0x220) = &UNK_1001417ec;
  *(undefined **)(param_1 + 0x228) = &UNK_1001417f4;
  *(undefined **)(param_1 + 0x230) = &UNK_1001417fc;
  *(undefined **)(param_1 + 0x238) = &UNK_100141804;
  *(undefined **)(param_1 + 0x240) = &UNK_10014180c;
  *(undefined **)(param_1 + 0x248) = &UNK_100141814;
  *(undefined **)(param_1 + 0x250) = &UNK_10014181c;
  *(undefined **)(param_1 + 600) = &UNK_100141824;
  *(undefined **)(param_1 + 0x260) = &UNK_10014182c;
  *(undefined **)(param_1 + 0x268) = &UNK_100141834;
  *(undefined **)(param_1 + 0x270) = &UNK_10014183c;
  *(undefined **)(param_1 + 0x278) = &UNK_100141848;
  *(undefined **)(param_1 + 0x280) = &UNK_100141854;
  *(undefined **)(param_1 + 0x288) = &UNK_100141860;
  *(undefined **)(param_1 + 0x290) = &UNK_10014186c;
  *(undefined8 *)(param_1 + 0x180) = uVar3;
  *(undefined8 *)(param_1 + 0x188) = uVar4;
  *(undefined8 *)(param_1 + 400) = uVar3;
  *(undefined8 *)(param_1 + 0x198) = uVar4;
  *(undefined8 *)(param_1 + 0x1a0) = uVar3;
  *(undefined8 *)(param_1 + 0x1a8) = uVar4;
  *(undefined8 *)(param_1 + 0x1b0) = uVar3;
  *(undefined8 *)(param_1 + 0x1b8) = uVar4;
  *(undefined8 *)(param_1 + 0x1c0) = uVar3;
  *(undefined8 *)(param_1 + 0x1c8) = uVar4;
  *(undefined8 *)(param_1 + 0x1d0) = uVar3;
  *(undefined8 *)(param_1 + 0x1d8) = uVar4;
  *(undefined8 *)(param_1 + 0x1e0) = uVar3;
  *(undefined8 *)(param_1 + 0x1e8) = uVar4;
  *(undefined8 *)(param_1 + 0x1f0) = uVar3;
  *(undefined8 *)(param_1 + 0x1f8) = uVar4;
  *(undefined8 *)(param_1 + 0x200) = 0;
  *(undefined8 *)(param_1 + 0x208) = 0;
  uVar6 = 0;
  if (*(longlong *)(param_1 + 0x2e8) != 0) {
    lVar8 = 0;
    do {
      lVar8 = lVar8 + 0x28;
      uVar6 = uVar6 + 1;
      *(undefined1 *)(*(longlong *)(param_1 + 0x2e0) + -0x27 + lVar8) = 0;
    } while (uVar6 < *(ulonglong *)(param_1 + 0x2e8));
  }
  cVar5 = FUN_1001447a0(param_1,*(undefined8 *)(param_1 + 0x20),0);
  if (cVar5 == '\0') {
    return 0;
  }
  if (*(longlong *)(param_1 + 0x178) != 0) {
    uVar6 = *(ulonglong *)(param_1 + 0x180);
    puVar9 = (ulonglong *)(param_1 + 400);
    uVar10 = 1;
    do {
      uVar2 = puVar9[-1];
      if ((uVar2 != 0xffffffffffffffff) && (uVar2 < uVar6)) {
        puVar7 = *(ulonglong **)(param_1 + 0x2b0);
        puVar1 = puVar7 + *(longlong *)(param_1 + 0x2b8);
        for (; puVar7 != puVar1; puVar7 = puVar7 + 1) {
          if (uVar2 == *puVar7) goto code_r0x0001001460e7;
        }
        uVar6 = uVar2;
      }
code_r0x0001001460e7:
      uVar2 = *puVar9;
      if ((uVar2 != 0xffffffffffffffff) && (uVar2 < uVar6)) {
        puVar7 = *(ulonglong **)(param_1 + 0x2b0);
        puVar1 = puVar7 + *(longlong *)(param_1 + 0x2b8);
        for (; puVar7 != puVar1; puVar7 = puVar7 + 1) {
          if (uVar2 == *puVar7) goto code_r0x000100146121;
        }
        uVar6 = uVar2;
      }
code_r0x000100146121:
      uVar2 = puVar9[1];
      if ((uVar2 != 0xffffffffffffffff) && (uVar2 < uVar6)) {
        puVar7 = *(ulonglong **)(param_1 + 0x2b0);
        puVar1 = puVar7 + *(longlong *)(param_1 + 0x2b8);
        for (; puVar7 != puVar1; puVar7 = puVar7 + 1) {
          if (uVar2 == *puVar7) goto code_r0x000100146158;
        }
        uVar6 = uVar2;
      }
code_r0x000100146158:
      uVar2 = puVar9[2];
      if ((uVar2 != 0xffffffffffffffff) && (uVar2 < uVar6)) {
        puVar7 = *(ulonglong **)(param_1 + 0x2b0);
        puVar1 = puVar7 + *(longlong *)(param_1 + 0x2b8);
        for (; puVar7 != puVar1; puVar7 = puVar7 + 1) {
          if (uVar2 == *puVar7) goto code_r0x000100146191;
        }
        uVar6 = uVar2;
      }
code_r0x000100146191:
      uVar2 = puVar9[3];
      if ((uVar2 != 0xffffffffffffffff) && (uVar2 < uVar6)) {
        puVar7 = *(ulonglong **)(param_1 + 0x2b0);
        puVar1 = puVar7 + *(longlong *)(param_1 + 0x2b8);
        for (; puVar7 != puVar1; puVar7 = puVar7 + 1) {
          if (uVar2 == *puVar7) goto code_r0x0001001461c8;
        }
        uVar6 = uVar2;
      }
code_r0x0001001461c8:
      uVar10 = uVar10 + 5;
      puVar9 = puVar9 + 5;
    } while (uVar10 < 0x10);
    *(ulonglong *)(*(longlong *)(param_1 + 0x178) + 0x20) = uVar6;
  }
  return 1;
}

