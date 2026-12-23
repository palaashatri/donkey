// requested: getn_selector
// resolved: getn_selector @ 1000845c0


ulonglong getn_selector(ulonglong *param_1,ulonglong *param_2,int param_3)

{
  ulonglong uVar1;
  ulonglong *puVar2;
  
                    /* 0x845c0  855  getn_selector */
  uVar1 = **(ulonglong **)(lRam0000000101fddb40 + 0x668);
  if (*(ulonglong *)(*(longlong *)(uVar1 + 0x6c0) + 0x20) <= (ulonglong)(longlong)param_3) {
    return uVar1 & 0xffffffffffffff00;
  }
  puVar2 = (ulonglong *)
           ((longlong)param_3 * 0x10 + *(longlong *)(*(longlong *)(uVar1 + 0x6c0) + 0x18));
  if (param_1 != (ulonglong *)0x0) {
    uVar1 = *puVar2;
    *param_1 = uVar1;
  }
  if (param_2 != (ulonglong *)0x0) {
    uVar1 = puVar2[1];
    *param_2 = uVar1;
  }
  return CONCAT71((int7)(uVar1 >> 8),1);
}

