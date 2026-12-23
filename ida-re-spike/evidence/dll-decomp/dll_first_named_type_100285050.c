// requested: first_named_type
// resolved: first_named_type @ 100285050


longlong first_named_type(longlong param_1,uint param_2)

{
  longlong lVar1;
  longlong lVar2;
  
                    /* 0x285050  474  first_named_type */
  if (param_1 == 0) {
    param_1 = *(longlong *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 8);
  }
  lVar2 = *(longlong *)(param_1 + 0x38 + (ulonglong)(param_2 & 1) * 8);
  if (*(int *)(lVar2 + 0xc) == 0) {
    return 0;
  }
  lVar1 = FUN_100283810(lVar2,*(undefined8 *)(lVar2 + 0x20));
  lVar2 = lVar1 + 4;
  if (lVar1 == 0) {
    lVar2 = 0;
  }
  return lVar2;
}

