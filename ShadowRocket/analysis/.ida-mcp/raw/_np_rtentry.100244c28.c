// _np_rtentry @ 0x100244c28
void __fastcall np_rtentry(void *a1, __int64 a2)
{
  id v3; // x0
  void *v4; // x19
  _BYTE *v5; // x22
  int v6; // w21
  __int64 v7; // x8
  unsigned int v8; // w21
  __int64 v9; // x12
  _BYTE *v10; // x11
  __int128 v11; // q0
  __int64 v12; // x4
  __int64 v13; // x4
  unsigned int v14; // w0
  __int64 v15; // x8
  const char *v16; // [xsp+0h] [xbp-2A0h]
  _OWORD v17[16]; // [xsp+20h] [xbp-280h] BYREF
  _OWORD v18[16]; // [xsp+120h] [xbp-180h] BYREF
  _QWORD v19[2]; // [xsp+228h] [xbp-78h]
  unsigned __int8 *v20; // [xsp+238h] [xbp-68h]

  v3 = objc_retain(a1);
  v4 = v3;
  v5 = (_BYTE *)(a2 + 92);
  v6 = *(unsigned __int8 *)(a2 + 93);
  if ( dword_1008018D8 != v6 )
  {
    print_family(v3, *(unsigned __int8 *)(a2 + 93));
    print_rthdr(v4, v6);
    dword_1008018D8 = v6;
  }
  v7 = 0;
  v8 = *(_DWORD *)(a2 + 12);
  do
  {
    if ( ((v8 >> v7) & 1) != 0 )
    {
      v9 = (((unsigned __int8)*v5 - 1) & 0xFFFFFFFC) + 4LL;
      if ( !*v5 )
        v9 = 4;
      v10 = v5;
      v5 += v9;
    }
    else
    {
      v10 = 0;
    }
    v19[v7++] = v10;
  }
  while ( v7 != 8 );
  v11 = 0u;
  memset(v18, 0, sizeof(v18));
  if ( (v8 & 1) != 0 )
  {
    __memcpy_chk(v18, v19[0], *(unsigned __int8 *)v19[0], 256);
    v11 = 0u;
  }
  v17[14] = v11;
  v17[15] = v11;
  v17[12] = v11;
  v17[13] = v11;
  v17[10] = v11;
  v17[11] = v11;
  v17[8] = v11;
  v17[9] = v11;
  v17[6] = v11;
  v17[7] = v11;
  v17[4] = v11;
  v17[5] = v11;
  v17[2] = v11;
  v17[3] = v11;
  v17[0] = v11;
  v17[1] = v11;
  if ( (v8 & 4) != 0 )
    __memcpy_chk(v17, v20, *v20, 256);
  if ( BYTE1(v18[0]) == 30 )
    v12 = 39;
  else
    v12 = 18;
  print_sockaddr(v4, v18, v17, *(unsigned int *)(a2 + 8), v12);
  if ( BYTE1(v18[0]) == 30 )
    v13 = 31;
  else
    v13 = 18;
  print_sockaddr(v4, v19[1], 0, 4, v13);
  print_flags(v4, *(unsigned int *)(a2 + 8), "%-10.10s ", v16);
  v14 = *(unsigned __int16 *)(a2 + 4);
  if ( v14 != 0xFFFF )
    if_indextoname(v14, byte_1008018DC);
  v15 = 7;
  if ( BYTE1(v18[0]) == 30 )
    v15 = 8;
  objc_msgSend(v4, "appendFormat:", CFSTR("%*.*s"), v15, v15, byte_1008018DC);
  objc_msgSend(v4, "appendFormat:", CFSTR("\n"));
  objc_release(v4);
}
