// requested: rename_entry
// resolved: rename_entry @ 10024d8d0


ulonglong rename_entry(undefined8 param_1,longlong param_2,undefined4 param_3)

{
  undefined8 *puVar1;
  byte bVar2;
  longlong lVar3;
  ulonglong uVar4;
  undefined8 uVar5;
  undefined8 uStack_68;
  undefined8 uStack_60;
  undefined1 auStack_58 [16];
  longlong alStack_48 [6];
  
                    /* 0x24d8d0  1565  rename_entry */
  puVar1 = *(undefined8 **)(uRam0000000101fddb40 + 0x668);
  uVar4 = uRam0000000101fddb40;
  if (param_2 != 0) {
    lVar3 = func_0x000100363820(puVar1 + 0xf8,*puVar1,param_1,0x41);
    uVar4 = FUN_100074370(puVar1,lVar3 + -1);
    if (uVar4 != 0xffffffffffffffff) {
      show_auto(uVar4,0);
      alStack_48[3] = 0;
      alStack_48[4] = 0;
      alStack_48[5] = 0;
      lVar3 = get_ea_name(alStack_48 + 3,uVar4,0,0);
      if (0 < lVar3) {
        append_cmt(uVar4,alStack_48[3],0);
      }
      alStack_48[0] = 0;
      alStack_48[1] = 0;
      alStack_48[2] = 0;
      uVar5 = FUN_10024d630(alStack_48,param_2,param_3);
      func_0x0001003639d0(puVar1 + 0xf8,*puVar1,param_1,uVar5,0,0x53);
      uStack_68 = 1;
      uStack_60 = 0;
      FUN_1003aea00(auStack_58,&uStack_68,0);
      mark_builtin_widgets(&uStack_68,1);
      bVar2 = FUN_100094aa0(puVar1,uVar4,uVar5,0x1802);
      if (alStack_48[0] != 0) {
        alStack_48[1] = 0;
        qfree();
        alStack_48[0] = 0;
        alStack_48[2] = 0;
      }
      if (alStack_48[3] != 0) {
        alStack_48[4] = 0;
        qfree();
      }
      return (ulonglong)bVar2;
    }
  }
  return uVar4 & 0xffffffffffffff00;
}

