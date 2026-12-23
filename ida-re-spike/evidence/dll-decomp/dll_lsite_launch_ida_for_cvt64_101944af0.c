// requested: lsite_launch_ida_for_cvt64
// resolved: lsite_launch_ida_for_cvt64 @ 101944af0


undefined8
lsite_launch_ida_for_cvt64
          (undefined8 param_1,undefined8 param_2,undefined8 param_3,undefined8 param_4)

{
  ulonglong uVar1;
  char cVar2;
  int iVar3;
  longlong lVar4;
  longlong lVar5;
  undefined *puVar6;
  undefined *puVar7;
  int aiStack_68 [2];
  undefined *puStack_60;
  ulonglong uStack_58;
  ulonglong uStack_50;
  undefined *puStack_48;
  longlong lStack_40;
  undefined8 uStack_38;
  undefined8 uStack_30;
  undefined8 uStack_28;
  undefined1 uStack_20;
  
  lVar4 = get_file_ext(param_3);
  if ((lVar4 == 0) || (iVar3 = _stricmp(lVar4,&UNK_101990358), iVar3 != 0)) {
    set_error_string(0,param_3);
    return 0x36;
  }
  cVar2 = qfileexist(param_2);
  if (cVar2 != '\0') {
    set_error_string(0,param_2);
    return 2;
  }
  uStack_28 = 0;
  uStack_20 = 0;
  puStack_48 = (undefined *)0x0;
  lStack_40 = 0;
  uStack_38 = 0;
  uStack_30 = param_3;
  cVar2 = FUN_10194d240(&puStack_48,param_3,&UNK_101e28d84);
  if (cVar2 == '\0') {
    set_error_string(0,&UNK_101e28d58);
    if (puStack_48 != (undefined *)0x0) {
      lStack_40 = 0;
      func_0x0001003afc60();
    }
    return 0x21;
  }
  puVar7 = &UNK_10198c24b;
  puVar6 = &UNK_10198c24b;
  if (lStack_40 != 0) {
    puVar6 = puStack_48;
  }
  lVar4 = FUN_101941ec0(puVar6,1,&UNK_101e28ee0,param_4,&uStack_30,0,0);
  if (puStack_48 != (undefined *)0x0) {
    lStack_40 = 0;
    func_0x0001003afc60();
    puStack_48 = (undefined *)0x0;
    uStack_38 = 0;
  }
  if (lVar4 == 0) {
    return 0x21;
  }
  check_process_exit(lVar4,aiStack_68,0xffffffff);
  if ((aiStack_68[0] == 0) && (cVar2 = qfileexist(param_2), cVar2 != '\0')) {
    return 0;
  }
  puStack_60 = (undefined *)0x0;
  uStack_58 = 0;
  uStack_50 = 0;
  if (aiStack_68[0] == -1) {
    lVar4 = qstrerror(0xffffffff);
    if ((lVar4 == 0) || (lVar5 = func_0x0001015f0e20(lVar4), lVar5 == 0)) {
      uStack_58 = 0;
      goto code_r0x00010193ffc2;
    }
    uVar1 = lVar5 + 1;
    if (uStack_50 < uVar1) {
      puStack_60 = (undefined *)qvector_reserve(&puStack_60,puStack_60,uVar1,1);
    }
    uStack_58 = uVar1;
    func_0x0001015f0dc6(puStack_60,lVar4,lVar5);
    puStack_60[lVar5] = 0;
  }
  else if (aiStack_68[0] == 0) {
    FUN_10002cc20(&puStack_60,&UNK_101e28f18,param_3,param_2);
  }
  else {
    FUN_10002cc20(&puStack_60,&UNK_101e28ef0,param_3);
  }
  if (uStack_58 != 0) {
    puVar7 = puStack_60;
  }
code_r0x00010193ffc2:
  set_error_string(0,puVar7);
  if (puStack_60 != (undefined *)0x0) {
    uStack_58 = 0;
    func_0x0001003afc60();
  }
  return 0x21;
}

