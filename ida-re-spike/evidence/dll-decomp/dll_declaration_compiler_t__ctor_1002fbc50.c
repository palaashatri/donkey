// requested: declaration_compiler_t__ctor
// resolved: declaration_compiler_t__ctor @ 1002fbc50


void declaration_compiler_t__ctor(longlong param_1)

{
  longlong lVar1;
  undefined8 uVar2;
  
                    /* 0x2fbc50  263  declaration_compiler_t__ctor */
  lVar1 = FUN_1015ef998(0x2e8);
  if (lVar1 == 0) {
    *(undefined8 *)(param_1 + 0x20) = 0;
    return;
  }
  uVar2 = FUN_1002e8540(lVar1,param_1);
  *(undefined8 *)(param_1 + 0x20) = uVar2;
  return;
}

