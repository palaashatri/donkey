// requested: get_builtin_widgets_state
// resolved: get_builtin_widgets_state @ 100285190


void get_builtin_widgets_state(undefined8 *param_1)

{
  undefined8 uVar1;
  char cVar2;
  
                    /* 0x285190  539  get_builtin_widgets_state */
  cVar2 = func_0x00010009ef90();
  if (cVar2 == '\0') {
    *param_1 = 0;
    param_1[1] = 0;
    return;
  }
  uVar1 = *(undefined8 *)(*(longlong *)(lRam0000000101fddb40 + 0x688) + 0x28);
  *param_1 = *(undefined8 *)(*(longlong *)(lRam0000000101fddb40 + 0x688) + 0x20);
  param_1[1] = uVar1;
  return;
}

