// requested: PLUGIN
// resolved: PLUGIN @ 180020050


/* WARNING: Control flow encountered bad instruction data */
/* WARNING: Instruction at (ram,0x0001800200a4) overlaps instruction at (ram,0x0001800200a3)
    */

void PLUGIN(char *param_1)

{
  byte bVar1;
  code *pcVar2;
  char cVar3;
  byte bVar4;
  uint uVar5;
  byte *in_RAX;
  undefined7 uVar9;
  char *pcVar6;
  byte *pbVar7;
  int *piVar8;
  byte unaff_BH;
  longlong unaff_RSI;
  
                    /* 0x20050  1  PLUGIN */
  bVar1 = *in_RAX;
  bVar4 = (byte)in_RAX;
  *in_RAX = *in_RAX + bVar4;
  *param_1 = *param_1 + bVar4 + CARRY1(bVar1,bVar4);
  *in_RAX = *in_RAX + bVar4;
  cVar3 = cRam0000000001800011;
  uVar9 = (undefined7)((ulonglong)in_RAX >> 8);
  pcVar6 = (char *)CONCAT71(uVar9,cRam0000000001800011);
  *pcVar6 = *pcVar6 + cRam0000000001800011;
  *pcVar6 = *pcVar6 + cVar3;
  *pcVar6 = *pcVar6 + cVar3;
  *pcVar6 = *pcVar6 + cVar3;
  *pcVar6 = *pcVar6 + cVar3;
  *pcVar6 = *pcVar6 + cVar3;
  *pcVar6 = *pcVar6 + cVar3;
  *pcVar6 = *pcVar6 + cVar3;
  *pcVar6 = *pcVar6 + cVar3;
  *pcVar6 = *pcVar6 + cVar3;
  *pcVar6 = *pcVar6 + cVar3;
  *pcVar6 = *pcVar6 + cVar3;
  *pcVar6 = *pcVar6 + cVar3;
  *pcVar6 = *pcVar6 + cVar3;
  *pcVar6 = *pcVar6 + cVar3;
  pcVar6[0x1800174] = pcVar6[0x1800174] + (char)((ulonglong)in_RAX >> 8);
  *pcVar6 = *pcVar6 + cVar3;
  *pcVar6 = *pcVar6 + cVar3;
  *pcVar6 = *pcVar6 + cVar3;
  *pcVar6 = *pcVar6 + cVar3;
  *pcVar6 = *pcVar6 + cVar3;
  bVar4 = cVar3 + unaff_BH;
  pbVar7 = (byte *)CONCAT71(uVar9,bVar4);
  *pbVar7 = *pbVar7 + bVar4;
  *(byte *)(unaff_RSI + 1) = *(byte *)(unaff_RSI + 1) ^ 0x80;
  *param_1 = *param_1;
  bVar1 = *pbVar7;
  *pbVar7 = *pbVar7 + bVar4;
  uVar5 = (uint)(short)pbVar7;
  piVar8 = (int *)(ulonglong)uVar5;
  if (CARRY1(bVar1,bVar4) || *pbVar7 == 0) {
    *piVar8 = *piVar8 + uVar5;
  }
  *param_1 = *param_1;
  *(byte *)piVar8 = (char)*piVar8 + bVar4;
  param_1[0x18001] = param_1[0x18001] ^ unaff_BH;
  *(byte *)piVar8 = (char)*piVar8 + bVar4;
  *(byte *)piVar8 = (char)*piVar8 + bVar4;
  *(byte *)piVar8 = (char)*piVar8 + bVar4;
  *piVar8 = *piVar8 + uVar5;
  *(byte *)piVar8 = (char)*piVar8 + bVar4;
  *(byte *)piVar8 = (char)*piVar8 + bVar4;
  cRam0000000000018001 = cRam0000000000018001 + -0x80;
  bRam000000002b992ddf = bVar4;
  *(byte *)piVar8 = (char)*piVar8 + bVar4;
  *(byte *)piVar8 = (char)*piVar8 + bVar4;
  *(byte *)piVar8 = (char)*piVar8 + bVar4;
  *(byte *)piVar8 = (char)*piVar8 + bVar4;
  *(byte *)piVar8 = (char)*piVar8 + bVar4;
  *(byte *)piVar8 = (char)*piVar8 + bVar4;
  *(byte *)piVar8 = (char)*piVar8 + bVar4;
  *(byte *)piVar8 = (char)*piVar8 + bVar4;
  *(byte *)piVar8 = (char)*piVar8 + bVar4;
  *(byte *)piVar8 = (char)*piVar8 + bVar4;
  *(byte *)piVar8 = (char)*piVar8 + bVar4;
  *(byte *)piVar8 = (char)*piVar8 + bVar4;
  *(byte *)piVar8 = (char)*piVar8 + bVar4;
  *(byte *)piVar8 = (char)*piVar8 + bVar4;
  *(byte *)piVar8 = (char)*piVar8 + bVar4;
  *(byte *)piVar8 = (char)*piVar8 + bVar4;
  *(byte *)piVar8 = (char)*piVar8 + bVar4;
  *(byte *)piVar8 = (char)*piVar8 + bVar4;
  *(byte *)piVar8 = (char)*piVar8 + bVar4;
  *(byte *)piVar8 = (char)*piVar8 + bVar4;
  *(byte *)piVar8 = (char)*piVar8 + bVar4;
  *(byte *)piVar8 = (char)*piVar8 + bVar4;
  *(byte *)piVar8 = (char)*piVar8 + bVar4;
  *(byte *)piVar8 = (char)*piVar8 + bVar4;
  *(byte *)piVar8 = (char)*piVar8 + bVar4;
  *(byte *)piVar8 = (char)*piVar8 + bVar4;
  *(byte *)piVar8 = (char)*piVar8 + bVar4;
  pcVar2 = (code *)swi(0x5d);
  (*pcVar2)();
                    /* WARNING: Bad instruction - Truncating control flow here */
  halt_baddata();
}

