// requested: interr
// resolved: interr @ 1003af370


void interr(undefined4 param_1)

{
  code *pcVar1;
  char cVar2;
  undefined1 auStack_28 [32];
  
                    /* 0x3af370  966  interr */
  cVar2 = func_0x0001003b3c70();
  if (cVar2 == '\0') {
    FUN_10004a6a0(&UNK_1019c6ab0,param_1);
    pcVar1 = (code *)swi(3);
    (*pcVar1)();
    return;
  }
  func_0x0001003aeb20(auStack_28);
  func_0x0001015f0dba(auStack_28,&UNK_101f561b8);
  pcVar1 = (code *)swi(3);
  (*pcVar1)();
  return;
}

