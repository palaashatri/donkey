// requested: show_auto
// resolved: show_auto @ 1000f20b0


void show_auto(undefined8 param_1,undefined4 param_2)

{
  longlong lVar1;
  char cVar2;
  
                    /* 0xf20b0  1715  show_auto */
  cVar2 = func_0x00010009ef90();
  if (cVar2 != '\0') {
    lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x5e0);
    *(undefined4 *)(lVar1 + 8) = param_2;
    *(undefined8 *)(lVar1 + 0x10) = param_1;
  }
  return;
}

