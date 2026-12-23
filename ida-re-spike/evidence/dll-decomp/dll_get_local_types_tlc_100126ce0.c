// requested: get_local_types_tlc
// resolved: get_local_types_tlc @ 100126ce0


void get_local_types_tlc(void)

{
  longlong lVar1;
  undefined8 uVar2;
  
                    /* 0x126ce0  680  get_local_types_tlc */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x658);
  if (*(longlong *)(lVar1 + 0x40) == 0) {
    uVar2 = create_tlc_for_til(0,1);
    *(undefined8 *)(lVar1 + 0x40) = uVar2;
  }
  return;
}

