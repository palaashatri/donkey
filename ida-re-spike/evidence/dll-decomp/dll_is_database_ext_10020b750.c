// requested: is_database_ext
// resolved: is_database_ext @ 10020b750


uint is_database_ext(longlong param_1)

{
  undefined8 uVar1;
  uint in_EAX;
  int iVar2;
  
                    /* 0x20b750  988  is_database_ext */
  if (param_1 == 0) {
code_r0x00010020b7c8:
    return in_EAX & 0xffffff00;
  }
  iVar2 = _stricmp(param_1,&UNK_1019ab71c);
  if (iVar2 != 0) {
    iVar2 = _stricmp(param_1,&UNK_101990358);
    if (iVar2 != 0) {
      iVar2 = _stricmp(param_1,&UNK_10199035c);
      if (iVar2 != 0) {
        uVar1 = FUN_1003117e0(0);
        iVar2 = _stricmp(param_1,uVar1);
        if (iVar2 != 0) {
          uVar1 = FUN_1003117e0(1);
          in_EAX = _stricmp(param_1,uVar1);
          if (in_EAX != 0) goto code_r0x00010020b7c8;
        }
      }
    }
  }
  return 1;
}

