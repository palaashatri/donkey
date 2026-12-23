// requested: add_hidden_range
// resolved: add_hidden_range @ 10007b460


undefined8
add_hidden_range(undefined8 param_1,undefined8 param_2,char *param_3,char *param_4,char *param_5,
                undefined4 param_6)

{
  longlong lVar1;
  char cVar2;
  undefined8 uStack_38;
  undefined8 uStack_30;
  undefined8 uStack_28;
  undefined8 uStack_20;
  undefined8 uStack_18;
  undefined1 uStack_10;
  undefined4 uStack_c;
  
                    /* 0x7b460  16  add_hidden_range */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  *(undefined8 *)(lVar1 + 0x510) = 0;
  *(undefined8 *)(lVar1 + 0x518) = 0xffffffffffffffff;
  *(undefined8 *)(lVar1 + 0x528) = 0xffffffffffffffff;
  *(undefined8 *)(lVar1 + 0x520) = 0xffffffffffffffff;
  if ((param_3 != (char *)0x0) && (*param_3 == '\0')) {
    param_3 = (char *)0x0;
  }
  if ((param_4 != (char *)0x0) && (*param_4 == '\0')) {
    param_4 = (char *)0x0;
  }
  if ((param_5 != (char *)0x0) && (*param_5 == '\0')) {
    param_5 = (char *)0x0;
  }
  uStack_38 = param_1;
  uStack_30 = param_2;
  uStack_28 = qstrdup(param_3);
  uStack_20 = qstrdup(param_4);
  uStack_18 = qstrdup(param_5);
  uStack_c = param_6;
  uStack_10 = 0;
  cVar2 = FUN_10013a660(lVar1 + 0x498,&uStack_38);
  if (cVar2 == '\0') {
    func_0x0001003afc60(uStack_28);
    func_0x0001003afc60(uStack_20);
    func_0x0001003afc60(uStack_18);
    return 0;
  }
  return 1;
}

