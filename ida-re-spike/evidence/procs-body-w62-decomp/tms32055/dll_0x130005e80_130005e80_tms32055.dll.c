// requested: 0x130005e80
// resolved: FUN_130005e80 @ 130005e80


/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

void FUN_130005e80(longlong param_1,longlong *param_2)

{
  longlong lVar1;
  longlong lVar2;
  bool bVar3;
  char cVar4;
  uint uVar5;
  longlong *plVar6;
  longlong lVar7;
  longlong lVar8;
  int iVar9;
  ulonglong uVar10;
  longlong lVar11;
  undefined1 auStack_138 [32];
  longlong local_118 [4];
  undefined8 local_f8;
  undefined8 local_f0;
  undefined1 local_d8 [144];
  ulonglong local_48;
  
  local_48 = DAT_13002b0c0 ^ (ulonglong)auStack_138;
  lVar1 = param_2[2];
  plVar6 = (longlong *)getseg(lVar1);
  uVar5 = getinf(0x2c);
  if (((uVar5 >> 9 & 1) != 0) && (plVar6 != (longlong *)0x0)) {
    lVar7 = *(longlong *)(param_1 + 0x10);
    lVar2 = *plVar6;
    uVar10 = (ulonglong)*(int *)(lVar7 + 0x44);
    if (*(int *)(lVar7 + 0x44) <= *(int *)(lVar7 + 0x48)) {
      lVar11 = uVar10 * 8;
      do {
        iVar9 = (int)uVar10;
        if (iVar9 != *(int *)(lVar7 + 0x50)) {
          local_118[0] = 0;
          local_118[1] = 0;
          cVar4 = get_sreg_range(local_118,lVar1,uVar10 & 0xffffffff);
          if ((cVar4 != '\0') && ((lVar1 == lVar2 || (local_118[0] == lVar1)))) {
            lVar7 = get_sreg(lVar1,uVar10 & 0xffffffff);
            local_f8 = 0;
            local_f0 = 0;
            if ((lVar1 == 0) ||
               (cVar4 = get_sreg_range(&local_f8,lVar1 + -1,uVar10 & 0xffffffff), cVar4 == '\0')) {
              bVar3 = false;
            }
            else {
              bVar3 = true;
            }
            if (((lVar1 == lVar2) ||
                ((bVar3 && (lVar8 = get_sreg(local_f8,uVar10 & 0xffffffff), lVar8 != lVar7)))) &&
               (iVar9 != *(int *)(*(longlong *)(param_1 + 0x10) + 0x54))) {
              btoa64(local_d8,0x88,lVar7,0);
              if ((((iVar9 == 0x86) || (iVar9 == 0x87)) || (iVar9 == 0x88)) && (lVar7 != -1)) {
                FUN_1300060f0(param_2);
              }
              else {
                FUN_1300060c0(param_2,"assume %s = %s",
                              *(undefined8 *)
                               (*(longlong *)(*(longlong *)(param_1 + 0x10) + 0x38) + lVar11),
                              local_d8);
              }
            }
          }
        }
        lVar7 = *(longlong *)(param_1 + 0x10);
        uVar10 = (ulonglong)(iVar9 + 1U);
        lVar11 = lVar11 + 8;
      } while ((int)(iVar9 + 1U) <= *(int *)(lVar7 + 0x48));
    }
  }
  return;
}

