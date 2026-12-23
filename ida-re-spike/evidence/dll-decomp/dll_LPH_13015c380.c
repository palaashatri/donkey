// requested: LPH
// resolved: LPH @ 13015c380


/* WARNING: Control flow encountered bad instruction data */

void LPH(void)

{
  char in_AL;
  undefined7 in_register_00000001;
  
                    /* 0x15c380  1  LPH */
  *(char *)CONCAT71(in_register_00000001,in_AL) =
       *(char *)CONCAT71(in_register_00000001,in_AL) + in_AL;
  *(char *)CONCAT71(in_register_00000001,in_AL) =
       *(char *)CONCAT71(in_register_00000001,in_AL) + in_AL;
  *(char *)CONCAT71(in_register_00000001,in_AL) =
       *(char *)CONCAT71(in_register_00000001,in_AL) + in_AL;
                    /* WARNING: Bad instruction - Truncating control flow here */
  halt_baddata();
}

