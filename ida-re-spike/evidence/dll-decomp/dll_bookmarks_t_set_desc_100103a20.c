// requested: bookmarks_t_set_desc
// resolved: bookmarks_t_set_desc @ 100103a20


undefined8
bookmarks_t_set_desc(longlong *param_1,undefined8 param_2,uint param_3,undefined8 param_4)

{
  code *pcVar1;
  uint uVar2;
  ulonglong uVar3;
  undefined8 uVar4;
  undefined *puVar5;
  ulonglong in_stack_ffffffffffffffb8;
  undefined8 uStack_38;
  undefined8 uStack_30;
  undefined8 uStack_28;
  undefined8 uStack_20;
  undefined8 uStack_18;
  byte bStack_c;
  
                    /* 0x103a20  107  bookmarks_t_set_desc */
  FUN_1000fa460(&uStack_30,uRam0000000101fddb40,param_2,param_4,
                in_stack_ffffffffffffffb8 & 0xffffffffffffff00);
  if ((bStack_c & 1) != 0) {
    uStack_38 = uStack_18;
    uVar2 = func_0x000100363820(&uStack_38,uStack_30,1,0x41);
    if (param_3 < uVar2) {
      puVar5 = &UNK_10198c24b;
      if (param_1[1] != 0) {
        puVar5 = (undefined *)*param_1;
      }
      uStack_38 = uStack_18;
      uVar3 = func_0x000100363820(&uStack_38,uStack_30,1,0x41);
      if (uVar3 <= param_3) {
        if (under_debugger == '\0') {
          interr(0x51f);
          pcVar1 = (code *)swi(3);
          uVar4 = (*pcVar1)();
          return uVar4;
        }
        pcVar1 = (code *)swi(3);
        uVar4 = (*pcVar1)();
        return uVar4;
      }
      func_0x0001003639d0(&uStack_18,uStack_30,(ulonglong)param_3,puVar5,0,0x52);
      func_0x0001003afc60(uStack_28);
      uStack_20 = 0;
      if (*param_1 != 0) {
        param_1[1] = 0;
        func_0x0001003afc60();
        *param_1 = 0;
        param_1[2] = 0;
      }
      return 1;
    }
  }
  func_0x0001003afc60(uStack_28);
  uStack_20 = 0;
  if (*param_1 != 0) {
    param_1[1] = 0;
    func_0x0001003afc60();
    *param_1 = 0;
    param_1[2] = 0;
  }
  return 0;
}

