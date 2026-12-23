// requested: callui
// resolved: callui @ 101f6c5b0


/* WARNING: Control flow encountered bad instruction data */

void callui(int *param_1,longlong param_2)

{
  char cVar1;
  uint uVar2;
  char cVar4;
  char *in_RAX;
  char *pcVar3;
  char cVar5;
  uint uVar6;
  undefined8 unaff_RBX;
  
                    /* 0x1f6c5b0  150  callui */
  *(byte *)(param_2 + 5) = *(byte *)(param_2 + 5) & (byte)((ulonglong)param_2 >> 8);
  *(char *)param_1 = (char)*param_1 + (char)in_RAX;
  *in_RAX = *in_RAX + (char)in_RAX;
  *in_RAX = *in_RAX + (char)param_1;
  pcVar3 = (char *)((ulonglong)in_RAX | 0x99);
  *param_1 = *param_1 + (int)pcVar3;
  cVar1 = (char)pcVar3;
  *pcVar3 = *pcVar3 + cVar1;
  *pcVar3 = *pcVar3 + cVar1;
  *pcVar3 = *pcVar3 + cVar1;
  *pcVar3 = *pcVar3 + cVar1;
  *pcVar3 = *pcVar3 + cVar1;
  *pcVar3 = *pcVar3 + cVar1;
  *pcVar3 = *pcVar3 + cVar1;
  *pcVar3 = *pcVar3 + cVar1;
  *pcVar3 = *pcVar3 + cVar1;
  *pcVar3 = *pcVar3 + cVar1;
  *pcVar3 = *pcVar3 + cVar1;
  *pcVar3 = *pcVar3 + cVar1;
  *pcVar3 = *pcVar3 + cVar1;
  *pcVar3 = *pcVar3 + cVar1;
  *pcVar3 = *pcVar3 + cVar1;
  *pcVar3 = *pcVar3 + cVar1;
  *pcVar3 = *pcVar3 + cVar1;
  uVar2 = (uint)(short)pcVar3;
  pcVar3 = (char *)(ulonglong)uVar2;
  *param_1 = *param_1 + uVar2;
  *pcVar3 = *pcVar3 + cVar1;
  *pcVar3 = *pcVar3 + (char)((ulonglong)param_1 >> 8);
  uVar6 = (uint)CONCAT11((char)((ulonglong)unaff_RBX >> 8) + (char)param_1,(char)unaff_RBX) &
          *(uint *)((longlong)param_1 + 0x101);
  pcVar3[0x23] = pcVar3[0x23] + (char)uVar6;
  *param_1 = *param_1 + uVar2;
  *pcVar3 = *pcVar3 + cVar1;
  cVar5 = (char)((int)uVar2 >> 0x1f);
  pcVar3[0x23] = pcVar3[0x23] + cVar5;
  *param_1 = *param_1 + uVar2;
  *pcVar3 = *pcVar3 + cVar1;
  pcVar3[0x23] = pcVar3[0x23] + (char)(uVar6 >> 8);
  *param_1 = *param_1 + uVar2;
  *pcVar3 = *pcVar3 + cVar1;
  pcVar3[0x1019923] = pcVar3[0x1019923] + cVar5;
  *pcVar3 = *pcVar3 + cVar1;
  cVar4 = (char)((ulonglong)in_RAX >> 8);
  pcVar3[0x1019923] = pcVar3[0x1019923] + cVar4;
  *pcVar3 = *pcVar3 + cVar1;
  pcVar3[0x1019923] = pcVar3[0x1019923] + cVar5;
  *pcVar3 = *pcVar3 + cVar1;
  cVar1 = cVar1 * '\x02' + cVar5 * '\x02' + cVar4;
  pcVar3 = (char *)(ulonglong)CONCAT31((int3)cVar4,cVar1);
  *pcVar3 = *pcVar3 + cVar1;
  pcVar3 = (char *)((ulonglong)CONCAT31((int3)cVar4,cVar1) & 0xffffffffffffff99);
  *param_1 = *param_1 + (int)pcVar3;
  *pcVar3 = *pcVar3 + (char)pcVar3;
  *pcVar3 = *pcVar3 + cVar5;
  *param_1 = *param_1 + (int)pcVar3;
  *pcVar3 = *pcVar3 + (char)pcVar3;
  *pcVar3 = *pcVar3 + cVar5;
                    /* WARNING: Bad instruction - Truncating control flow here */
  halt_baddata();
}

