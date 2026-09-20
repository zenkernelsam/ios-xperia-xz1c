// _endpoint_add_peer @ 0x10039ca24
__int64 __fastcall endpoint_add_peer(__int64 a1, _QWORD *a2, _QWORD *a3)
{
  __int64 v3; // x20
  int v6; // w8
  unsigned int v7; // w9
  __int64 v8; // x8
  __int64 v9; // x9
  _OWORD *v13; // x22
  __int128 v14; // q1
  __int128 v15; // q1
  bool v16; // zf
  bool v17; // zf
  __int128 v19; // q1

  v3 = 0xFFFFFFFFLL;
  if ( a1 && a2 )
  {
    v6 = *(_DWORD *)(a1 + 263680);
    if ( (unsigned int)v6 >= 0x40 )
      v7 = 64;
    else
      v7 = *(_DWORD *)(a1 + 263680);
    if ( v6 <= 0 )
      v3 = 0;
    else
      v3 = v7;
    if ( (_DWORD)v3 )
    {
      v8 = 0;
      v9 = a1;
      do
      {
        if ( *(_QWORD *)v9 == *a2
          && *(_QWORD *)(v9 + 8) == a2[1]
          && *(_QWORD *)(v9 + 16) == a2[2]
          && *(_QWORD *)(v9 + 24) == a2[3] )
        {
          if ( a3 )
          {
            v16 = *(_QWORD *)(v9 + 32) == *a3 && *(_QWORD *)(v9 + 40) == a3[1];
            v17 = v16 && *(_QWORD *)(v9 + 48) == a3[2];
            if ( !v17 || *(_QWORD *)(v9 + 56) != a3[3] )
            {
              v19 = *((_OWORD *)a3 + 1);
              *(_OWORD *)(v9 + 32) = *(_OWORD *)a3;
              *(_OWORD *)(v9 + 48) = v19;
              *(_OWORD *)(v9 + 64) = 0u;
              *(_OWORD *)(v9 + 80) = 0u;
              *(_BYTE *)(v9 + 96) = 0;
            }
          }
          return v8;
        }
        ++v8;
        v9 += 4120;
      }
      while ( v3 != v8 );
      if ( (unsigned int)v3 <= 0x3F )
        goto LABEL_24;
      return 0xFFFFFFFFLL;
    }
    else
    {
LABEL_24:
      *(_DWORD *)(a1 + 263680) = v3 + 1;
      v13 = (_OWORD *)(a1 + 4120LL * (unsigned int)v3);
      bzero(v13, 0x1018u);
      v14 = *((_OWORD *)a2 + 1);
      *v13 = *(_OWORD *)a2;
      v13[1] = v14;
      if ( a3 )
      {
        v15 = *((_OWORD *)a3 + 1);
        v13[2] = *(_OWORD *)a3;
        v13[3] = v15;
      }
      *((_DWORD *)v13 + 987) = -1;
    }
  }
  return v3;
}
