// requested: get_strlist_api
// resolved: get_strlist_api @ 1002e7710


longlong get_strlist_api(void)

{
  char cVar1;
  
                    /* 0x2e7710  800  get_strlist_api */
  cVar1 = func_0x00010009ef90();
  if (cVar1 == '\0') {
    return 0;
  }
  return *(longlong *)(lRam0000000101fddb40 + 0x6e8) + 0x48;
}

