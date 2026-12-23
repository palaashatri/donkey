// keyword: decompil  string: 0x14039a4d8
// function: 140036730
// decoded function: FUN_140036730


void * FUN_140036730(void)

{
  void *pvVar1;
  char *_Str;
  void *pvVar2;
  undefined1 uVar3;
  int iVar4;
  int iVar5;
  longlong lVar6;
  longlong *plVar7;
  size_t _Size;
  void *pvVar8;
  undefined8 *puVar9;
  undefined **ppuVar10;
  longlong lVar11;
  void *pvVar12;
  void **ppvVar13;
  void *pvVar14;
  void *pvStack_78;
  void *pvStack_70;
  void *pvStack_68;
  void **ppvStack_60;
  longlong lStack_58;
  ulonglong uStack_50;
  longlong lStack_48;
  undefined8 uStack_40;
  
  lVar6 = get_ph();
  uVar3 = getinf_flag(3,4);
  iVar4 = FUN_140038b70(*(undefined4 *)(lVar6 + 4),uVar3);
  if (iVar4 == 0) {
    FUN_140026f10("AUTOHIDE NONE\nSorry, the current file is not decompilable");
  }
  else {
    iVar4 = FUN_14003baf0();
    if (iVar4 != 1) {
      pvVar12 = (void *)0x0;
      ppvStack_60 = (void **)0x0;
      lStack_58 = 0;
      uStack_50 = 0;
      plVar7 = (longlong *)get_license_manager();
      lVar6 = (**(code **)(*plVar7 + 0x50))(plVar7,0,0);
      pvVar14 = pvVar12;
      if (lVar6 != 0) {
        lVar11 = *(longlong *)(lVar6 + 0x38);
        lVar6 = lVar11 + *(longlong *)(lVar6 + 0x40) * 0x28;
        pvVar14 = (void *)0x1;
        for (; lVar11 != lVar6; lVar11 = lVar11 + 0x28) {
          iVar4 = *(int *)(lVar11 + 8);
          if (iVar4 - 1U < 0x18) {
            iVar5 = 0;
            if (iVar4 < 0x1d) {
              iVar5 = iVar4;
            }
            _Str = (&PTR_s_<unknown>_140608060)[iVar5];
            pvStack_78 = (void *)0x0;
            pvStack_70 = (void *)0x0;
            pvStack_68 = (void *)0x0;
            if (_Str != (char *)0x0) {
              _Size = strlen(_Str);
              pvVar1 = (void *)(_Size + 1);
              pvVar8 = pvVar12;
              if (pvVar1 != (void *)0x0) {
                pvVar8 = (void *)qvector_reserve(&pvStack_78,0,pvVar1,1);
                pvStack_78 = pvVar8;
              }
              pvStack_70 = pvVar1;
              memmove(pvVar8,_Str,_Size);
              *(undefined1 *)((longlong)pvStack_78 + _Size) = 0;
            }
            pvVar2 = pvStack_68;
            pvVar8 = pvStack_70;
            pvVar1 = pvStack_78;
            if ((&pvStack_78 < ppvStack_60) || (ppvStack_60 + uStack_50 * 3 <= &pvStack_78)) {
              if (uStack_50 < lStack_58 + 1U) {
                ppvStack_60 = (void **)qvector_reserve(&ppvStack_60,ppvStack_60,lStack_58 + 1U,0x18)
                ;
              }
              ppvStack_60[lStack_58 * 3] = pvStack_78;
              pvStack_78 = (void *)0x0;
              ppvStack_60[lStack_58 * 3 + 1] = pvStack_70;
              pvStack_70 = (void *)0x0;
              ppvStack_60[lStack_58 * 3 + 2] = pvStack_68;
              pvStack_68 = (void *)0x0;
            }
            else {
              pvStack_78 = (void *)0x0;
              pvStack_70 = (void *)0x0;
              pvStack_68 = (void *)0x0;
              if (uStack_50 < lStack_58 + 1U) {
                ppvStack_60 = (void **)qvector_reserve(&ppvStack_60,ppvStack_60,lStack_58 + 1U,0x18)
                ;
              }
              ppvStack_60[lStack_58 * 3] = pvVar1;
              ppvStack_60[lStack_58 * 3 + 1] = pvVar8;
              ppvStack_60[lStack_58 * 3 + 2] = pvVar2;
            }
            lStack_58 = lStack_58 + 1;
            if (pvStack_78 != (void *)0x0) {
              pvStack_70 = (void *)0x0;
              qfree();
            }
          }
        }
        if (lStack_58 == 0) {
          FUN_140026f10("AUTOHIDE NONE\nSorry, you do not have any decompilers on Windows");
        }
        else {
          puVar9 = (undefined8 *)FUN_140039c20(&lStack_48,&ppvStack_60,&DAT_14038ba60);
          ppuVar10 = &PTR_14038bf10;
          if (puVar9[1] != 0) {
            ppuVar10 = (undefined **)*puVar9;
          }
          FUN_140026f10("AUTOHIDE NONE\nSorry, you do not have a decompiler for the current file.\nYou can decompile code for the following processor(s):\n%s"
                        ,ppuVar10);
          if (lStack_48 != 0) {
            uStack_40 = 0;
            qfree();
          }
        }
      }
      ppvVar13 = ppvStack_60;
      lVar6 = lStack_58;
      if (ppvStack_60 == (void **)0x0) {
        return pvVar14;
      }
      for (; lVar6 != 0; lVar6 = lVar6 + -1) {
        if (*(longlong *)((longlong)ppvVar13 + (longlong)pvVar12) != 0) {
          *(undefined8 *)((longlong)(ppvVar13 + 1) + (longlong)pvVar12) = 0;
          qfree();
          *(undefined8 *)((longlong)ppvVar13 + (longlong)pvVar12) = 0;
          *(undefined8 *)((longlong)(ppvVar13 + 2) + (longlong)pvVar12) = 0;
          ppvVar13 = ppvStack_60;
        }
        pvVar12 = (void *)((longlong)pvVar12 + 0x18);
      }
      lStack_58 = 0;
      qfree(ppvVar13);
      return pvVar14;
    }
  }
  return (void *)0x1;
}

