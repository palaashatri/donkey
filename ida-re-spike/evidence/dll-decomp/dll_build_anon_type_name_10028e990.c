// requested: build_anon_type_name
// resolved: build_anon_type_name @ 10028e990


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void build_anon_type_name(undefined8 *param_1,longlong param_2,longlong param_3)

{
  code *pcVar1;
  undefined8 uVar2;
  longlong lVar3;
  undefined1 auStack_b8 [32];
  undefined8 uStack_98;
  undefined8 uStack_90;
  undefined8 uStack_88;
  undefined8 uStack_80;
  undefined8 uStack_78;
  undefined8 uStack_70;
  undefined8 uStack_68;
  undefined8 uStack_60;
  undefined8 uStack_58;
  undefined8 uStack_50;
  undefined8 uStack_48;
  undefined1 auStack_38 [16];
  ulonglong uStack_28;
  
                    /* 0x28e990  113  build_anon_type_name */
  uStack_28 = _DAT_101fb7140 ^ (ulonglong)auStack_b8;
  uStack_48 = 0;
  uStack_98 = 0;
  uStack_90 = 0;
  uStack_88 = 0;
  uStack_80 = 0;
  uStack_78 = 0;
  uStack_70 = 0;
  uStack_68 = 0;
  uStack_60 = 0;
  uStack_58 = 0;
  uStack_50 = 0;
  if (param_2 != 0) {
    func_0x0001003ced20(&uStack_98);
    uVar2 = func_0x0001015f0e20(param_2);
    MD5Update(&uStack_98,param_2,uVar2);
    if (param_3 != 0) {
      uVar2 = func_0x0001015f0e20(param_3);
      MD5Update(&uStack_98,param_3,uVar2);
    }
    MD5Final(auStack_38,&uStack_98);
    if ((ulonglong)param_1[2] < 0x21) {
      uVar2 = qvector_reserve(param_1,*param_1,0x21,1);
      *param_1 = uVar2;
    }
    FUN_10002b4d0(param_1,&UNK_1019b0954,1);
    lVar3 = 0;
    do {
      FUN_10002b590(param_1,&UNK_10198c24c,auStack_38[lVar3]);
      lVar3 = lVar3 + 1;
    } while (lVar3 < 0x10);
    FUN_1015efaf0(uStack_28 ^ (ulonglong)auStack_b8);
    return;
  }
  if (under_debugger == '\0') {
    interr(0x55);
    pcVar1 = (code *)swi(3);
    (*pcVar1)();
    return;
  }
  pcVar1 = (code *)swi(3);
  (*pcVar1)(*(undefined8 *)(lRam0000000101fddb40 + 0x668));
  return;
}

