// requested: is_valid_cp
// resolved: is_valid_cp @ 100097cd0


/* WARNING: Removing unreachable block (ram,0x000100097e14) */

undefined8 is_valid_cp(int param_1,int param_2,longlong *param_3)

{
  code *pcVar1;
  longlong lVar2;
  longlong lVar3;
  longlong lVar4;
  undefined8 uVar5;
  ulonglong uVar6;
  
                    /* 0x97cd0  1035  is_valid_cp */
  lVar3 = lRam0000000101fddb40;
  uVar6 = 0;
  lVar2 = FUN_1001d24a0(lRam0000000101fddb40,(param_2 != 1) + '\x01');
  if (param_2 == 1) {
    if ((*(longlong *)(lVar2 + 0x38) == 0) ||
       (lVar4 = rangeset_t_find_range(lVar2 + 0x30,param_1), lVar4 == 0)) {
      if (*(char *)(lVar2 + 0x58) == '\0') {
        return 0;
      }
      if (param_3 == (longlong *)0x0) {
code_r0x000100097da5:
        lVar2 = *(longlong *)(lVar3 + 0xc0);
joined_r0x000100097db0:
        if ((lVar2 == 0) || (lVar3 = rangeset_t_find_range(lVar3 + 0xb8,param_1), lVar3 == 0))
        goto code_r0x000100097e16;
      }
      else {
        while( true ) {
          if ((ulonglong)param_3[1] <= uVar6) {
            return 0;
          }
          lVar3 = *(longlong *)(*param_3 + uVar6 * 8);
          if ((*(longlong *)(lVar3 + 8) != 0) &&
             (lVar3 = rangeset_t_find_range(lVar3,param_1), lVar3 != 0)) break;
          uVar6 = uVar6 + 1;
        }
      }
    }
code_r0x000100097dbf:
    uVar5 = 1;
  }
  else {
    if (param_2 == 2) {
      if (param_1 != 0) {
        if ((*(longlong *)(lVar2 + 0x38) != 0) &&
           (lVar2 = rangeset_t_find_range(lVar2 + 0x30,param_1), lVar2 == 0))
        goto code_r0x000100097da5;
        goto code_r0x000100097dbf;
      }
    }
    else {
      if (param_2 != 6) {
        if (under_debugger == '\0') {
          interr(0x5ba);
          pcVar1 = (code *)swi(3);
          uVar5 = (*pcVar1)();
          return uVar5;
        }
        pcVar1 = (code *)swi(3);
        uVar5 = (*pcVar1)();
        return uVar5;
      }
      if (param_1 != 0) {
        if ((*(longlong *)(lVar2 + 0x38) != 0) &&
           (lVar2 = rangeset_t_find_range(lVar2 + 0x30,param_1), lVar2 == 0)) {
          lVar2 = FUN_1001d24a0(lVar3,4);
          if ((*(longlong *)(lVar2 + 0x38) == 0) ||
             (lVar2 = rangeset_t_find_range(lVar2 + 0x30,param_1), lVar2 == 0)) {
            lVar2 = *(longlong *)(lVar3 + 0xc0);
            goto joined_r0x000100097db0;
          }
        }
        goto code_r0x000100097dbf;
      }
    }
code_r0x000100097e16:
    uVar5 = 0;
  }
  return uVar5;
}

