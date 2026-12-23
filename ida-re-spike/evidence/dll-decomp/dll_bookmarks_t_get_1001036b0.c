// requested: bookmarks_t_get
// resolved: bookmarks_t_get @ 1001036b0


ulonglong bookmarks_t_get(longlong param_1,undefined8 param_2,int *param_3,undefined8 param_4)

{
  char cVar1;
  ulonglong uVar2;
  undefined1 auStack_38 [8];
  undefined8 uStack_30;
  byte bStack_14;
  
                    /* 0x1036b0  102  bookmarks_t_get */
  if (((param_1 == 0) || (*(longlong *)(param_1 + 0x28) == 0)) || (param_3 == (int *)0x0)) {
    return uRam0000000101fddb40 & 0xffffffffffffff00;
  }
  FUN_1000fa460(auStack_38,**(undefined8 **)(uRam0000000101fddb40 + 0x668),param_1,param_4,0);
  if (((bStack_14 & 1) != 0) || (*param_3 == -1)) {
    cVar1 = FUN_1000fdb00(auStack_38,param_1,param_2,param_3);
    if (cVar1 != '\0') {
      uVar2 = 1;
      goto code_r0x000100103726;
    }
  }
  uVar2 = 0;
code_r0x000100103726:
  func_0x0001003afc60(uStack_30);
  return uVar2;
}

