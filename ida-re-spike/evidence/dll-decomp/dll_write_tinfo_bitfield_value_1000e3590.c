// requested: write_tinfo_bitfield_value
// resolved: write_tinfo_bitfield_value @ 1000e3590


ulonglong write_tinfo_bitfield_value
                    (ulonglong param_1,ulonglong param_2,longlong param_3,byte param_4)

{
  undefined8 uVar1;
  code *pcVar2;
  ulonglong *puVar3;
  longlong lVar4;
  ulonglong uVar5;
  
                    /* 0xe3590  1887  write_tinfo_bitfield_value */
  uVar1 = *(undefined8 *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x700);
  if (0xff < param_1) {
    puVar3 = (ulonglong *)FUN_1000d2390(uVar1,param_1);
    if ((*(byte *)((longlong)puVar3 + 0x44) & 0x70) == 0x70) {
      if (*puVar3 < 0x100) goto code_r0x0001000e365f;
      puVar3 = (ulonglong *)FUN_1000d2390(uVar1);
    }
    if ((puVar3 != (ulonglong *)0x0) && (((byte)param_1 & 0xf) == 0xe)) {
      lVar4 = 0;
      if (*(byte *)((longlong)puVar3 + 1) < 0x40) {
        lVar4 = 1L << (*(byte *)((longlong)puVar3 + 1) & 0x3f);
      }
      uVar5 = lVar4 + -1 << (param_4 & 0x3f);
      return param_3 << (param_4 & 0x3f) & uVar5 | ~uVar5 & param_2;
    }
  }
code_r0x0001000e365f:
  if (under_debugger == '\0') {
    interr(0x3d6);
    pcVar2 = (code *)swi(3);
    uVar5 = (*pcVar2)();
    return uVar5;
  }
  pcVar2 = (code *)swi(3);
  uVar5 = (*pcVar2)();
  return uVar5;
}

