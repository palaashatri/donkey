// requested: 0x130003280
// resolved: FUN_130003280 @ 130003280


/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

void FUN_130003280(longlong param_1,longlong *param_2)

{
  longlong lVar1;
  longlong lVar2;
  char cVar3;
  uint uVar4;
  longlong *plVar5;
  longlong lVar6;
  ulonglong uVar7;
  longlong lVar8;
  bool bVar9;
  undefined1 auStack_158 [32];
  undefined8 local_138;
  undefined1 *local_130;
  longlong local_128;
  longlong local_118 [4];
  undefined8 local_f8;
  undefined8 local_f0;
  longlong local_e8;
  undefined1 local_d8 [144];
  ulonglong local_48;
  
  local_48 = DAT_13000e0c0 ^ (ulonglong)auStack_158;
  lVar1 = param_2[2];
  plVar5 = (longlong *)getseg(lVar1);
  uVar4 = getinf(0x2c);
  if (((uVar4 >> 9 & 1) != 0) && (plVar5 != (longlong *)0x0)) {
    lVar6 = *(longlong *)(param_1 + 0x10);
    lVar2 = *plVar5;
    uVar7 = (ulonglong)*(int *)(lVar6 + 0x44);
    if (*(int *)(lVar6 + 0x44) <= *(int *)(lVar6 + 0x48)) {
      lVar8 = uVar7 * 8;
      do {
        if ((int)uVar7 != *(int *)(lVar6 + 0x50)) {
          local_118[0] = 0;
          local_118[1] = 0;
          cVar3 = get_sreg_range(local_118,lVar1,uVar7 & 0xffffffff);
          if (cVar3 != '\0') {
            bVar9 = local_118[0] == lVar1;
            if (bVar9) {
              local_f8 = 0;
              local_f0 = 0;
              cVar3 = get_prev_sreg_range(&local_f8,lVar1,uVar7 & 0xffffffff);
              if (cVar3 != '\0') {
                bVar9 = local_118[2] != local_e8;
              }
            }
            lVar6 = local_118[2];
            if ((lVar1 == lVar2) || (bVar9)) {
              btoa64(local_d8,0x88,local_118[2],0);
              local_130 = local_d8;
              local_128 = lVar6 * 0x4000 + *(longlong *)(param_1 + 0xe8);
              local_138 = *(undefined8 *)
                           (*(longlong *)(*(longlong *)(param_1 + 0x10) + 0x38) + lVar8);
              FUN_130003a00(param_2);
            }
          }
        }
        lVar6 = *(longlong *)(param_1 + 0x10);
        uVar4 = (int)uVar7 + 1;
        uVar7 = (ulonglong)uVar4;
        lVar8 = lVar8 + 8;
      } while ((int)uVar4 <= *(int *)(lVar6 + 0x48));
    }
  }
  return;
}

