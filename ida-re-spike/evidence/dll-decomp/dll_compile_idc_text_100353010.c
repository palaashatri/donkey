// requested: compile_idc_text
// resolved: compile_idc_text @ 100353010


undefined1 compile_idc_text(undefined8 param_1,undefined8 param_2,undefined8 param_3,byte param_4)

{
  undefined8 uVar1;
  undefined1 uVar2;
  longlong lVar3;
  undefined8 uVar4;
  
                    /* 0x353010  200  compile_idc_text */
  uVar1 = uRam0000000101fe5a88;
  uVar4 = uRam0000000101fe5a88;
  qmutex_lock(uRam0000000101fe5a88);
  lVar3 = FUN_10034a670();
  lex_init_string(*(undefined8 *)(lVar3 + 0x20),param_1,*(undefined8 *)(lVar3 + 0x18));
  uVar2 = FUN_100350ca0(lVar3,param_3,param_2,param_4 ^ 1,uVar4);
  qmutex_unlock(uVar1);
  return uVar2;
}

