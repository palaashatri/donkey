// requested: search_path
// resolved: search_path @ 1003b6bd0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void search_path(undefined8 param_1,undefined8 param_2,char *param_3,char param_4)

{
  char cVar1;
  char *pcVar2;
  undefined1 auStack_198 [32];
  undefined8 uStack_178;
  undefined1 auStack_168 [8];
  longlong lStack_160;
  undefined8 uStack_158;
  undefined8 uStack_150;
  undefined1 auStack_148 [272];
  ulonglong uStack_38;
  
                    /* 0x3b6bd0  1590  search_path */
  uStack_38 = _DAT_101fb7140 ^ (ulonglong)auStack_198;
  if ((param_3 != (char *)0x0) && (*param_3 != '\0')) {
    cVar1 = qisabspath(param_3);
    if (cVar1 == '\0') {
      lStack_160 = 0;
      uStack_158 = 0;
      uStack_150 = 0;
      cVar1 = qgetenv(&UNK_1019bf978,&lStack_160);
      if (cVar1 != '\0') {
        pcVar2 = (char *)qstrtok(lStack_160,&UNK_101993de0,auStack_168);
        while (pcVar2 != (char *)0x0) {
          if (*pcVar2 != '\0') {
            uStack_178 = 0;
            qmakepath(param_1,param_2,pcVar2,param_3);
            cVar1 = qfileexist(param_1);
            if (cVar1 != '\0') goto code_r0x0001003b6cef;
          }
          pcVar2 = (char *)qstrtok(0,&UNK_101993de0,auStack_168);
        }
      }
      if (param_4 != '\0') {
        qgetcwd(auStack_148,0x104);
        uStack_178 = 0;
        qmakepath(param_1,param_2,auStack_148,param_3);
        qfileexist(param_1);
      }
code_r0x0001003b6cef:
      if (lStack_160 != 0) {
        uStack_158 = 0;
        qfree();
      }
    }
    else {
      qstrncpy(param_1,param_3,param_2);
    }
  }
  FUN_1015efaf0(uStack_38 ^ (ulonglong)auStack_198);
  return;
}

