// requested: LDSC
// resolved: LDSC @ 14006e030


/* WARNING: Control flow encountered bad instruction data */

void LDSC(void)

{
  char in_AL;
  undefined7 in_register_00000001;
  
                    /* 0x6e030  1  LDSC */
  *(char *)CONCAT71(in_register_00000001,in_AL) =
       *(char *)CONCAT71(in_register_00000001,in_AL) + in_AL;
  *(char *)CONCAT71(in_register_00000001,in_AL) =
       *(char *)CONCAT71(in_register_00000001,in_AL) + in_AL;
  *(char *)CONCAT71(in_register_00000001,in_AL) =
       *(char *)CONCAT71(in_register_00000001,in_AL) + in_AL;
                    /* WARNING: Bad instruction - Truncating control flow here */
  halt_baddata();
}

