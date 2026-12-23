// requested: calc_idasgn_state
// resolved: calc_idasgn_state @ 100229a80


int calc_idasgn_state(int param_1)

{
  undefined8 *puVar1;
  char cVar2;
  int iVar3;
  
                    /* 0x229a80  133  calc_idasgn_state */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  iVar3 = func_0x000100363820(puVar1 + 0x119,*puVar1,0xfffffffffffffffe,0x41);
  if (iVar3 <= param_1) {
    return 1;
  }
  iVar3 = func_0x000100363820(puVar1 + 0x119,*puVar1,0xffffffffffffffff,0x41);
  if (param_1 < iVar3) {
    cVar2 = func_0x000100363820(puVar1 + 0x119,*puVar1,(longlong)param_1,0x1050);
    return 3 - (uint)(cVar2 != '\0');
  }
  return 4;
}

