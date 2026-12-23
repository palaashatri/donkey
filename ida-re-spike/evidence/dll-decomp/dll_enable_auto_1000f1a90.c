// requested: enable_auto
// resolved: enable_auto @ 1000f1a90


ulonglong enable_auto(undefined1 param_1)

{
  char cVar1;
  longlong lVar2;
  ulonglong uVar3;
  
                    /* 0xf1a90  397  enable_auto */
  uVar3 = func_0x00010009ef90();
  if ((char)uVar3 != '\0') {
    lVar2 = *(longlong *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x5e0);
    cVar1 = *(char *)(lVar2 + 0x5d);
    uVar3 = 0;
    *(undefined1 *)(lVar2 + 0x5d) = param_1;
    if (cVar1 != '\0') {
      return 1;
    }
  }
  return uVar3 & 0xffffffffffffff00;
}

