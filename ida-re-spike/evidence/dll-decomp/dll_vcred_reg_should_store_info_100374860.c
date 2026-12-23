// requested: vcred_reg_should_store_info
// resolved: vcred_reg_should_store_info @ 100374860


bool vcred_reg_should_store_info(void)

{
  int iVar1;
  
                    /* 0x374860  1869  vcred_reg_should_store_info */
  iVar1 = reg_int_op(&UNK_1019c23f8,0,0,0);
  return iVar1 != 0;
}

