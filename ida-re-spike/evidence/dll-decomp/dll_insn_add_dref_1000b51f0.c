// requested: insn_add_dref
// resolved: insn_add_dref @ 1000b51f0


void insn_add_dref(longlong param_1,longlong param_2,int param_3,uint param_4)

{
  uint uVar1;
  longlong lVar2;
  char *pcVar3;
  int iVar4;
  longlong lVar5;
  longlong lVar6;
  int iVar7;
  uint uVar8;
  
                    /* 0xb51f0  953  insn_add_dref */
  lVar2 = get_name_base_ea((longlong)param_3 + *(longlong *)(param_1 + 0x10));
  lVar5 = param_2;
  if (lVar2 != param_2) {
    lVar5 = lVar2;
  }
  uVar8 = param_4 | 0x40;
  if (lVar2 == param_2) {
    uVar8 = param_4;
  }
  add_dref(*(undefined8 *)(param_1 + 0x10),lVar5,uVar8);
  uVar1 = get_flags_ex(lVar5,4);
  lVar2 = lVar5;
  if ((uVar1 & 0x600) == 0x200) {
    lVar2 = func_0x00010007e590(lVar5);
  }
  uVar1 = get_flags_ex(lVar2,4);
  if (((uVar1 & 0x600) == 0x400) && ((uVar1 & 0xf0000000) == 0x60000000)) {
    iVar4 = 0;
    uVar1 = get_flags_ex(*(undefined8 *)(param_1 + 0x10),4);
    if ((uVar1 & 0x600) == 0x600) {
      iVar7 = 0;
      pcVar3 = (char *)(param_1 + 0x2a);
      lVar6 = 0;
      do {
        switch(pcVar3[-1]) {
        case '\0':
          goto code_r0x0001000b5307;
        case '\x02':
        case '\x03':
        case '\x04':
        case '\x05':
        case '\x06':
        case '\a':
          if (param_3 == *pcVar3) {
            iVar4 = iVar7;
            goto code_r0x0001000b5307;
          }
        }
        iVar7 = iVar7 + 1;
        lVar6 = lVar6 + 1;
        pcVar3 = pcVar3 + 0x28;
      } while (lVar6 < 8);
    }
code_r0x0001000b5307:
    FUN_1000b1180(param_1,iVar4,lVar5 - lVar2,uVar8,uVar8 - 2 < 2,lVar2);
  }
  return;
}

