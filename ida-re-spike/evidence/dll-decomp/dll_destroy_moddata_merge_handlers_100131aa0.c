// requested: destroy_moddata_merge_handlers
// resolved: destroy_moddata_merge_handlers @ 100131aa0


void destroy_moddata_merge_handlers(int param_1)

{
  undefined8 *puVar1;
  longlong lVar2;
  
  lVar2 = lRam0000000101fdddf8;
  while (lVar2 = lVar2 + -1, -1 < lVar2) {
    puVar1 = *(undefined8 **)(lRam0000000101fdddf0 + lVar2 * 8);
    if (*(int *)(puVar1 + 0x12) == param_1) {
      (**(code **)*puVar1)(puVar1,1);
    }
  }
  return;
}

