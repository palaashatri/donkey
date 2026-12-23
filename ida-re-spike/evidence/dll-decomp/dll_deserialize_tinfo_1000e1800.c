// requested: deserialize_tinfo
// resolved: deserialize_tinfo @ 1000e1800


undefined1
deserialize_tinfo(undefined8 *param_1,undefined8 param_2,undefined8 param_3,undefined8 param_4,
                 undefined8 param_5,undefined8 param_6)

{
  longlong lVar1;
  code *pcVar2;
  longlong lVar3;
  char cVar4;
  undefined1 uVar5;
  
                    /* 0xe1800  328  deserialize_tinfo */
  lVar3 = lRam0000000101fddb40;
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x700);
  if (*(char *)(lVar1 + 0x45) != '\0') {
    if (under_debugger == '\0') {
      interr(0xbc4);
      pcVar2 = (code *)swi(3);
      uVar5 = (*pcVar2)();
      return uVar5;
    }
    pcVar2 = (code *)swi(3);
    uVar5 = (*pcVar2)();
    return uVar5;
  }
  *(undefined1 *)(lVar1 + 0x45) = 1;
  cVar4 = FUN_1000cf4a0(*(undefined8 *)(lVar3 + 0x668),param_1,param_2,param_3,param_4,param_5,
                        param_6);
  *(undefined1 *)(lVar1 + 0x45) = 0;
  if (cVar4 == '\0') {
    return 0;
  }
  FUN_1000df720(*(undefined8 *)(lVar3 + 0x700),*param_1);
  return 1;
}

