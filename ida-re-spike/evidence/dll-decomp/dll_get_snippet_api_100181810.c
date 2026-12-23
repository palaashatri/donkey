// requested: get_snippet_api
// resolved: get_snippet_api @ 100181810


longlong get_snippet_api(void)

{
  char cVar1;
  
                    /* 0x181810  783  get_snippet_api */
  cVar1 = func_0x00010009ef90();
  if (cVar1 == '\0') {
    return 0;
  }
  return *(longlong *)(lRam0000000101fddb40 + 0x6d8) + 0x70;
}

