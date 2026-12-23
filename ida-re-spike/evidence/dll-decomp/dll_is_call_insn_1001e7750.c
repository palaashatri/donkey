// requested: is_call_insn
// resolved: is_call_insn @ 1001e7750


bool is_call_insn(longlong param_1)

{
  char cVar1;
  uint uVar2;
  bool bVar3;
  
                    /* 0x1e7750  981  is_call_insn */
  uVar2 = FUN_10004bce0(0x22,param_1);
  bVar3 = false;
  if (uVar2 == 0) {
    cVar1 = has_insn_feature(*(undefined2 *)(param_1 + 0x18),2);
    bVar3 = cVar1 == '\0';
  }
  return !bVar3 && uVar2 < 0x80000000;
}

