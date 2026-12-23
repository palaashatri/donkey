// requested: parse_json
// resolved: parse_json @ 1003632e0


ulonglong parse_json(undefined8 param_1,undefined8 param_2,longlong *param_3)

{
  code *pcVar1;
  longlong *plVar2;
  char cVar3;
  uint uVar4;
  uint uVar5;
  ulonglong uVar6;
  longlong lVar7;
  longlong lVar8;
  longlong lVar9;
  code *pcStack_d8;
  undefined *puStack_d0;
  undefined *puStack_c8;
  undefined1 uStack_c0;
  longlong lStack_b8;
  undefined8 uStack_b0;
  undefined8 uStack_a8;
  undefined2 uStack_a0;
  undefined8 uStack_98;
  undefined1 uStack_90;
  undefined8 uStack_88;
  undefined8 uStack_80;
  undefined8 uStack_78;
  longlong lStack_70;
  undefined8 uStack_68;
  undefined8 uStack_60;
  undefined8 uStack_58;
  longlong *plStack_50;
  longlong lStack_48;
  longlong lStack_40;
  longlong lStack_38;
  longlong lStack_30;
  undefined8 uStack_28;
  undefined8 uStack_20;
  
                    /* 0x3632e0  1277  parse_json */
  uVar4 = lex_set_options(param_2,0);
  lex_set_options(param_2,uVar4 | 0x10);
  pcStack_d8 = FUN_100362320;
  puStack_d0 = &UNK_1019c1640;
  puStack_c8 = &UNK_1019c14f0;
  uStack_c0 = 0;
  lStack_b8 = 0;
  uStack_b0 = 0;
  uStack_a8 = 0;
  uStack_a0 = 0;
  uStack_98 = 0;
  uStack_90 = 0;
  uStack_88 = 0;
  uStack_80 = 0;
  lStack_70 = 0;
  uStack_68 = 0;
  uStack_60 = 0;
  uStack_58 = (ulonglong)uStack_58._4_4_ << 0x20;
  plStack_50 = (longlong *)0x0;
  lStack_48 = 0;
  lStack_40 = 0;
  lStack_38 = 0;
  lStack_30 = 0;
  uStack_28 = 0;
  uStack_20 = 0;
  if (param_3 != (longlong *)0x0) {
    lStack_48 = *param_3;
    lStack_40 = param_3[1];
    lStack_38 = param_3[2];
    *param_3 = 0;
    param_3[1] = 0;
    param_3[2] = 0;
  }
  uVar6 = 0;
  uStack_78 = param_2;
  cVar3 = FUN_10035dd50(&pcStack_d8,0);
  if (cVar3 == '\0') {
    uVar5 = get_qerrno();
    uVar6 = (ulonglong)uVar5;
  }
  else {
    jvalue_t_copy(param_1,&uStack_58);
  }
  lex_set_options(param_2,uVar4);
  if (lStack_30 != 0) {
    uStack_28 = 0;
    func_0x0001003afc60();
    lStack_30 = 0;
    uStack_20 = 0;
  }
  if (lStack_48 != 0) {
    lVar9 = lStack_48;
    if (lStack_40 != 0) {
      lVar7 = 0;
      lVar8 = lStack_40;
      do {
        if (*(longlong *)(lVar7 + lVar9) != 0) {
          *(undefined8 *)(lVar7 + 8 + lVar9) = 0;
          func_0x0001003afc60();
          *(undefined8 *)(lVar7 + lVar9) = 0;
          *(undefined8 *)(lVar7 + 0x10 + lVar9) = 0;
          lVar9 = lStack_48;
        }
        lVar7 = lVar7 + 0x40;
        lVar8 = lVar8 + -1;
      } while (lVar8 != 0);
    }
    lStack_40 = 0;
    func_0x0001003afc60(lVar9);
    lStack_48 = 0;
    lStack_38 = 0;
  }
  plVar2 = plStack_50;
  switch((undefined4)uStack_58) {
  case 0:
  case 1:
  case 5:
  case 6:
  case 7:
    goto code_r0x0001003634dc;
  case 2:
    if (plStack_50 == (longlong *)0x0) goto code_r0x0001003634dc;
    if (*plStack_50 != 0) {
      plStack_50[1] = 0;
      func_0x0001003afc60();
      *plVar2 = 0;
      plVar2[2] = 0;
    }
    break;
  case 3:
    if (plStack_50 != (longlong *)0x0) {
      FUN_10005d510(plStack_50);
      func_0x0001003afc60(plVar2);
    }
    goto code_r0x0001003634dc;
  case 4:
    if (plStack_50 == (longlong *)0x0) goto code_r0x0001003634dc;
    FUN_1003612e0(plStack_50);
    break;
  default:
    if (under_debugger == '\0') {
      interr(0x523);
      pcVar1 = (code *)swi(3);
      uVar6 = (*pcVar1)();
      return uVar6;
    }
    pcVar1 = (code *)swi(3);
    uVar6 = (*pcVar1)();
    return uVar6;
  }
  func_0x0001015ef9d4(plVar2,0x18);
code_r0x0001003634dc:
  uStack_58 = 0;
  plStack_50 = (longlong *)0x0;
  if (lStack_70 != 0) {
    uStack_68 = 0;
    func_0x0001003afc60();
    lStack_70 = 0;
    uStack_60 = 0;
  }
  if (lStack_b8 != 0) {
    uStack_b0 = 0;
    func_0x0001003afc60();
  }
  return uVar6;
}

