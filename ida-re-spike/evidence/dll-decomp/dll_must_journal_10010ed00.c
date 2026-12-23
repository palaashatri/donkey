// requested: must_journal
// resolved: must_journal @ 10010ed00


undefined8 must_journal(void)

{
  char cVar1;
  
                    /* 0x10ed00  1135  must_journal */
  cVar1 = func_0x00010009ef90();
  if ((cVar1 == '\0') || (*(char *)(*(longlong *)(lRam0000000101fddb40 + 0x718) + 0x78) == '\0')) {
    return 0;
  }
  return 1;
}

