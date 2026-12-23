// requested: LPH
// resolved: LPH @ 130077770


/* WARNING: Control flow encountered bad instruction data */
/* WARNING: Removing unreachable block (ram,0x00013007779b) */

void LPH(byte *param_1)

{
  char cVar1;
  uint uVar2;
  undefined3 uVar3;
  byte bVar4;
  char *in_RAX;
  int *piVar5;
  char *pcVar6;
  char cVar7;
  
                    /* 0x77770  1  LPH */
  cVar7 = (char)param_1;
  *in_RAX = *in_RAX + (char)in_RAX;
  uVar3 = (undefined3)((ulonglong)in_RAX >> 8);
  cVar1 = (char)in_RAX + 'z';
  uVar2 = CONCAT31(uVar3,cVar1) | 0xf000000;
  piVar5 = (int *)(ulonglong)uVar2;
  *piVar5 = *piVar5 + uVar2;
  *(char *)piVar5 = (char)*piVar5 + cVar7;
  *(char *)piVar5 = (char)*piVar5 + cVar1;
  *(char *)piVar5 = (char)*piVar5 + cVar7;
  *(char *)piVar5 = (char)*piVar5 + cVar1;
  bVar4 = cVar1 + (char)((ulonglong)in_RAX >> 8) + 6;
  pcVar6 = (char *)(ulonglong)(CONCAT31(uVar3,bVar4) | 0xf000000);
  *param_1 = *param_1 ^ bVar4;
  *pcVar6 = *pcVar6 + bVar4;
  pcVar6[5] = pcVar6[5] + cVar7;
                    /* WARNING: Bad instruction - Truncating control flow here */
  halt_baddata();
}

