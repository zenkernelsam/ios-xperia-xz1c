// _ngtcp2_conn_get_idle_expiry @ 0x100476e9c
__int64 __fastcall ngtcp2_conn_get_idle_expiry(__int64 a1)
{
  unsigned __int64 v1; // x8
  unsigned __int64 v2; // x9
  __int64 v3; // x9
  __int64 v4; // x9
  unsigned __int64 v6; // x11
  unsigned __int64 v7; // x9
  __int64 v8; // x9
  bool v9; // cf
  __int64 v10; // x8

  if ( (*(_BYTE *)(a1 + 9984) & 1) == 0 || !*(_QWORD *)(a1 + 976) )
  {
    v1 = *(_QWORD *)(a1 + 7176);
    if ( v1 )
      goto LABEL_11;
    return -1;
  }
  if ( !*(_QWORD *)(a1 + 952)
    || (v1 = *(_QWORD *)(*(_QWORD *)(a1 + 7312) + 240LL)) == 0
    || (v2 = *(_QWORD *)(a1 + 7176)) != 0 && v2 < v1 )
  {
    v1 = *(_QWORD *)(a1 + 7176);
    if ( !v1 )
      return -1;
  }
  if ( !*(_QWORD *)(a1 + 952) )
  {
LABEL_11:
    v3 = *(_QWORD *)(a1 + 712);
    goto LABEL_12;
  }
  v3 = a1 + 720;
LABEL_12:
  if ( *(_DWORD *)(v3 + 1568) == 2 )
  {
    v4 = *(_QWORD *)(a1 + 7312);
    if ( v4 )
      v4 = *(_QWORD *)(v4 + 272);
  }
  else
  {
    v4 = 0;
  }
  v6 = 4LL * *(_QWORD *)(a1 + 8240);
  if ( v6 <= 0xF4240 )
    v6 = 1000000;
  v7 = 3 * (*(_QWORD *)(a1 + 8232) + v4 + v6);
  if ( v1 <= v7 )
    v1 = v7;
  v8 = *(_QWORD *)(a1 + 9928);
  v9 = __CFADD__(v1, v8);
  v10 = v1 + v8;
  if ( v9 )
    return -1;
  else
    return v10;
}
