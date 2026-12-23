// requested: eval_idc_snippet
// resolved: eval_idc_snippet @ 10034bad0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void eval_idc_snippet(undefined8 param_1,longlong param_2,longlong param_3,longlong param_4)

{
  code *pcVar1;
  undefined8 uVar2;
  char cVar3;
  longlong lVar4;
  longlong lVar5;
  ulonglong uVar6;
  uint uVar7;
  int iVar8;
  undefined1 auStack_b8 [32];
  longlong lStack_98;
  longlong lStack_90;
  longlong alStack_88 [4];
  undefined1 auStack_68 [16];
  ulonglong uStack_58;
  
                    /* 0x34bad0  415  eval_idc_snippet */
  uStack_58 = _DAT_101fb7140 ^ (ulonglong)auStack_b8;
  lVar4 = FUN_10034a670();
  uVar2 = uRam0000000101fe5a88;
  alStack_88[3] = uRam0000000101fe5a88;
  qmutex_lock(uRam0000000101fe5a88);
  uVar6 = 1;
  uVar7 = 0;
  do {
    if ((uVar6 & *(ulonglong *)(lVar4 + 0x38)) == 0) {
      *(ulonglong *)(lVar4 + 0x38) = *(ulonglong *)(lVar4 + 0x38) | uVar6;
      qmutex_unlock(uVar2);
      qsnprintf(auStack_68,0x10,&UNK_1019bfd38,uVar7);
      if (param_2 != 0) {
        alStack_88[0] = 0;
        alStack_88[1] = 0;
        alStack_88[2] = 0;
        FUN_10002cc20(alStack_88,&UNK_1019bfd08,auStack_68);
        lVar5 = FUN_10034a130(param_2);
        if (lVar5 == 0) {
          FUN_10002b590(alStack_88,&UNK_1019bfd2c,param_2);
        }
        else {
          iVar8 = (int)lVar5 - (int)param_2;
          lStack_98 = param_2;
          lStack_90 = lVar5;
          FUN_10002b590(alStack_88,&UNK_1019bfd18,iVar8,iVar8);
        }
        cVar3 = compile_idc_text(alStack_88[0],param_3,param_4,0);
        if (alStack_88[0] != 0) {
          alStack_88[1] = 0;
          func_0x0001003afc60();
        }
        if (cVar3 != '\0') {
          lStack_98 = param_3;
          lStack_90 = param_4;
          call_idc_func(param_1,auStack_68,0,0);
        }
      }
      uVar2 = uRam0000000101fe5a88;
      alStack_88[3] = uRam0000000101fe5a88;
      qmutex_lock(uRam0000000101fe5a88);
      uVar6 = 1L << ((byte)uVar7 & 0x3f);
      if ((*(ulonglong *)(lVar4 + 0x38) & uVar6) != 0) {
        *(ulonglong *)(lVar4 + 0x38) = ~uVar6 & *(ulonglong *)(lVar4 + 0x38);
        qmutex_unlock(uVar2);
        FUN_1015efaf0(uStack_58 ^ (ulonglong)auStack_b8);
        return;
      }
      if (under_debugger != '\0') {
        pcVar1 = (code *)swi(3);
        (*pcVar1)();
        return;
      }
      interr(0x5a4);
      break;
    }
    uVar7 = uVar7 + 1;
    uVar6 = uVar6 * 2;
  } while (uVar7 < 0x40);
  if (under_debugger == '\0') {
    interr(0x5a3);
    pcVar1 = (code *)swi(3);
    (*pcVar1)();
    return;
  }
  pcVar1 = (code *)swi(3);
  (*pcVar1)();
  return;
}

