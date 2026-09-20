// _cJSON_AddStringToObject @ 0x1003946ac
_QWORD *__fastcall cJSON_AddStringToObject(__int64 a1, __int64 a2, __int64 a3)
{
  _QWORD *String; // x19

  String = (_QWORD *)cJSON_CreateString(a3);
  if ( !(unsigned int)sub_1003943A0(a1, a2, String, 0) )
  {
    cJSON_Delete(String);
    return 0;
  }
  return String;
}
