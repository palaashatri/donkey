// requested: get_segm_class
// resolved: get_segm_class @ 100084490


longlong get_segm_class(undefined8 *param_1,longlong param_2)

{
  ulonglong uVar1;
  code *pcVar2;
  longlong lVar3;
  undefined8 *puVar4;
  
                    /* 0x84490  770  get_segm_class */
  if ((param_1 == (undefined8 *)0x0) || (param_2 == 0)) {
    return -1;
  }
  uVar1 = *(ulonglong *)(param_2 + 0x18);
  if ((uVar1 == 0) ||
     (lVar3 = *(longlong *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x6c0),
     *(ulonglong *)(lVar3 + 0x78) <= uVar1)) {
    return 0;
  }
  puVar4 = (undefined8 *)((longlong)(int)uVar1 * 0x38 + *(longlong *)(lVar3 + 0x70));
  if ((*(char *)((longlong)puVar4 + 0x34) != '\0') || ((ulonglong)puVar4[1] < 2)) {
    if (under_debugger == '\0') {
      interr(0x4ed);
      pcVar2 = (code *)swi(3);
      lVar3 = (*pcVar2)();
      return lVar3;
    }
    pcVar2 = (code *)swi(3);
    lVar3 = (*pcVar2)();
    return lVar3;
  }
  if (param_1 != puVar4) {
    if (puVar4[1] != 1) {
      FUN_10002b4d0(param_1,*puVar4);
      lVar3 = param_1[1] + -1;
      if (param_1[1] == 0) {
        lVar3 = 0;
      }
      return lVar3;
    }
    param_1[1] = 0;
  }
  lVar3 = param_1[1] + -1;
  if (param_1[1] == 0) {
    lVar3 = 0;
  }
  return lVar3;
}

