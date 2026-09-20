// _cJSON_AddNumberToObject @ 0x100394578
_QWORD *__fastcall cJSON_AddNumberToObject(__int64 a1, __int64 a2, double a3)
{
  _QWORD *v6; // x0
  _QWORD *v7; // x19
  int v8; // w9
  int v9; // w8

  v6 = off_1007E9E20(0x40u);
  v7 = v6;
  if ( v6 )
  {
    *((_OWORD *)v6 + 2) = 0u;
    *((_OWORD *)v6 + 3) = 0u;
    *(_OWORD *)v6 = 0u;
    *((_OWORD *)v6 + 1) = 0u;
    *((_DWORD *)v6 + 6) = 8;
    *((double *)v6 + 6) = a3;
    if ( a3 > -2147483650.0 )
      v8 = (int)a3;
    else
      v8 = 0x80000000;
    if ( a3 < 2147483650.0 )
      v9 = v8;
    else
      v9 = 0x7FFFFFFF;
    *((_DWORD *)v6 + 10) = v9;
  }
  if ( !(unsigned int)sub_1003943A0(a1, a2, v6, 0) )
  {
    cJSON_Delete(v7);
    return 0;
  }
  return v7;
}
