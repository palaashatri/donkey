// requested: 0x140001120
// resolved: FUN_140001120 @ 140001120


void FUN_140001120(undefined8 param_1)

{
  code *pcVar1;
  uint uVar2;
  ulonglong uVar3;
  undefined8 uVar4;
  ulonglong uVar5;
  ushort auStackX_8 [16];
  undefined8 in_stack_ffffffffffffffe8;
  undefined4 uVar6;
  
  uVar6 = (undefined4)((ulonglong)in_stack_ffffffffffffffe8 >> 0x20);
  func_0x000140001908(&UNK_14000324c,1);
  uRam00000001400050e0 = param_1;
  func_0x000140001944(param_1,8,0);
  func_0x000140001932(uRam00000001400050e0,auStackX_8,2);
  func_0x000140001944(uRam00000001400050e0,(ulonglong)auStackX_8[0] << 4,0);
  func_0x000140001932(uRam00000001400050e0,0x1400050c0,0x18);
  func_0x0001400018d8(0xc,0);
  uVar2 = func_0x0001400018d2(3);
  func_0x0001400018d8(3,uVar2 | 2);
  iRam00000001400050d8 = 0x100000;
  func_0x0001400018d8(0xf,iRam00000001400050d4 + 0x100000);
  func_0x0001400018d8(0xe,1);
  iRam00000001400050dc = iRam00000001400050cc + iRam00000001400050d8;
  uVar3 = func_0x00014000193e(uRam00000001400050e0);
  uVar5 = (ulonglong)uRam00000001400050c4;
  if (uVar5 <= uVar3) {
    if ((ulonglong)(uint)(iRam00000001400050dc - iRam00000001400050d8) <= uVar3 - uVar5) {
      func_0x000140001914(uRam00000001400050e0,uVar5,iRam00000001400050d8,iRam00000001400050dc,
                          CONCAT44(uVar6,1));
      FUN_140001450(1,iRam00000001400050d8,iRam00000001400050dc,&UNK_140003570,&UNK_140003568);
      FUN_140001450(2,iRam00000001400050dc,iRam00000001400050d8 + iRam00000001400050d0,
                    &UNK_14000357c,&UNK_140003578);
      func_0x000140001920(1);
      FUN_1400015d0();
      func_0x00014000191a();
      FUN_140001340(&UNK_140003358,iRam00000001400050d0);
      FUN_140001340(&UNK_140003380);
      FUN_140001340(&UNK_140003400);
      FUN_140001340(&UNK_140003480);
      FUN_140001340(&UNK_140003510);
      uVar4 = func_0x0001400018d2(0xf);
      func_0x000140001902(uVar4,&UNK_140003528,1);
      return;
    }
  }
  FUN_140001560(&UNK_140003558);
  pcVar1 = (code *)swi(3);
  (*pcVar1)();
  return;
}

