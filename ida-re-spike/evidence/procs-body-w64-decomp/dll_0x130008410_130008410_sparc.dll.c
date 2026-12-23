// requested: 0x130008410
// resolved: FUN_130008410 @ 130008410


undefined8 FUN_130008410(longlong *param_1,undefined1 *param_2)

{
  uint uVar1;
  char cVar2;
  char cVar3;
  undefined8 uVar4;
  char *pcVar5;
  ulonglong uVar6;
  undefined **ppuVar7;
  byte bVar8;
  
  bVar8 = param_2[1];
  if (7 < bVar8) {
switchD_130008444_caseD_6:
    uVar6 = FUN_1300035e0((longlong)(param_1 + 0x1c),&DAT_13000ecdc);
    goto LAB_1300087f7;
  }
  switch(bVar8) {
  case 0:
    return (ulonglong)
           (IMAGE_DOS_HEADER_130000000.e_magic + (&switchD_130008444::switchdataD_130008808)[bVar8])
           & 0xffffffffffffff00;
  case 1:
    uVar4 = (**(code **)(*param_1 + 0x30))
                      (param_1,*(undefined8 *)
                                (*(longlong *)(param_1[0x4e] + 0x38) +
                                (ulonglong)*(ushort *)(param_2 + 6) * 8),0x21);
    return CONCAT71((int7)((ulonglong)uVar4 >> 8),1);
  case 2:
    uVar4 = FUN_130008dc0(*(ushort *)(param_1 + 0x1f));
    cVar2 = (char)uVar4;
    if (cVar2 != '\0') {
      (**(code **)(*param_1 + 0x18))(param_1,0x5b);
    }
    break;
  default:
    uVar4 = FUN_130008dc0(*(ushort *)(param_1 + 0x1f));
    cVar2 = (char)uVar4;
    if (cVar2 != '\0') {
      (**(code **)(*param_1 + 0x18))(param_1,0x5b);
    }
    bVar8 = 0;
    if ((param_2[1] == '\x03') || (*(short *)(param_2 + 6) != 0)) {
      (**(code **)(*param_1 + 0x30))
                (param_1,*(undefined8 *)
                          (*(longlong *)(param_1[0x4e] + 0x38) +
                          (ulonglong)*(ushort *)(param_2 + 6) * 8),0x21);
      bVar8 = 1;
    }
    if ((param_2[1] == '\x03') && (param_2[0x20] != '\0')) {
      (**(code **)(*param_1 + 0x18))(param_1,0x2b);
      (**(code **)(*param_1 + 0x30))
                (param_1,*(undefined8 *)
                          (*(longlong *)(param_1[0x4e] + 0x38) + (longlong)(char)param_2[0x20] * 8),
                 0x21);
    }
    else if ((bVar8 == 0) || (*(longlong *)(param_2 + 0x10) != 0)) {
LAB_1300086f3:
      (**(code **)(*param_1 + 0x10))(param_1,param_2,(uint)bVar8 * 2 | 0x2c4);
    }
    else {
      cVar3 = is_numop(param_1[0x5a],*param_2);
      if (cVar3 == '\0') {
        cVar3 = is_defarg(param_1[0x5a],*param_2);
        if (cVar3 != '\0') goto LAB_1300086f3;
      }
    }
    goto LAB_130008712;
  case 5:
    if (((((short)param_1[0x1f] == 0x5d) || ((short)param_1[0x1f] == 0x5e)) &&
        (*(ulonglong *)(param_2 + 8) < 5)) &&
       (cVar2 = is_numop(param_1[0x5a],*param_2), cVar2 != '\0')) {
      uVar4 = (**(code **)(*param_1 + 0x30))
                        (param_1,(&PTR_s__n_reads_13000ec70)[*(int *)(param_2 + 8)],0x1c);
      return CONCAT71((int7)((ulonglong)uVar4 >> 8),1);
    }
    uVar4 = (**(code **)(*param_1 + 0x10))(param_1,param_2,4);
    return CONCAT71((int7)((ulonglong)uVar4 >> 8),1);
  case 6:
    goto switchD_130008444_caseD_6;
  case 7:
    if (((short)param_1[0x1f] == 0xc) &&
       ((ulonglong)(*(longlong *)(param_2 + 0x10) - param_1[0x1e]) < 0xd)) {
      (**(code **)(*param_1 + 0x30))(param_1,*(undefined8 *)(param_1[0x4f] + 0xb8),0x20);
      (**(code **)(*param_1 + 0x18))(param_1,0x2b);
      uVar4 = (**(code **)(*param_1 + 0x68))
                        (param_1,*(longlong *)(param_2 + 0x10) - param_1[0x1e],10);
      return CONCAT71((int7)((ulonglong)uVar4 >> 8),1);
    }
    cVar2 = '\0';
  }
  uVar6 = FUN_1300047e0(param_1[0x4d],*(ulonglong *)(param_2 + 0x10));
  cVar3 = (**(code **)(*param_1 + 0x70))(param_1,param_2,uVar6,uVar6);
  if (cVar3 == '\0') {
    uVar6 = *(ulonglong *)(param_2 + 0x10);
    pcVar5 = FUN_130009320(param_1[0x4d]);
    if ((pcVar5 == (char *)0x0) || (*pcVar5 == '\0')) {
      (**(code **)(*param_1 + 0x38))(param_1,0x12);
      (**(code **)(*param_1 + 0x60))(param_1,uVar6 & 0xffffffff,0x10);
      (**(code **)(*param_1 + 0x40))(param_1,0x12);
      remember_problem(2,param_1[0x1e],0);
    }
    else {
      (**(code **)(*param_1 + 0x30))(param_1,pcVar5,0x22);
    }
  }
LAB_130008712:
  if (cVar2 != '\0') {
    (**(code **)(*param_1 + 0x18))(param_1,0x5d);
  }
  uVar1 = *(uint *)((longlong)param_1 + 0xfc);
  uVar6 = (ulonglong)uVar1;
  if ((uVar1 >> 10 & 1) != 0) {
    if ((uVar1 >> 0xb & 1) != 0) {
      uVar4 = (**(code **)(*param_1 + 0x30))
                        (param_1,*(undefined8 *)(*(longlong *)(param_1[0x4e] + 0x38) + 0x448),0x21);
      return CONCAT71((int7)((ulonglong)uVar4 >> 8),1);
    }
    ppuVar7 = &PTR_s__ASI_NUCLEUS_13000e5f0;
    if ((*(byte *)(param_1[0x4d] + 0xa0) & 8) != 0) {
      ppuVar7 = &PTR_s__ASI_IUSER_13000e560;
    }
    if (*ppuVar7 != (undefined *)0x0) {
      do {
        if (*(ulonglong *)(param_2 + 8) < (ulonglong)*(byte *)(ppuVar7 + 1)) break;
        if ((ulonglong)*(byte *)(ppuVar7 + 1) == *(ulonglong *)(param_2 + 8)) {
          uVar4 = (**(code **)(*param_1 + 0x30))(param_1,*ppuVar7,0x20);
          return CONCAT71((int7)((ulonglong)uVar4 >> 8),1);
        }
        ppuVar7 = ppuVar7 + 2;
      } while (*ppuVar7 != (undefined *)0x0);
    }
    uVar4 = (**(code **)(*param_1 + 0x10))(param_1,param_2,0x11);
    return CONCAT71((int7)((ulonglong)uVar4 >> 8),1);
  }
LAB_1300087f7:
  return CONCAT71((int7)(uVar6 >> 8),1);
}

