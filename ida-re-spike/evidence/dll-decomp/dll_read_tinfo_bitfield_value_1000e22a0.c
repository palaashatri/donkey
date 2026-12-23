// requested: read_tinfo_bitfield_value
// resolved: read_tinfo_bitfield_value @ 1000e22a0


ulonglong read_tinfo_bitfield_value(ulonglong param_1,ulonglong param_2,byte param_3)

{
  byte bVar1;
  undefined8 uVar2;
  code *pcVar3;
  ulonglong *puVar4;
  longlong lVar5;
  ulonglong uVar6;
  
                    /* 0xe22a0  1499  read_tinfo_bitfield_value */
  uVar2 = *(undefined8 *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x700);
  if (0xff < param_1) {
    puVar4 = (ulonglong *)FUN_1000d2390(uVar2,param_1);
    if ((*(byte *)((longlong)puVar4 + 0x44) & 0x70) == 0x70) {
      if (*puVar4 < 0x100) goto code_r0x0001000e238c;
      puVar4 = (ulonglong *)FUN_1000d2390(uVar2);
    }
    if ((puVar4 != (ulonglong *)0x0) && (((byte)param_1 & 0xf) == 0xe)) {
      uVar6 = 0;
      param_2 = param_2 >> (param_3 & 0x3f);
      bVar1 = *(byte *)((longlong)puVar4 + 1);
      lVar5 = 0;
      if (bVar1 < 0x40) {
        lVar5 = 1L << (bVar1 & 0x3f);
      }
      if ((ulonglong)bVar1 - 1 < 0x40) {
        uVar6 = 1L << (bVar1 - 1 & 0x3f);
      }
      if ((*(char *)((longlong)puVar4 + 2) == '\0') && ((param_2 & uVar6) != 0)) {
        param_2 = param_2 | ~(lVar5 - 1U);
      }
      else {
        param_2 = param_2 & lVar5 - 1U;
      }
      return param_2;
    }
  }
code_r0x0001000e238c:
  if (under_debugger == '\0') {
    interr(0x3d5);
    pcVar3 = (code *)swi(3);
    uVar6 = (*pcVar3)();
    return uVar6;
  }
  pcVar3 = (code *)swi(3);
  uVar6 = (*pcVar3)();
  return uVar6;
}

