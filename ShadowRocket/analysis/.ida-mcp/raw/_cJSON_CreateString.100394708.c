// _cJSON_CreateString @ 0x100394708
_QWORD *__fastcall cJSON_CreateString(__int64 a1)
{
  _QWORD *v2; // x0
  _QWORD *v3; // x19
  __int64 v4; // x0

  v2 = off_1007E9E20(0x40u);
  v3 = v2;
  if ( v2 )
  {
    *((_OWORD *)v2 + 2) = 0u;
    *((_OWORD *)v2 + 3) = 0u;
    *(_OWORD *)v2 = 0u;
    *((_OWORD *)v2 + 1) = 0u;
    *((_DWORD *)v2 + 6) = 16;
    v4 = sub_100393484(a1);
    v3[4] = v4;
    if ( !v4 )
    {
      cJSON_Delete(v3);
      return 0;
    }
  }
  return v3;
}
