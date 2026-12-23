// requested: print_refinfo
// resolved: print_refinfo @ 1001e7940


longlong * print_refinfo(longlong *param_1,int param_2,longlong *param_3)

{
  ulonglong uVar1;
  byte bVar2;
  longlong lVar3;
  longlong lVar4;
  undefined8 uVar5;
  undefined *puVar6;
  undefined8 unaff_RDI;
  
                    /* 0x1e7940  1317  print_refinfo */
  if (param_2 != 0) {
    FUN_10002b430(param_1,&UNK_1019aafe4,6);
  }
  bVar2 = *(byte *)(param_3 + 3) & 0x4f;
  if ((*(byte *)(param_3 + 3) & 0x40) == 0) {
    if (bVar2 < 0xd) {
      lVar4 = *(longlong *)(&UNK_1019aaf60 + (ulonglong)bVar2 * 8);
      if (lVar4 != 0) {
        uVar5 = func_0x0001015f0e20(lVar4);
        FUN_10002b430(param_1,lVar4,uVar5);
      }
      goto code_r0x0001001e79f6;
    }
    puVar6 = &UNK_10198f87c;
  }
  else {
    lVar4 = get_custom_refinfo(bVar2);
    if (lVar4 != 0) {
      lVar4 = *(longlong *)(lVar4 + 8);
      if (lVar4 != 0) {
        uVar5 = func_0x0001015f0e20(lVar4);
        FUN_10002b430(param_1,lVar4,uVar5);
      }
      goto code_r0x0001001e79f6;
    }
    puVar6 = &UNK_1019aaff0;
  }
  FUN_10002b590(param_1,puVar6,bVar2);
code_r0x0001001e79f6:
  if (*param_3 != -1) {
    FUN_10002b590(param_1,&UNK_1019ab000);
  }
  if (param_3[2] != 0) {
    FUN_10002b590(param_1,&UNK_1019ab008);
  }
  if ((*(uint *)(param_3 + 3) & 0x10) == 0) {
    if ((*(uint *)(param_3 + 3) >> 0xc & 1) == 0) {
      FUN_10002b590(param_1,&UNK_1019ab030,param_3[1]);
    }
    else {
      FUN_10002b430(param_1,&UNK_1019ab020,8);
    }
  }
  else {
    FUN_10002b430(param_1,&UNK_1019ab018,7);
  }
  if ((*(byte *)(param_3 + 3) & 0x20) != 0) {
    FUN_10002b430(param_1,&UNK_1019ab040,8);
  }
  if ((*(byte *)(param_3 + 3) & 0x40) != 0) {
    FUN_10002b430(param_1,&UNK_1019ab050,7);
  }
  if ((*(uint *)(param_3 + 3) & 0x100) != 0) {
    FUN_10002b430(param_1,&UNK_1019ab058,9);
  }
  if ((*(uint *)(param_3 + 3) & 0x200) != 0) {
    FUN_10002b430(param_1,&UNK_1019ab068,9);
  }
  if ((*(uint *)(param_3 + 3) & 0x400) != 0) {
    FUN_10002b430(param_1,&UNK_1019ab078,9);
  }
  if ((*(uint *)(param_3 + 3) & 0x800) != 0) {
    FUN_10002b430(param_1,&UNK_1019ab088,8);
  }
  lVar4 = param_1[1] + -1;
  if (param_1[1] == 0) {
    lVar4 = 0;
  }
  uVar1 = lVar4 + 2;
  if ((ulonglong)param_1[2] < uVar1) {
    lVar3 = qvector_reserve(param_1,*param_1,uVar1,1,unaff_RDI);
    *param_1 = lVar3;
  }
  param_1[1] = uVar1;
  *(undefined1 *)(lVar4 + *param_1) = 0x20;
  *(undefined1 *)(*param_1 + 1 + lVar4) = 0;
  return param_1;
}

