// requested: lex_term_file
// resolved: lex_term_file @ 10035cbf0


void lex_term_file(undefined8 *param_1,char param_2,undefined8 param_3,undefined8 param_4)

{
  longlong lVar1;
  longlong lVar2;
  undefined8 unaff_RDI;
  longlong lVar3;
  
  if (param_2 != '\0') {
    FUN_100358a20(param_1,0,0);
  }
  lVar3 = param_1[0x23];
  while (lVar3 != 0) {
    if (param_1[0x25] != 0) {
      qfclose();
    }
    func_0x0001003afc60(param_1[0x26]);
    param_1[0x26] = 0;
    lVar3 = param_1[0x23];
    lVar2 = param_1[0x22] + lVar3 * 0x28;
    param_1[0x25] = *(undefined8 *)(param_1[0x22] + -0x20 + lVar3 * 0x28);
    *(undefined4 *)(param_1 + 0x27) = *(undefined4 *)(lVar2 + -8);
    param_1[0x26] = *(undefined8 *)(lVar2 + -0x28);
    *(undefined1 *)(param_1 + 0x13) = *(undefined1 *)(lVar2 + -4);
    param_1[0x1c] = *(undefined8 *)(lVar2 + -0x18);
    param_1[0x1d] = *(undefined8 *)(lVar2 + -0x10);
    if (lVar3 == 0) break;
    lVar3 = lVar3 + -1;
    param_1[0x23] = lVar3;
  }
  func_0x0001003afc60(param_1[0x26]);
  param_1[0x26] = 0;
  if (param_1[0x25] != 0) {
    qfclose();
  }
  param_1[0x25] = 0;
  *(undefined4 *)(param_1 + 0x27) = 0xffffffff;
  *(undefined1 *)(param_1 + 0x13) = 0;
  if (param_1[8] != 0) {
    lVar3 = param_1[8];
    do {
      lVar1 = param_1[7];
      lVar2 = lVar3 * 0x38;
      *param_1 = *(undefined8 *)(lVar2 + -0x20 + lVar1);
      param_1[1] = *(undefined8 *)(lVar2 + -0x18 + lVar1);
      *(undefined4 *)(param_1 + 10) = *(undefined4 *)(lVar2 + -8 + lVar1);
      lVar2 = lVar3;
      if (lVar3 != 0) {
        lVar2 = lVar3 + -1;
        param_1[8] = lVar2;
        lVar3 = lVar3 * 0x38 + lVar1;
        if (*(longlong *)(lVar3 + -0x38) != 0) {
          FUN_100036860(lVar3 + -0x38,0,lVar1,param_4,unaff_RDI);
          func_0x0001003afc60(*(undefined8 *)(lVar3 + -0x38));
          *(undefined8 *)(lVar3 + -0x38) = 0;
          *(undefined8 *)(lVar3 + -0x28) = 0;
          lVar2 = param_1[8];
        }
      }
      lVar3 = lVar2;
    } while (lVar2 != 0);
  }
  return;
}

