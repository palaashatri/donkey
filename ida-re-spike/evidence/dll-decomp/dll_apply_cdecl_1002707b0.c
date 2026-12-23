// requested: apply_cdecl
// resolved: apply_cdecl @ 1002707b0


undefined8 apply_cdecl(longlong param_1,undefined8 param_2,undefined8 param_3,uint param_4)

{
  longlong lVar1;
  char cVar2;
  undefined8 uStackX_8;
  
                    /* 0x2707b0  54  apply_cdecl */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  if (param_1 == 0) {
    param_1 = *(longlong *)(lVar1 + 8);
  }
  uStackX_8 = 0;
  cVar2 = FUN_10026ccd0(lVar1,&uStackX_8,0,0,param_1,param_3,0x10c);
  if (cVar2 == '\0') {
    clear_tinfo_t(&uStackX_8);
    return 0;
  }
  cVar2 = FUN_100263ed0(lVar1,param_2,&uStackX_8,param_4 | 1);
  if (cVar2 == '\0') {
    clear_tinfo_t(&uStackX_8);
    return 0;
  }
  clear_tinfo_t(&uStackX_8);
  return 1;
}

