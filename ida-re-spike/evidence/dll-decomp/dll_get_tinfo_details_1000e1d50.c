// requested: get_tinfo_details
// resolved: get_tinfo_details @ 1000e1d50


ulonglong get_tinfo_details(ulonglong param_1,undefined1 param_2,undefined8 param_3)

{
  longlong *plVar1;
  undefined8 uVar2;
  ulonglong *puVar3;
  ulonglong *puVar4;
  ulonglong uVar5;
  
                    /* 0xe1d50  817  get_tinfo_details */
  plVar1 = *(longlong **)(uRam0000000101fddb40 + 0x668);
  if (param_1 < 0x100) {
    return uRam0000000101fddb40 & 0xffffffffffffff00;
  }
  uVar2 = *(undefined8 *)(*plVar1 + 0x700);
  puVar3 = (ulonglong *)FUN_1000d2390(uVar2,param_1);
  if ((*(byte *)((longlong)puVar3 + 0x44) & 0x70) == 0x70) {
    puVar4 = puVar3;
    if (*puVar3 < 0x100) goto code_r0x0001000e1dc9;
    puVar3 = (ulonglong *)FUN_1000d2390(uVar2);
  }
  puVar4 = (ulonglong *)0x0;
  if (puVar3 != (ulonglong *)0x0) {
    uVar5 = FUN_1000d2a20(puVar3,*plVar1,param_2,param_3,(char)param_1);
    return uVar5;
  }
code_r0x0001000e1dc9:
  return (ulonglong)puVar4 & 0xffffffffffffff00;
}

