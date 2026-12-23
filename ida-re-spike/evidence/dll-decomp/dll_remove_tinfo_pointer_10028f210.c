// requested: remove_tinfo_pointer
// resolved: remove_tinfo_pointer @ 10028f210


undefined8 remove_tinfo_pointer(undefined8 *param_1,undefined8 *param_2,longlong param_3)

{
  longlong lVar1;
  char *pcVar2;
  byte bVar3;
  char cVar4;
  undefined8 uStackX_20;
  
                    /* 0x28f210  1563  remove_tinfo_pointer */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  bVar3 = get_tinfo_property(*param_1,2);
  if ((bVar3 & 0xf) != 10) {
    return 0;
  }
  if (param_3 == 0) {
    param_3 = *(longlong *)(lVar1 + 8);
  }
  cVar4 = FUN_10028bc60(param_3,param_1);
  if (cVar4 == '\0') {
    uStackX_20 = 0;
    uStackX_20 = get_tinfo_property(*param_1,9);
    copy_tinfo_t(param_1,&uStackX_20);
    clear_tinfo_t(&uStackX_20);
  }
  if ((((param_2 != (undefined8 *)0x0) && (pcVar2 = (char *)*param_2, pcVar2 != (char *)0x0)) &&
      (*pcVar2 == 'l')) && (pcVar2[1] == 'p')) {
    *param_2 = pcVar2 + 2;
  }
  return 1;
}

