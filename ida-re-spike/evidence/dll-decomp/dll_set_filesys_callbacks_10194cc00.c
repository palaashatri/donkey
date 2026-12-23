// requested: set_filesys_callbacks
// resolved: set_filesys_callbacks @ 10194cc00


void set_filesys_callbacks(longlong param_1,longlong param_2,longlong param_3)

{
  undefined8 *puVar1;
  longlong *plVar2;
  
                    /* 0x194cc00  1627  set_filesys_callbacks */
  if (param_2 != 0) {
    puVar1 = *(undefined8 **)(param_1 + 0x10);
    if (puVar1 != (undefined8 *)0x0) {
      (**(code **)*puVar1)(puVar1,1);
    }
    *(longlong *)(param_1 + 0x10) = param_2;
  }
  if (param_3 != 0) {
    plVar2 = *(longlong **)(param_1 + 0x18);
    if (plVar2 != (longlong *)0x0) {
      (**(code **)(*plVar2 + 0x18))(plVar2,1);
    }
    *(longlong *)(param_1 + 0x18) = param_3;
  }
  return;
}

