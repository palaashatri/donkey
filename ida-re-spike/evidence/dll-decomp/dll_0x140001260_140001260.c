// requested: 0x140001260
// resolved: FUN_140001260 @ 140001260


undefined8 FUN_140001260(longlong param_1,longlong param_2,longlong param_3)

{
  char cVar1;
  ulonglong uVar2;
  longlong lVar3;
  ulonglong uVar4;
  undefined8 uStackX_8;
  undefined2 auStack_58 [2];
  undefined4 uStack_54;
  undefined8 uStack_50;
  undefined8 uStack_48;
  ulonglong uStack_40;
  undefined8 uStack_38;
  
  func_0x000140009e23(&uStackX_8,&UNK_14000d038,0,0);
  uRam0000000140010030 = uStackX_8;
  if ((param_1 == -1) && (param_3 == 0)) {
    func_0x000140009e3b(uStackX_8,0,param_2,0xffffffffffffffff,0x41);
    uVar4 = 0xffffffffffffffff;
    lVar3 = param_2;
    param_2 = 0;
  }
  else {
    uVar4 = param_2 + param_3;
    lVar3 = param_2 - param_1;
    func_0x000140009e3b(uStackX_8,param_1,param_2,param_3,0x41);
    if (param_2 != 0) {
      uVar2 = func_0x000140009ee9(param_2 + -1);
      goto joined_r0x0001400012f4;
    }
  }
  uVar2 = func_0x000140009ee3();
joined_r0x0001400012f4:
  for (; uVar2 < uVar4; uVar2 = func_0x000140009ee9(uVar2)) {
    auStack_58[0] = 0;
    uStack_54 = 0;
    uStack_50 = 0;
    uStack_48 = 0xffffffffffffffff;
    uStack_40 = 0;
    uStack_38 = 0;
    cVar1 = func_0x000140009ed7(auStack_58,uVar2);
    if (cVar1 != '\0') {
      uStack_40 = (ulonglong)(uint)((int)uStack_40 + (int)lVar3);
      func_0x000140009edd(uVar2,auStack_58);
      func_0x000140009e83(uVar2,lVar3);
    }
  }
  if (param_2 == 0) {
    uVar2 = func_0x000140009e2f(uRam0000000140010030,0x41);
  }
  else {
    uVar2 = func_0x000140009e35(uRam0000000140010030,param_2 + -1,0x41);
  }
  for (; uVar2 < uVar4; uVar2 = func_0x000140009e35(uRam0000000140010030,uVar2,0x41)) {
    func_0x000140009e83(uVar2,lVar3);
  }
  return 1;
}

