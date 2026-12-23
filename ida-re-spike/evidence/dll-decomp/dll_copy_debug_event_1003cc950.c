// requested: copy_debug_event
// resolved: copy_debug_event @ 1003cc950


void copy_debug_event(undefined4 *param_1,undefined4 *param_2)

{
  code *pcVar1;
  undefined4 uVar2;
  undefined4 uVar3;
  undefined4 uVar4;
  uint uVar5;
  longlong lVar6;
  
                    /* 0x3cc950  204  copy_debug_event */
  if (param_1 != param_2) {
    set_debug_event_code(param_1,param_2[5] & 0xfffffff);
    uVar5 = param_2[5] & 0xfffffff;
    switch(uVar5) {
    case 1:
    case 8:
    case 0xb:
      if ((0xb < uVar5) || ((0x902U >> (param_2[5] & 0x1f) & 1) == 0)) {
DAT_1003ccb3a:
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
      uVar5 = param_1[5] & 0xfffffff;
      if ((uVar5 != 1) && ((uVar5 != 0xb && (uVar5 != 8)))) goto DAT_1003ccb3a;
      if (param_1 + 6 != param_2 + 6) {
        lVar6 = *(longlong *)(param_2 + 8) + -1;
        if (*(longlong *)(param_2 + 8) == 0) {
          lVar6 = 0;
        }
        if (lVar6 == 0) {
          *(undefined8 *)(param_1 + 8) = 0;
        }
        else {
          FUN_10002b4d0(param_1 + 6,*(undefined8 *)(param_2 + 6));
        }
      }
      *(undefined8 *)(param_1 + 0xc) = *(undefined8 *)(param_2 + 0xc);
      *(undefined8 *)(param_1 + 0xe) = *(undefined8 *)(param_2 + 0xe);
      *(undefined8 *)(param_1 + 0x10) = *(undefined8 *)(param_2 + 0x10);
      break;
    case 2:
    case 4:
      if ((uVar5 - 2 & 0xfffffffd) != 0) {
code_r0x0001003ccb4f:
        if (under_debugger == '\0') {
          interr(0xce0);
          pcVar1 = (code *)swi(3);
          (*pcVar1)();
          return;
        }
        pcVar1 = (code *)swi(3);
        (*pcVar1)();
        return;
      }
      if (((param_1[5] & 0xfffffff) != 2) && ((param_1[5] & 0xfffffff) != 4))
      goto code_r0x0001003ccb4f;
      param_1[6] = param_2[6];
      break;
    case 3:
    case 9:
    case 10:
      if (((uVar5 != 3) && (1 < uVar5 - 9)) ||
         (((param_1[5] & 0xfffffff) != 3 && (1 < (param_1[5] & 0xfffffff) - 9)))) {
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
      FUN_100049100(param_1 + 6,param_2 + 6);
      break;
    case 5:
      uVar2 = param_2[7];
      uVar3 = param_2[8];
      uVar4 = param_2[9];
      if ((param_1[5] & 0xfffffff) != 5) {
        if (under_debugger == '\0') {
          interr(0xce2);
          pcVar1 = (code *)swi(3);
          (*pcVar1)();
          return;
        }
        pcVar1 = (code *)swi(3);
        (*pcVar1)();
        return;
      }
      param_1[6] = param_2[6];
      param_1[7] = uVar2;
      param_1[8] = uVar3;
      param_1[9] = uVar4;
      break;
    case 7:
      if ((param_1[5] & 0xfffffff) != 7) {
        if (under_debugger == '\0') {
          interr(0xce3);
          pcVar1 = (code *)swi(3);
          (*pcVar1)();
          return;
        }
        pcVar1 = (code *)swi(3);
        (*pcVar1)();
        return;
      }
      param_1[6] = param_2[6];
      *(undefined1 *)(param_1 + 7) = *(undefined1 *)(param_2 + 7);
      *(undefined8 *)(param_1 + 8) = *(undefined8 *)(param_2 + 8);
      if (param_1 + 10 != param_2 + 10) {
        lVar6 = *(longlong *)(param_2 + 0xc) + -1;
        if (*(longlong *)(param_2 + 0xc) == 0) {
          lVar6 = 0;
        }
        if (lVar6 == 0) {
          *(undefined8 *)(param_1 + 0xc) = 0;
        }
        else {
          FUN_10002b4d0(param_1 + 10,*(undefined8 *)(param_2 + 10));
        }
      }
    }
    *param_1 = *param_2;
    param_1[1] = param_2[1];
    *(undefined8 *)(param_1 + 2) = *(undefined8 *)(param_2 + 2);
    *(undefined1 *)(param_1 + 4) = *(undefined1 *)(param_2 + 4);
  }
  return;
}

