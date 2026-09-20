// _cJSON_AddBoolToObject @ 0x1003944f0
_QWORD *__fastcall cJSON_AddBoolToObject(__int64 a1, __int64 a2, int a3)
{
  _QWORD *v6; // x0
  _QWORD *v7; // x19
  int v8; // w8

  v6 = off_1007E9E20(0x40u);
  v7 = v6;
  if ( v6 )
  {
    *((_OWORD *)v6 + 2) = 0u;
    *((_OWORD *)v6 + 3) = 0u;
    *(_OWORD *)v6 = 0u;
    *((_OWORD *)v6 + 1) = 0u;
    if ( a3 )
      v8 = 2;
    else
      v8 = 1;
    *((_DWORD *)v6 + 6) = v8;
  }
  if ( !(unsigned int)sub_1003943A0(a1, a2, v6, 0) )
  {
    cJSON_Delete(v7);
    return 0;
  }
  return v7;
}
