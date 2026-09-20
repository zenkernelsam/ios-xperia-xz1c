// _ngtcp2_conn_get_expiry2 @ 0x100476c04
unsigned __int64 __fastcall ngtcp2_conn_get_expiry2(__int64 a1)
{
  __int64 v2; // x8
  unsigned __int64 v3; // x9
  unsigned __int64 v4; // x10
  unsigned __int64 v5; // x21
  unsigned __int64 v6; // x22
  unsigned __int64 v7; // x20
  unsigned __int64 v8; // x0
  int v9; // w9
  unsigned __int64 v10; // x8
  __int64 v11; // x10
  bool v12; // cf
  unsigned __int64 v13; // x9
  __int64 v14; // x10
  unsigned __int64 v15; // x10
  unsigned __int64 v16; // x20
  unsigned __int64 idle_expiry; // x0
  unsigned __int64 v18; // x8

  if ( (*(_WORD *)(a1 + 2024) & 0x100) != 0 || (v2 = *(_QWORD *)(a1 + 1944), v2 == -1) )
  {
    v5 = -1;
  }
  else
  {
    v3 = *(_QWORD *)(a1 + 7208);
    v4 = *(_QWORD *)(a1 + 8232) >> 3;
    if ( v4 <= 1 )
      v4 = 1;
    if ( v3 >= v4 )
      v3 = v4;
    v5 = v3 + v2;
  }
  v6 = *(_QWORD *)(a1 + 8272);
  v7 = ngtcp2_conn_internal_expiry(a1);
  v8 = ngtcp2_conn_lost_pkt_expiry(a1);
  v9 = *(_DWORD *)(a1 + 9984);
  if ( (v9 & 0x140) == 0x100 )
  {
    v10 = *(_QWORD *)(a1 + 8072);
    if ( v10 != -1 )
    {
      v11 = *(_QWORD *)(a1 + 8080);
      v12 = __CFADD__(v11, v10);
      v10 += v11;
      if ( v12 )
        v10 = -1;
      if ( v11 == -1 )
        v10 = -1;
    }
    if ( (v9 & 1) == 0 )
      goto LABEL_22;
  }
  else
  {
    v10 = -1;
    if ( (v9 & 1) == 0 )
      goto LABEL_22;
  }
  if ( *(_QWORD *)(a1 + 976) && *(_QWORD *)(a1 + 952) )
  {
    v13 = -1;
    goto LABEL_26;
  }
LABEL_22:
  v13 = *(_QWORD *)(a1 + 6824);
  if ( v13 != -1 )
  {
    v14 = *(_QWORD *)(a1 + 6728);
    v12 = __CFADD__(v13, v14);
    v13 += v14;
    if ( v12 )
      v13 = -1;
  }
LABEL_26:
  if ( v6 >= v5 )
    v15 = v5;
  else
    v15 = v6;
  if ( v15 >= v7 )
    v15 = v7;
  if ( v15 >= v8 )
    v15 = v8;
  if ( v15 < v10 )
    v10 = v15;
  if ( v10 >= v13 )
    v16 = v13;
  else
    v16 = v10;
  idle_expiry = ngtcp2_conn_get_idle_expiry(a1);
  if ( v16 >= idle_expiry )
    v18 = idle_expiry;
  else
    v18 = v16;
  if ( v18 >= *(_QWORD *)(a1 + 6016) )
    return *(_QWORD *)(a1 + 6016);
  else
    return v18;
}
