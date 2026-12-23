// requested: 0x140001800
// resolved: FUN_140001800 @ 140001800


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int FUN_140001800(undefined1 (*param_1) [16])

{
  uint uVar1;
  undefined8 uVar2;
  undefined1 auVar3 [16];
  int iVar4;
  int iVar5;
  undefined1 (*pauVar6) [16];
  longlong lVar7;
  uint uVar8;
  uint uVar9;
  undefined8 *puVar10;
  undefined1 auVar11 [16];
  
  iVar4 = iRam0000000140006038;
  auVar3 = _UNK_140004850;
  puVar10 = (undefined8 *)&UNK_140004320;
  uVar9 = 0;
  uVar8 = 0;
  while( true ) {
    uVar2 = *puVar10;
    iVar5 = func_0x000140003086(param_1[4] + 4,uVar2,0x3c);
    if (iVar5 == 0) break;
    if (iVar4 < 2) {
      lVar7 = 0x20;
      pauVar6 = param_1;
      do {
        uVar1 = *(uint *)*pauVar6;
        *(uint *)*pauVar6 =
             uVar1 >> 0x18 | (uVar1 & 0xff0000) >> 8 | (uVar1 & 0xff00) << 8 | uVar1 << 0x18;
        lVar7 = lVar7 + -1;
        pauVar6 = (undefined1 (*) [16])(*pauVar6 + 4);
      } while (lVar7 != 0);
    }
    else {
      lVar7 = 2;
      pauVar6 = param_1;
      do {
        auVar11 = pshufb(*pauVar6,auVar3);
        *pauVar6 = auVar11;
        auVar11 = pshufb(pauVar6[1],auVar3);
        pauVar6[1] = auVar11;
        auVar11 = pshufb(pauVar6[2],auVar3);
        pauVar6[2] = auVar11;
        auVar11 = pshufb(pauVar6[3],auVar3);
        pauVar6[3] = auVar11;
        lVar7 = lVar7 + -1;
        pauVar6 = pauVar6 + 4;
      } while (lVar7 != 0);
    }
    uVar9 = uVar9 ^ 1;
    iVar5 = func_0x000140003086(param_1[4] + 4,uVar2,0x3c);
    if (iVar5 == 0) break;
    uVar8 = uVar8 + 1;
    puVar10 = puVar10 + 1;
    if (1 < uVar8) {
      return 0;
    }
  }
  return uVar9 + 1;
}

