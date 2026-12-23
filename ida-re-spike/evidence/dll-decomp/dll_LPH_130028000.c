// requested: LPH
// resolved: LPH @ 130028000


/* WARNING: Control flow encountered bad instruction data */

void LPH(char param_1)

{
  char in_AL;
  undefined7 in_register_00000001;
  char *unaff_RDI;
  
                    /* 0x28000  1  LPH */
  *(char *)CONCAT71(in_register_00000001,in_AL) =
       *(char *)CONCAT71(in_register_00000001,in_AL) + in_AL;
  *(char *)CONCAT71(in_register_00000001,in_AL) =
       *(char *)CONCAT71(in_register_00000001,in_AL) + in_AL;
  *unaff_RDI = *unaff_RDI + param_1;
                    /* WARNING: Bad instruction - Truncating control flow here */
  halt_baddata();
}

