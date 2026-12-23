// requested: reg_write_strlist
// resolved: reg_write_strlist @ 1003c3810


void reg_write_strlist(longlong *param_1,undefined8 param_2)

{
  ulonglong uVar1;
  longlong lVar2;
  int iVar3;
  longlong lVar4;
  ulonglong uVar5;
  undefined *puVar6;
  longlong lVar7;
  undefined8 *apuStack_38 [2];
  
                    /* 0x3c3810  1539  reg_write_strlist */
  FUN_1003c19c0(apuStack_38,0,param_2,0xd);
  uVar1 = param_1[1];
  uVar5 = 0;
  if (uVar1 != 0) {
    lVar4 = 0;
    do {
      qsnprintf((longlong)apuStack_38[0] + 0x50c,0x100,&UNK_101997aa8,uVar5 & 0xffffffff);
      FUN_1003c3a30((longlong)apuStack_38[0] + 0x70c,0x100,&UNK_1019c8728,
                    (longlong)apuStack_38[0] + 0x50c);
      lVar2 = *(longlong *)(*param_1 + 8 + lVar4);
      lVar7 = lVar2 + -1;
      if (lVar2 == 0) {
        lVar7 = 0;
        puVar6 = &UNK_10198c24b;
      }
      else {
        puVar6 = *(undefined **)(*param_1 + lVar4);
      }
      FUN_1003c2dd0(apuStack_38[0],1,puVar6,lVar7);
      uVar5 = uVar5 + 1;
      lVar4 = lVar4 + 0x18;
    } while (uVar5 < uVar1);
  }
  if (apuStack_38[0][0x123] != 0) {
    RegCloseKey();
  }
  apuStack_38[0][0x123] = 0;
  if ((*(int *)(apuStack_38[0] + 0x124) != 0) &&
     (iVar3 = *(int *)(apuStack_38[0] + 0x124) + -1, *(int *)(apuStack_38[0] + 0x124) = iVar3,
     iVar3 == 0)) {
    ReleaseMutex(apuStack_38[0][0x122]);
    qmutex_unlock(*apuStack_38[0]);
  }
  return;
}

