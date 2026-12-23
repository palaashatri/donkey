// requested: 0x130005140
// resolved: FUN_130005140 @ 130005140


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_130005140(undefined8 param_1)

{
  longlong lVar1;
  longlong unaff_GS_OFFSET;
  longlong lStack_58;
  longlong lStack_50;
  undefined8 uStack_48;
  undefined8 uStack_40;
  longlong lStack_38;
  longlong lStack_30;
  longlong lStack_28;
  undefined4 uStack_20;
  undefined4 uStack_1c;
  undefined4 uStack_18;
  
  lStack_58 = 0;
  lStack_50 = 0;
  uStack_48 = 0;
  lStack_58 = func_0x000130005366(&lStack_58,0,0x13,1);
  lStack_50 = 0x13;
  func_0x00013000658c(lStack_58,&UNK_130008a50,0x12);
  lVar1 = lStack_50;
  *(undefined1 *)(lStack_58 + 0x12) = 0;
  lStack_38 = 0;
  lStack_30 = 0;
  lStack_28 = 0;
  uStack_40 = param_1;
  if (lStack_50 != 0) {
    lStack_38 = func_0x0001300053c6(lStack_50);
    lStack_28 = lVar1;
    func_0x000130006598(lStack_38,lStack_58,lVar1);
    lStack_30 = lVar1;
  }
  uStack_20 = 0xffffffff;
  uStack_1c = 2;
  uStack_18 = 3;
  if (lStack_58 != 0) {
    lStack_50 = 0;
    func_0x000130005360();
    lStack_58 = 0;
    uStack_48 = 0;
  }
  if (*(int *)(*(longlong *)(*(longlong *)(unaff_GS_OFFSET + 0x58) + (ulonglong)__tls_index * 8) + 4
              ) < iRam000000013000b1f4) {
    FUN_130005710(0x13000b1f4);
    if (iRam000000013000b1f4 == -1) {
      FUN_130005ae4(&UNK_1300067a0);
      FUN_1300056a4(0x13000b1f4);
    }
  }
  func_0x000130005528(&uStack_40,uRam000000013000b180,0x13000b0c0,0x13000b090,2);
  if (lStack_38 != 0) {
    lStack_30 = 0;
    func_0x000130005360();
  }
  return;
}

