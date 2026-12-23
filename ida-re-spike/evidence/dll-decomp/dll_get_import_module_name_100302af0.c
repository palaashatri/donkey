// requested: get_import_module_name
// resolved: get_import_module_name @ 100302af0


bool get_import_module_name(undefined8 param_1,uint param_2)

{
  undefined8 *puVar1;
  longlong lVar2;
  
                    /* 0x302af0  664  get_import_module_name */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  if (param_2 < *(uint *)(puVar1 + 0xf0)) {
    lVar2 = func_0x0001003638f0(puVar1 + 0xe7,*puVar1,param_1,(longlong)(int)param_2,0x53);
    return 0 < lVar2;
  }
  return false;
}

