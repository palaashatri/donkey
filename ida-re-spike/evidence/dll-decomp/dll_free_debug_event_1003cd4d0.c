// requested: free_debug_event
// resolved: free_debug_event @ 1003cd4d0


void free_debug_event(longlong param_1)

{
  code *pcVar1;
  longlong lVar2;
  uint uVar3;
  
                    /* 0x3cd4d0  491  free_debug_event */
  uVar3 = *(uint *)(param_1 + 0x14) & 0xfffffff;
  switch(uVar3) {
  case 1:
  case 8:
  case 0xb:
    if ((0xb < uVar3) || ((0x902U >> (*(uint *)(param_1 + 0x14) & 0x1f) & 1) == 0)) {
      if (under_debugger == '\0') {
        interr(0xcdf);
        pcVar1 = (code *)swi(3);
        (*pcVar1)();
        return;
      }
      pcVar1 = (code *)swi(3);
      (*pcVar1)();
      return;
    }
    break;
  default:
    goto code_r0x0001003cd591;
  case 3:
  case 9:
  case 10:
    if ((uVar3 != 3) && (1 < uVar3 - 9)) {
      if (under_debugger == '\0') {
        interr(0xce1);
        pcVar1 = (code *)swi(3);
        (*pcVar1)();
        return;
      }
      pcVar1 = (code *)swi(3);
      (*pcVar1)();
      return;
    }
    break;
  case 5:
    FUN_1000499b0(param_1);
    *(undefined4 *)(param_1 + 0x14) = 0;
    return;
  case 7:
    lVar2 = FUN_10004a6d0(param_1);
    if (*(longlong *)(lVar2 + 0x10) != 0) {
      *(undefined8 *)(lVar2 + 0x18) = 0;
      func_0x0001003afc60();
      *(undefined8 *)(lVar2 + 0x10) = 0;
      *(undefined8 *)(lVar2 + 0x20) = 0;
    }
    goto code_r0x0001003cd591;
  }
  if (*(longlong *)(param_1 + 0x18) != 0) {
    *(undefined8 *)(param_1 + 0x20) = 0;
    func_0x0001003afc60();
    *(undefined8 *)(param_1 + 0x18) = 0;
    *(undefined8 *)(param_1 + 0x28) = 0;
  }
code_r0x0001003cd591:
  *(undefined4 *)(param_1 + 0x14) = 0;
  return;
}

