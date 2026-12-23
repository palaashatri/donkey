// requested: get_mac_addresses
// resolved: get_mac_addresses @ 10193f5d0


bool get_mac_addresses(longlong *param_1,uint param_2)

{
  bool bVar1;
  int iVar2;
  ulonglong uVar3;
  longlong lVar4;
  longlong lVar5;
  longlong *plVar6;
  ulonglong uVar7;
  longlong *plVar8;
  ulonglong uVar9;
  uint auStackX_20 [2];
  longlong *plStack_68;
  ulonglong uStack_60;
  ulonglong uStack_58;
  
                    /* 0x193f5d0  684  get_mac_addresses */
  plStack_68 = (longlong *)0x0;
  uStack_60 = 0;
  uStack_58 = 0;
  auStackX_20[0] = 0x2c0;
  plStack_68 = (longlong *)qvector_reserve(&plStack_68,0,0x2c0,1);
  func_0x0001015f0dcc(uStack_60 + (longlong)plStack_68,0,0x2c0 - uStack_60);
  plVar8 = plStack_68;
  uStack_60 = 0x2c0;
  iVar2 = GetAdaptersInfo(plStack_68,auStackX_20);
  if (iVar2 == 0x6f) {
    uVar9 = (ulonglong)auStackX_20[0];
    if (uStack_60 < uVar9) {
      if (uStack_58 < uVar9) {
        plStack_68 = (longlong *)qvector_reserve(&plStack_68,plStack_68,auStackX_20[0],1);
      }
      func_0x0001015f0dcc((longlong)plStack_68 + uStack_60,0,uVar9 - uStack_60);
      uStack_60 = uVar9;
    }
    else if ((uVar9 != uStack_60) && (uVar9 < uStack_60)) {
      uStack_60 = uVar9;
    }
    plVar8 = plStack_68;
  }
  iVar2 = GetAdaptersInfo(plVar8,auStackX_20);
  plVar8 = plStack_68;
  if (iVar2 == 0) {
    for (; plVar8 != (longlong *)0x0; plVar8 = (longlong *)*plVar8) {
      uVar9 = 0;
      if ((param_2 & 1) == 0) {
        if ((((*(int *)((longlong)plVar8 + 0x1a4) != 0x18) && ((char)plVar8[0x38] != '\0')) &&
            (iVar2 = func_0x0001015f0e32(plVar8 + 0x38,&UNK_101e28d00), iVar2 != 0)) &&
           (((char)plVar8[0x3e] != '\0' &&
            (iVar2 = func_0x0001015f0e32(plVar8 + 0x3e,&UNK_101e28d00), iVar2 != 0)))) {
          bVar1 = false;
          uVar7 = (ulonglong)*(uint *)((longlong)plVar8 + 0x194);
          if (*(uint *)((longlong)plVar8 + 0x194) != 0) {
            plVar6 = plVar8 + 0x33;
            do {
              if ((char)*plVar6 != '\0') {
                bVar1 = true;
              }
              plVar6 = (longlong *)((longlong)plVar6 + 1);
              uVar7 = uVar7 - 1;
            } while (uVar7 != 0);
            if (bVar1) goto code_r0x00010193f77c;
          }
        }
      }
      else {
code_r0x00010193f77c:
        uVar7 = (ulonglong)*(uint *)((longlong)plVar8 + 0x194);
        if ((param_2 & 2) == 0) {
          uVar3 = uVar9;
          if (uVar7 != 0) {
            do {
              if (*(char *)((longlong)plVar8 + uVar3 + 0x198) != '\0') goto code_r0x00010193f7ad;
              uVar3 = uVar3 + 1;
            } while (uVar3 < uVar7);
          }
        }
        else {
code_r0x00010193f7ad:
          if ((ulonglong)param_1[2] < param_1[1] + 1U) {
            lVar4 = qvector_reserve(param_1,*param_1,param_1[1] + 1U,0x18);
            *param_1 = lVar4;
          }
          plVar6 = (longlong *)(*param_1 + param_1[1] * 0x18);
          *plVar6 = 0;
          plVar6[1] = 0;
          plVar6[2] = 0;
          param_1[1] = param_1[1] + 1;
          if (uVar7 != 0) {
            do {
              if (uVar9 != 0) {
                lVar4 = plVar6[1] + -1;
                if (plVar6[1] == 0) {
                  lVar4 = 0;
                }
                uVar3 = lVar4 + 2;
                if ((ulonglong)plVar6[2] < uVar3) {
                  lVar5 = qvector_reserve(plVar6,*plVar6,uVar3,1);
                  *plVar6 = lVar5;
                }
                plVar6[1] = uVar3;
                *(undefined1 *)(lVar4 + *plVar6) = 0x3a;
                *(undefined1 *)(*plVar6 + 1 + lVar4) = 0;
              }
              FUN_10002b590(plVar6,&UNK_10198c24c,*(undefined1 *)(uVar9 + 0x198 + (longlong)plVar8))
              ;
              uVar9 = uVar9 + 1;
            } while (uVar9 < uVar7);
          }
          if ((param_2 & 1) == 0) break;
        }
      }
    }
  }
  lVar4 = param_1[1];
  if (plStack_68 != (longlong *)0x0) {
    uStack_60 = 0;
    func_0x0001003afc60(plStack_68);
  }
  return lVar4 != 0;
}

