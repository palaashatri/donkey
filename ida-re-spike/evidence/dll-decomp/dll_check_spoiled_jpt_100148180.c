// requested: check_spoiled_jpt
// resolved: check_spoiled_jpt @ 100148180


void check_spoiled_jpt(longlong *param_1,longlong *param_2)

{
  ushort uVar1;
  uint uVar2;
  char cVar3;
  ulonglong uVar4;
  ulonglong uVar5;
  longlong lVar6;
  
                    /* 0x148180  165  check_spoiled_jpt */
  lVar6 = *(longlong *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x10);
  uVar1 = *(ushort *)(param_1 + 5);
  if (((*(int *)(lVar6 + 0x68) <= (int)(uint)uVar1) && ((int)(uint)uVar1 < *(int *)(lVar6 + 0x6c)))
     && (uVar2 = *(uint *)(*(longlong *)(lVar6 + 0x70) + 8 +
                          (longlong)(int)((uint)uVar1 - *(int *)(lVar6 + 0x68)) * 0x10), uVar2 != 0)
     ) {
    uVar5 = 0;
    if ((((uVar2 & 4) != 0) && (*(char *)((longlong)param_1 + 0x39) != '\0')) &&
       (uVar4 = 0, param_2[1] != 0)) {
      lVar6 = 0;
      do {
        cVar3 = (**(code **)(*param_1 + 8))(param_1,*param_2 + lVar6,param_1 + 7);
        if (cVar3 != '\0') {
          *(undefined1 *)(*param_2 + 1 + lVar6) = 0;
        }
        uVar4 = uVar4 + 1;
        lVar6 = lVar6 + 0x28;
      } while (uVar4 < (ulonglong)param_2[1]);
    }
    if ((((uVar2 & 8) != 0) && (*(char *)((longlong)param_1 + 0x61) != '\0')) &&
       (uVar4 = 0, param_2[1] != 0)) {
      lVar6 = 0;
      do {
        cVar3 = (**(code **)(*param_1 + 8))(param_1,*param_2 + lVar6,param_1 + 0xc);
        if (cVar3 != '\0') {
          *(undefined1 *)(*param_2 + 1 + lVar6) = 0;
        }
        uVar4 = uVar4 + 1;
        lVar6 = lVar6 + 0x28;
      } while (uVar4 < (ulonglong)param_2[1]);
    }
    if ((((uVar2 & 0x10) != 0) && (*(char *)((longlong)param_1 + 0x89) != '\0')) &&
       (uVar4 = 0, param_2[1] != 0)) {
      lVar6 = 0;
      do {
        cVar3 = (**(code **)(*param_1 + 8))(param_1,*param_2 + lVar6,param_1 + 0x11);
        if (cVar3 != '\0') {
          *(undefined1 *)(*param_2 + 1 + lVar6) = 0;
        }
        uVar4 = uVar4 + 1;
        lVar6 = lVar6 + 0x28;
      } while (uVar4 < (ulonglong)param_2[1]);
    }
    if ((((uVar2 & 0x20) != 0) && (*(char *)((longlong)param_1 + 0xb1) != '\0')) &&
       (uVar4 = 0, param_2[1] != 0)) {
      lVar6 = 0;
      do {
        cVar3 = (**(code **)(*param_1 + 8))(param_1,*param_2 + lVar6,param_1 + 0x16);
        if (cVar3 != '\0') {
          *(undefined1 *)(*param_2 + 1 + lVar6) = 0;
        }
        uVar4 = uVar4 + 1;
        lVar6 = lVar6 + 0x28;
      } while (uVar4 < (ulonglong)param_2[1]);
    }
    if ((((uVar2 & 0x40) != 0) && (*(char *)((longlong)param_1 + 0xd9) != '\0')) &&
       (uVar4 = 0, param_2[1] != 0)) {
      lVar6 = 0;
      do {
        cVar3 = (**(code **)(*param_1 + 8))(param_1,*param_2 + lVar6,param_1 + 0x1b);
        if (cVar3 != '\0') {
          *(undefined1 *)(*param_2 + 1 + lVar6) = 0;
        }
        uVar4 = uVar4 + 1;
        lVar6 = lVar6 + 0x28;
      } while (uVar4 < (ulonglong)param_2[1]);
    }
    if ((((char)uVar2 < '\0') && (*(char *)((longlong)param_1 + 0x101) != '\0')) &&
       (uVar4 = 0, param_2[1] != 0)) {
      lVar6 = 0;
      do {
        cVar3 = (**(code **)(*param_1 + 8))(param_1,*param_2 + lVar6,param_1 + 0x20);
        if (cVar3 != '\0') {
          *(undefined1 *)(*param_2 + 1 + lVar6) = 0;
        }
        uVar4 = uVar4 + 1;
        lVar6 = lVar6 + 0x28;
      } while (uVar4 < (ulonglong)param_2[1]);
    }
    if ((((uVar2 >> 0x11 & 1) != 0) && (*(char *)((longlong)param_1 + 0x129) != '\0')) &&
       (uVar4 = 0, param_2[1] != 0)) {
      lVar6 = 0;
      do {
        cVar3 = (**(code **)(*param_1 + 8))(param_1,*param_2 + lVar6,param_1 + 0x25);
        if (cVar3 != '\0') {
          *(undefined1 *)(*param_2 + 1 + lVar6) = 0;
        }
        uVar4 = uVar4 + 1;
        lVar6 = lVar6 + 0x28;
      } while (uVar4 < (ulonglong)param_2[1]);
    }
    if ((((uVar2 >> 0x12 & 1) != 0) && (*(char *)((longlong)param_1 + 0x151) != '\0')) &&
       (param_2[1] != 0)) {
      lVar6 = 0;
      do {
        cVar3 = (**(code **)(*param_1 + 8))(param_1,*param_2 + lVar6,param_1 + 0x2a);
        if (cVar3 != '\0') {
          *(undefined1 *)(*param_2 + 1 + lVar6) = 0;
        }
        uVar5 = uVar5 + 1;
        lVar6 = lVar6 + 0x28;
      } while (uVar5 < (ulonglong)param_2[1]);
    }
  }
  return;
}

