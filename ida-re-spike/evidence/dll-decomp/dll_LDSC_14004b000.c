// requested: LDSC
// resolved: LDSC @ 14004b000


/* WARNING: Control flow encountered bad instruction data */

void LDSC(longlong param_1)

{
  char *pcVar1;
  byte bVar2;
  byte bVar3;
  int in_EAX;
  undefined4 in_register_00000004;
  
                    /* 0x4b000  1  LDSC */
  bVar3 = (byte)in_EAX;
  *(byte *)CONCAT44(in_register_00000004,in_EAX) =
       *(char *)CONCAT44(in_register_00000004,in_EAX) + bVar3;
  *(byte *)CONCAT44(in_register_00000004,in_EAX) =
       *(char *)CONCAT44(in_register_00000004,in_EAX) + bVar3;
  *(byte *)CONCAT44(in_register_00000004,in_EAX) =
       *(char *)CONCAT44(in_register_00000004,in_EAX) + bVar3;
  if (param_1 == 1 || *(char *)CONCAT44(in_register_00000004,in_EAX) == '\0') {
    pcVar1 = (char *)(CONCAT44(in_register_00000004,in_EAX) + 1);
    *pcVar1 = *pcVar1 + bVar3;
    *(byte *)CONCAT44(in_register_00000004,in_EAX) =
         *(char *)CONCAT44(in_register_00000004,in_EAX) + bVar3;
    bVar2 = *(byte *)CONCAT44(in_register_00000004,in_EAX);
    *(byte *)CONCAT44(in_register_00000004,in_EAX) =
         *(char *)CONCAT44(in_register_00000004,in_EAX) + bVar3;
    *(byte *)CONCAT44(in_register_00000004,in_EAX) =
         *(char *)CONCAT44(in_register_00000004,in_EAX) + bVar3 + CARRY1(bVar2,bVar3);
    *(int *)CONCAT44(in_register_00000004,in_EAX) =
         *(int *)CONCAT44(in_register_00000004,in_EAX) + in_EAX;
    *(byte *)CONCAT44(in_register_00000004,in_EAX) =
         *(char *)CONCAT44(in_register_00000004,in_EAX) + bVar3;
    *(byte *)CONCAT44(in_register_00000004,in_EAX) =
         *(char *)CONCAT44(in_register_00000004,in_EAX) + bVar3;
    *(byte *)CONCAT44(in_register_00000004,in_EAX) =
         *(char *)CONCAT44(in_register_00000004,in_EAX) + bVar3;
  }
  *(byte *)CONCAT44(in_register_00000004,in_EAX) =
       *(char *)CONCAT44(in_register_00000004,in_EAX) + bVar3;
  *(byte *)CONCAT44(in_register_00000004,in_EAX) =
       *(char *)CONCAT44(in_register_00000004,in_EAX) + bVar3;
                    /* WARNING: Bad instruction - Truncating control flow here */
  halt_baddata();
}

