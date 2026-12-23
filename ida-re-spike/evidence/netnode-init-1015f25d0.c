{
  "function": {
    "name": "FUN_1015f25d0",
    "address": "1015f25d0"
  },
  "code": "\r\nundefined8 * FUN_1015f25d0(void)\r\n\r\n{\r\n  undefined8 *puVar1;\r\n  undefined8 *puVar2;\r\n  \r\n  puVar1 = (undefined8 *)FUN_1015ef998(0x48);\r\n  puVar2 = (undefined8 *)0x0;\r\n  if (puVar1 != (undefined8 *)0x0) {\r\n    FUN_1015f2710(puVar1);\r\n    *puVar1 = &PTR_FUN_101d61960;\r\n    puVar1[2] = &PTR_is_get_nlist_demangled_name_supported_101d61980;\r\n    netnode_check(puVar1 + 8,\"$ vftables\",0,0);\r\n    puVar2 = puVar1;\r\n  }\r\n  puVar1 = puVar2 + 2;\r\n  if (puVar2 == (undefined8 *)0x0) {\r\n    puVar1 = (undefined8 *)0x0;\r\n  }\r\n  return puVar1;\r\n}\r\n\r\n",
  "truncated": false
}