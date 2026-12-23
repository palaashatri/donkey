// requested: 0x140001fe0
// resolved: FUN_140001fe0 @ 140001fe0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_140001fe0(longlong param_1,longlong param_2,longlong param_3,undefined8 param_4)

{
  int iVar1;
  longlong lVar2;
  ulonglong uVar3;
  undefined1 auStack_178 [32];
  undefined4 uStack_158;
  undefined8 uStack_150;
  undefined8 uStack_148;
  ulonglong auStack_138 [2];
  undefined1 auStack_128 [256];
  ulonglong uStack_28;
  
  uStack_28 = _DAT_14002e080 ^ (ulonglong)auStack_178;
  iVar1 = func_0x0001400225ea(param_4,&UNK_1400236d0);
  if (iVar1 != 0) {
    if ((param_1 == -1) && (param_3 == 0)) {
      func_0x000140021079(0x14002e030,&UNK_140025dd8,0,1);
      lVar2 = func_0x000140021085(uRam000000014002e030,auStack_128,0xf8);
      if (0 < lVar2) {
        lVar2 = func_0x0001400211f3();
        lRam000000014002e1e8 = func_0x000140021091(uRam000000014002e030,0xfffffffffffffffe,0x41);
        uStack_148 = 0xffffffffffffffff;
        uStack_150 = 0;
        uStack_158 = 1;
        uVar3 = lRam000000014002e1e8 + param_2 & *(ulonglong *)(lVar2 + 0x10);
        FUN_1400072f0(auStack_128,lVar2,uVar3,param_2);
        uStack_158 = 0x41;
        auStack_138[0] = uVar3;
        func_0x0001400210a3(uRam000000014002e030,0xfffffffffffffffe,auStack_138,8);
      }
    }
    else {
      func_0x000140021277(param_1,param_2,param_3);
    }
  }
  FUN_140021710(uStack_28 ^ (ulonglong)auStack_178);
  return;
}

