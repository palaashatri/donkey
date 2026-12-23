// requested: idaplace_t__leave
// resolved: idaplace_t__leave @ 1000a5990


void idaplace_t__leave(longlong param_1,uint param_2)

{
  undefined8 uVar1;
  longlong lVar2;
  undefined8 uVar3;
  longlong lVar4;
  
                    /* 0xa5990  913  idaplace_t__leave */
  uVar1 = *(undefined8 *)(param_1 + 0x10);
  lVar2 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  if ((param_2 & 2) != 0) {
    uVar3 = FUN_10021b5c0(lVar2,uVar1);
    FUN_100221bd0(lVar2,uVar3,0);
  }
  if ((param_2 & 1) != 0) {
    lVar4 = FUN_10013ab00(lVar2 + 0x538,uVar1);
    if (lVar4 != 0) {
      *(ushort *)(lVar4 + 0x2c) = *(ushort *)(lVar4 + 0x2c) | 4;
      update_segm(lVar4);
    }
  }
  if ((param_2 & 4) != 0) {
    lVar4 = func_0x00010006dca0(lVar2,uVar1);
    if (lVar4 != 0) {
      *(undefined1 *)(lVar4 + 0x28) = 0;
      func_0x000100079160(lVar2,lVar4);
    }
  }
  return;
}

