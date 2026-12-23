// requested: jvalue_t_clear
// resolved: jvalue_t_clear @ 100362e60


void jvalue_t_clear(undefined8 *param_1)

{
  code *pcVar1;
  longlong lVar2;
  longlong lVar3;
  longlong *plVar4;
  longlong *plVar5;
  
                    /* 0x362e60  1042  jvalue_t_clear */
  switch(*(undefined4 *)param_1) {
  case 0:
  case 1:
  case 5:
  case 6:
  case 7:
    goto code_r0x000100362f96;
  case 2:
    plVar5 = (longlong *)param_1[1];
    if (plVar5 == (longlong *)0x0) goto code_r0x000100362f96;
    if (*plVar5 != 0) {
      plVar5[1] = 0;
      func_0x0001003afc60();
      *plVar5 = 0;
      plVar5[2] = 0;
    }
    break;
  case 3:
    plVar5 = (longlong *)param_1[1];
    if (plVar5 != (longlong *)0x0) {
      if (*plVar5 != 0) {
        lVar2 = plVar5[1];
        if (lVar2 != 0) {
          lVar3 = 0;
          do {
            plVar4 = (longlong *)(*plVar5 + lVar3);
            jvalue_t_clear(plVar4 + 3);
            if (*plVar4 != 0) {
              plVar4[1] = 0;
              func_0x0001003afc60();
              *plVar4 = 0;
              plVar4[2] = 0;
            }
            lVar3 = lVar3 + 0x28;
            lVar2 = lVar2 + -1;
          } while (lVar2 != 0);
        }
        plVar5[1] = 0;
        func_0x0001003afc60(*plVar5);
        *plVar5 = 0;
        plVar5[2] = 0;
      }
      func_0x0001003afc60(plVar5);
    }
    goto code_r0x000100362f96;
  case 4:
    plVar5 = (longlong *)param_1[1];
    if (plVar5 == (longlong *)0x0) goto code_r0x000100362f96;
    if (*plVar5 != 0) {
      lVar2 = plVar5[1];
      if (lVar2 != 0) {
        lVar3 = 0;
        do {
          jvalue_t_clear(*plVar5 + lVar3);
          lVar3 = lVar3 + 0x10;
          lVar2 = lVar2 + -1;
        } while (lVar2 != 0);
      }
      plVar5[1] = 0;
      func_0x0001003afc60(*plVar5);
      *plVar5 = 0;
      plVar5[2] = 0;
    }
    break;
  default:
    if (under_debugger == '\0') {
      interr(0x523);
      pcVar1 = (code *)swi(3);
      (*pcVar1)();
      return;
    }
    pcVar1 = (code *)swi(3);
    (*pcVar1)();
    return;
  }
  func_0x0001015ef9d4(plVar5,0x18);
code_r0x000100362f96:
  *param_1 = 0;
  param_1[1] = 0;
  return;
}

