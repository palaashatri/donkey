{
  "function": {
    "name": "FUN_1000702a0",
    "address": "1000702a0"
  },
  "code": "\r\n/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */\r\n\r\nvoid FUN_1000702a0(longlong param_1)\r\n\r\n{\r\n  undefined1 auStack_158 [32];\r\n  undefined4 local_138;\r\n  undefined1 local_128 [272];\r\n  ulonglong local_18;\r\n  \r\n  local_18 = DAT_101fb7140 ^ (ulonglong)auStack_158;\r\n  if (*(char *)(param_1 + 0x508) == '\\0') {\r\n    get_root_filename(local_128,0x104);\r\n    FUN_10013d3f0(param_1 + 0x448,local_128,\"$ sourcefiles\",0x18);\r\n    local_138 = 0x18;\r\n    *(code **)(param_1 + 0x480) = FUN_100076260;\r\n    *(code **)(param_1 + 0x488) = FUN_10007ae20;\r\n    *(code **)(param_1 + 0x490) = FUN_10006c350;\r\n    FUN_10013d520(*(undefined8 *)(param_1 + 0x478),param_1 + 0x448,local_128,\"$ sourcefiles\");\r\n    *(undefined1 *)(param_1 + 0x508) = 1;\r\n  }\r\n  return;\r\n}\r\n\r\n",
  "truncated": false
}