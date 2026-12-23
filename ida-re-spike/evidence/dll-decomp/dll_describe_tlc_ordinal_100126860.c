// requested: describe_tlc_ordinal
// resolved: describe_tlc_ordinal @ 100126860


void describe_tlc_ordinal(undefined8 *param_1,longlong *param_2,undefined4 param_3)

{
  char cVar1;
  int iVar2;
  undefined8 uVar3;
  longlong lVar4;
  longlong lVar5;
  longlong alStack_28 [4];
  
                    /* 0x126860  325  describe_tlc_ordinal */
  uVar3 = FUN_100123470(*(undefined8 *)(lRam0000000101fddb40 + 0x658));
  lVar4 = FUN_1001232c0(uVar3,param_2,param_3,0);
  *(undefined1 *)(param_1 + 10) = 8;
  if ((lVar4 != 0) && (param_1 != (undefined8 *)(lVar4 + 8))) {
    lVar5 = *(longlong *)(lVar4 + 0x10) + -1;
    if (*(longlong *)(lVar4 + 0x10) == 0) {
      lVar5 = 0;
    }
    if (lVar5 == 0) {
      param_1[1] = 0;
    }
    else {
      FUN_10002b4d0(param_1,*(undefined8 *)(lVar4 + 8));
    }
  }
  if ((ulonglong)param_1[1] < 2) {
    uVar3 = (**(code **)(*param_2 + 0x50))(param_2,alStack_28,param_3);
    FUN_10004c400(param_1,uVar3);
    if (alStack_28[0] != 0) {
      alStack_28[1] = 0;
      func_0x0001003afc60();
    }
    lVar5 = param_1[1] + -1;
    if (param_1[1] == 0) {
      lVar5 = 0;
    }
    if ((lVar5 != 0) && (iVar2 = strncmp(*param_1,&UNK_101999bf8,1), iVar2 == 0)) {
      FUN_10002b4d0(param_1,&UNK_101999c00,8);
      if (lVar4 == 0) {
        return;
      }
      if (*(char *)(lVar4 + 100) == '\0') {
        return;
      }
      goto code_r0x00010012698c;
    }
  }
  if ((lVar4 == 0) || (*(char *)(lVar4 + 100) == '\0')) {
    *(undefined1 *)((longlong)param_1 + 0x51) = 1;
    return;
  }
code_r0x00010012698c:
  if (*(int *)(lVar4 + 0x60) == 0) {
    lVar5 = func_0x0001000e1ea0(0,*(undefined8 *)(lVar4 + 0x58),0);
    if (lVar5 == -1) {
      if ((*(char *)(lVar4 + 0x66) == '\0') &&
         (((*(char *)(lVar4 + 100) != '=' || (*(char *)(lVar4 + 0x65) == '\0')) ||
          (((*(byte *)(lVar4 + 0x65) & 0x3f) != 1 && ((*(byte *)(lVar4 + 0x65) & 0xf) != 0xc)))))) {
        *(undefined1 *)((longlong)param_1 + 0x51) = 1;
      }
    }
    else {
      param_1[9] = lVar5;
    }
    print_tinfo(param_1 + 3,0,0,0,0x10422,lVar4 + 0x58,0,0);
    if (0xff < *(ulonglong *)(lVar4 + 0x58)) {
      func_0x0001000e1e00(param_1 + 6,*(ulonglong *)(lVar4 + 0x58),5);
    }
    cVar1 = *(char *)(lVar4 + 100);
    if (cVar1 == '=') {
      *(undefined1 *)(param_1 + 10) = 3;
    }
    else if (cVar1 == '-') {
      *(undefined1 *)(param_1 + 10) = 1;
    }
    else if (cVar1 == '\r') {
      *(undefined1 *)(param_1 + 10) = 2;
    }
    else if (cVar1 == '\x1d') {
      *(undefined1 *)(param_1 + 10) = 4;
    }
    else {
      *(undefined1 *)(param_1 + 10) = 8;
    }
  }
  else {
    FUN_10002cc20(param_1 + 3,&UNK_101999c0c);
  }
  return;
}

