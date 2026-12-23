// requested: 0x130007080
// resolved: FUN_130007080 @ 130007080


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_130007080(undefined8 param_1)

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
  lStack_58 = func_0x000130007314(&lStack_58,0,0x13,1);
  lStack_50 = 0x13;
  func_0x000130008432(lStack_58,&UNK_13000ddc8,0x12);
  lVar1 = lStack_50;
  *(undefined1 *)(lStack_58 + 0x12) = 0;
  lStack_38 = 0;
  lStack_30 = 0;
  lStack_28 = 0;
  uStack_40 = param_1;
  if (lStack_50 != 0) {
    lStack_38 = func_0x00013000730e(lStack_50);
    lStack_28 = lVar1;
    func_0x000130008438(lStack_38,lStack_58,lVar1);
    lStack_30 = lVar1;
  }
  uStack_20 = 0xffffffff;
  uStack_1c = 2;
  uStack_18 = 3;
  if (lStack_58 != 0) {
    lStack_50 = 0;
    func_0x00013000729c();
    lStack_58 = 0;
    uStack_48 = 0;
  }
  if (*(int *)(*(longlong *)(*(longlong *)(unaff_GS_OFFSET + 0x58) + (ulonglong)__tls_index * 8) + 4
              ) < iRam0000000130010164) {
    FUN_1300075b0(0x130010164);
    if (iRam0000000130010164 == -1) {
      FUN_130007984(&UNK_130008620);
      FUN_130007544(0x130010164);
    }
  }
  func_0x0001300073c8(&uStack_40,uRam0000000130010140,0x130010090,0,0);
  if (lStack_38 != 0) {
    lStack_30 = 0;
    func_0x00013000729c();
  }
  return;
}

