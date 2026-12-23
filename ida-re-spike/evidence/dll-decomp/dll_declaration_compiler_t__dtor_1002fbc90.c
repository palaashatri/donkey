// requested: declaration_compiler_t__dtor
// resolved: declaration_compiler_t__dtor @ 1002fbc90


void declaration_compiler_t__dtor(longlong param_1)

{
  longlong lVar1;
  
                    /* 0x2fbc90  264  declaration_compiler_t__dtor */
  lVar1 = *(longlong *)(param_1 + 0x20);
  if (lVar1 == 0) {
    *(undefined8 *)(param_1 + 0x20) = 0;
    return;
  }
  FUN_1002e8cc0(lVar1);
  func_0x0001015ef9d4(lVar1,0x2e8);
  *(undefined8 *)(param_1 + 0x20) = 0;
  return;
}

