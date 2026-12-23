// requested: PLUGIN
// resolved: PLUGIN @ 180011000


/* WARNING: Control flow encountered bad instruction data */

void PLUGIN(int *param_1,char param_2)

{
  char *pcVar1;
  byte bVar2;
  byte bVar3;
  char cVar5;
  byte *in_RAX;
  longlong lVar4;
  
                    /* 0x11000  1  PLUGIN */
  bVar2 = *in_RAX;
  bVar3 = (byte)in_RAX;
  *in_RAX = *in_RAX + bVar3;
  *param_1 = *param_1 + (int)in_RAX + (uint)CARRY1(bVar2,bVar3);
  *in_RAX = *in_RAX + bVar3;
  *in_RAX = *in_RAX + param_2;
  in_RAX[1] = in_RAX[1] + bVar3;
  *in_RAX = *in_RAX + bVar3;
  *in_RAX = *in_RAX + bVar3;
  *in_RAX = *in_RAX + bVar3;
  *in_RAX = *in_RAX + bVar3;
  *in_RAX = *in_RAX + bVar3;
  *in_RAX = *in_RAX + bVar3;
  *in_RAX = *in_RAX + bVar3;
  *in_RAX = *in_RAX + bVar3;
  cVar5 = (char)((ulonglong)in_RAX >> 8);
  lVar4 = CONCAT62((int6)((ulonglong)in_RAX >> 0x10),CONCAT11(cVar5 << 1 | cVar5 < '\0',bVar3));
  pcVar1 = (char *)(lVar4 + 1);
  *pcVar1 = *pcVar1 + bVar3;
  pcVar1 = (char *)(lVar4 + 1);
  *pcVar1 = *pcVar1 + bVar3;
                    /* WARNING: Bad instruction - Truncating control flow here */
  halt_baddata();
}

