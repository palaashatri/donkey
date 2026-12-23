// requested: set_debug_event_code
// resolved: set_debug_event_code @ 1003ce210


void set_debug_event_code(longlong param_1,int param_2)

{
  code *pcVar1;
  longlong lVar2;
  uint uVar3;
  bool bVar4;
  
                    /* 0x3ce210  1616  set_debug_event_code */
  if (param_1 == 0) {
    return;
  }
  switch(param_2 + -1) {
  case 0:
  case 7:
  case 10:
    uVar3 = *(uint *)(param_1 + 0x14) & 0xfffffff;
    if (((uVar3 == 1) || (uVar3 == 0xb)) || (uVar3 == 8)) {
code_r0x0001003ce270:
      *(int *)(param_1 + 0x14) = param_2;
      return;
    }
    break;
  case 1:
  case 3:
    uVar3 = *(uint *)(param_1 + 0x14) & 0xfffffff;
    if (uVar3 == 2) goto code_r0x0001003ce270;
    if (uVar3 == 4) {
      *(int *)(param_1 + 0x14) = param_2;
      return;
    }
    break;
  case 2:
  case 8:
  case 9:
    uVar3 = *(uint *)(param_1 + 0x14) & 0xfffffff;
    if (uVar3 == 3) goto code_r0x0001003ce270;
    if (uVar3 - 9 < 2) {
      *(int *)(param_1 + 0x14) = param_2;
      return;
    }
    break;
  case 4:
    bVar4 = (*(uint *)(param_1 + 0x14) & 0xfffffff) == 5;
    goto code_r0x0001003ce2c7;
  case 6:
    bVar4 = (*(uint *)(param_1 + 0x14) & 0xfffffff) == 7;
code_r0x0001003ce2c7:
    if (bVar4) {
      return;
    }
  }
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
    goto code_r0x0001003ce31e;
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
code_r0x0001003ce31e:
    if (*(longlong *)(param_1 + 0x18) != 0) {
      *(undefined8 *)(param_1 + 0x20) = 0;
      qfree();
      *(undefined8 *)(param_1 + 0x18) = 0;
      *(undefined8 *)(param_1 + 0x28) = 0;
    }
    break;
  case 5:
    FUN_1000499b0(param_1);
    break;
  case 7:
    lVar2 = FUN_10004a6d0(param_1);
    if (*(longlong *)(lVar2 + 0x10) != 0) {
      *(undefined8 *)(lVar2 + 0x18) = 0;
      qfree();
      *(undefined8 *)(lVar2 + 0x10) = 0;
      *(undefined8 *)(lVar2 + 0x20) = 0;
    }
  }
  *(undefined4 *)(param_1 + 0x14) = 0;
  if (param_2 == 0) {
    return;
  }
  *(int *)(param_1 + 0x14) = param_2;
  switch(param_2 + -1) {
  case 0:
  case 2:
  case 7:
  case 8:
  case 9:
  case 10:
    *(undefined8 *)(param_1 + 0x18) = 0;
    *(undefined8 *)(param_1 + 0x20) = 0;
    break;
  default:
    goto code_r0x0001003ce3b1;
  case 4:
    *(undefined8 *)(param_1 + 0x18) = 0xffffffffffffffff;
    *(undefined8 *)(param_1 + 0x20) = 0xffffffffffffffff;
    return;
  case 6:
    *(undefined8 *)(param_1 + 0x30) = 0;
    *(undefined8 *)(param_1 + 0x38) = 0;
  }
  *(undefined8 *)(param_1 + 0x28) = 0;
code_r0x0001003ce3b1:
  return;
}

