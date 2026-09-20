// _cJSON_AddObjectToObject @ 0x100394770
_QWORD *__fastcall cJSON_AddObjectToObject(__int64 a1, __int64 a2)
{
  _QWORD *v4; // x0
  _QWORD *v5; // x19

  v4 = off_1007E9E20(0x40u);
  v5 = v4;
  if ( v4 )
  {
    *((_OWORD *)v4 + 2) = 0u;
    *((_OWORD *)v4 + 3) = 0u;
    *(_OWORD *)v4 = 0u;
    *((_OWORD *)v4 + 1) = 0u;
    *((_DWORD *)v4 + 6) = 64;
  }
  if ( !(unsigned int)sub_1003943A0(a1, a2, v4, 0) )
  {
    cJSON_Delete(v5);
    return 0;
  }
  return v5;
}
