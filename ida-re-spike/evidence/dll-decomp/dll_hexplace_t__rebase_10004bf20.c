// requested: hexplace_t__rebase
// resolved: hexplace_t__rebase @ 10004bf20


undefined8 hexplace_t__rebase(longlong param_1,undefined8 *param_2)

{
  ulonglong uVar1;
  ulonglong uVar2;
  undefined8 uVar3;
  ulonglong *puVar4;
  ulonglong uVar5;
  
                    /* 0x4bf20  888  hexplace_t__rebase */
  uVar5 = 0;
  uVar1 = *(ulonglong *)(param_1 + 0x10);
  if (param_2[1] != 0) {
    puVar4 = (ulonglong *)*param_2;
    do {
      uVar2 = *puVar4;
      if ((uVar2 <= uVar1) && (uVar1 < puVar4[2] + uVar2)) {
        if (puVar4 == (ulonglong *)0x0) {
          return 0;
        }
        uVar3 = correct_address(uVar1,uVar2,puVar4[1],puVar4[2],0);
        *(undefined8 *)(param_1 + 0x10) = uVar3;
        return 1;
      }
      uVar5 = uVar5 + 1;
      puVar4 = puVar4 + 3;
    } while (uVar5 < (ulonglong)param_2[1]);
  }
  return 0;
}

