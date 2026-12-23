// requested: set_segment_translations
// resolved: set_segment_translations @ 10020f000


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void set_segment_translations(longlong param_1,ulonglong *param_2)

{
  ulonglong uVar1;
  ulonglong *puVar2;
  ulonglong uVar3;
  longlong lVar4;
  undefined8 uVar5;
  ulonglong uVar6;
  undefined1 auStack_268 [32];
  undefined4 uStack_248;
  ulonglong auStack_238 [66];
  ulonglong uStack_28;
  
                    /* 0x20f000  1683  set_segment_translations */
  lVar4 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  uStack_28 = _DAT_101fb7140 ^ (ulonglong)auStack_268;
  if (param_1 == -1) goto code_r0x00010020e8bc;
  uVar1 = param_2[1];
  if (uVar1 == 0) {
    uVar5 = ea2node(param_1);
    func_0x000100364590(uVar5,0x11,0x53);
    *(undefined4 *)(lVar4 + 0x530) = 0xffffffff;
    goto code_r0x00010020e8bc;
  }
  if (0x3f < uVar1) goto code_r0x00010020e8bc;
  uVar6 = 0;
  auStack_238[0] = uVar1;
  if (uVar1 != 0) {
    if (1 < uVar1) {
      puVar2 = (ulonglong *)*param_2;
      if ((puVar2 + (uVar1 - 1) < auStack_238 + 1) || (auStack_238 + uVar1 < puVar2)) {
        func_0x0001015f0de4(auStack_238 + 1,puVar2,uVar1 * 8);
        goto code_r0x00010020e881;
      }
    }
    uVar3 = *param_2;
    do {
      auStack_238[uVar6 + 1] = *(ulonglong *)(uVar3 + uVar6 * 8);
      uVar6 = uVar6 + 1;
    } while (uVar6 < uVar1);
  }
code_r0x00010020e881:
  uVar5 = ea2node(param_1);
  uStack_248 = 0x53;
  netnode_supset(uVar5,0x11,auStack_238,(longlong)((int)uVar1 * 8 + 8));
  *(undefined4 *)(lVar4 + 0x530) = 1;
code_r0x00010020e8bc:
  FUN_1015efaf0(uStack_28 ^ (ulonglong)auStack_268);
  return;
}

