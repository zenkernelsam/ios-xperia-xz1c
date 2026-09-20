// _magicsock_apply_netmap @ 0x1003a0b28
__int64 __fastcall magicsock_apply_netmap(__int64 result, __int64 a2)
{
  __int64 v3; // x19
  __int64 v4; // x24
  __int64 v5; // x26
  __int64 v6; // x23
  __int64 v7; // x25
  int v8; // w8
  __int64 v9; // x8
  __int128 v10; // q1
  __int128 v11; // q1
  __int64 v12; // x21
  __int64 v13; // x28
  __int64 v14; // x22
  __int64 v15; // x21
  __int64 v16; // x22
  __int64 v17; // x20
  bool v18; // zf
  bool v19; // zf
  bool v20; // zf
  __int64 v21; // x8
  __int64 v22; // x10
  bool v23; // zf
  bool v24; // zf
  bool v26; // zf
  bool v27; // zf
  __int64 v29; // [xsp+8h] [xbp-58h]

  if ( result && a2 )
  {
    v3 = result;
    v4 = result + 263824;
    *(_WORD *)(result + 264820) = *(_WORD *)(a2 + 432);
    *(_WORD *)(result + 520472) = *(_WORD *)(a2 + 437);
    *(_DWORD *)(result + 265484) = 0;
    if ( *(int *)(a2 + 62904) >= 1 )
    {
      v5 = 0;
      v29 = result + 264956;
      v6 = a2 + 1292;
      do
      {
        v7 = a2 + 440 + 976 * v5;
        if ( *(_BYTE *)(v7 + 948) == 1 )
        {
          v8 = *(_DWORD *)(v4 + 1660);
          if ( v8 <= 7 )
          {
            *(_DWORD *)(v4 + 1660) = v8 + 1;
            v9 = v29 + 66LL * v8;
            v10 = *(_OWORD *)(v7 + 88);
            *(_OWORD *)v9 = *(_OWORD *)(v7 + 72);
            *(_OWORD *)(v9 + 16) = v10;
            v11 = *(_OWORD *)(v7 + 120);
            *(_OWORD *)(v9 + 32) = *(_OWORD *)(v7 + 104);
            *(_OWORD *)(v9 + 48) = v11;
            *(_WORD *)(v9 + 64) = *(_WORD *)(v7 + 936);
          }
        }
        magicsock_set_peer(v3, (_QWORD *)(v7 + 72), (_QWORD *)(v7 + 104), *(unsigned __int16 *)(v7 + 936));
        result = endpoint_get_peer(*(_QWORD *)v4, (_QWORD *)(v7 + 72));
        if ( result )
        {
          v12 = result;
          *(_BYTE *)(result + 4116) = *(_DWORD *)(v7 + 944) > 0x78u;
          if ( *(int *)(v7 + 932) >= 1 )
          {
            v13 = 0;
            v14 = v6;
            do
            {
              if ( *(_BYTE *)(v14 + 18) == 1 )
                result = endpoint_add_ipv6(v12, v14, *(unsigned __int16 *)(v14 + 16), 0);
              else
                result = endpoint_add_ipv4(v12, (_DWORD *)(v14 + 12), *(unsigned __int16 *)(v14 + 16));
              ++v13;
              v14 += 20;
            }
            while ( v13 < *(int *)(v7 + 932) );
          }
        }
        ++v5;
        v6 += 976;
      }
      while ( v5 < *(int *)(a2 + 62904) );
    }
    v15 = 0;
    v16 = v3 + 265488;
    while ( 1 )
    {
      v17 = v16 + 496 * v15;
      if ( *(_BYTE *)v17 == 1 )
      {
        result = endpoint_get_peer(*(_QWORD *)v4, (_QWORD *)(v17 + 8));
        if ( (*(_BYTE *)(v3 + 520472) & 1) != 0 || !result )
          goto LABEL_58;
        v18 = *(_QWORD *)(v17 + 40) == *(_QWORD *)(result + 32) && *(_QWORD *)(v17 + 48) == *(_QWORD *)(result + 40);
        v19 = v18 && *(_QWORD *)(v17 + 56) == *(_QWORD *)(result + 48);
        v20 = v19 && *(_QWORD *)(v17 + 64) == *(_QWORD *)(result + 56);
        if ( !v20 || *(_BYTE *)(result + 4116) != 1 )
          goto LABEL_58;
        if ( *(_BYTE *)(v17 + 1) == 1 )
          break;
      }
LABEL_59:
      if ( ++v15 == 512 )
        return result;
    }
    v21 = *(unsigned int *)(v4 + 1660);
    if ( (int)v21 >= 1 )
    {
      v22 = v4 + 1132;
      do
      {
        if ( *(unsigned __int16 *)(v22 + 64) == *(unsigned __int16 *)(v17 + 136) )
        {
          v23 = *(_QWORD *)v22 == *(_QWORD *)(v17 + 72) && *(_QWORD *)(v22 + 8) == *(_QWORD *)(v17 + 80);
          v24 = v23 && *(_QWORD *)(v22 + 16) == *(_QWORD *)(v17 + 88);
          if ( v24 && *(_QWORD *)(v22 + 24) == *(_QWORD *)(v17 + 96) )
          {
            result = *(_QWORD *)(v17 + 128);
            v26 = *(_QWORD *)(v22 + 32) == *(_QWORD *)(v17 + 104) && *(_QWORD *)(v22 + 40) == *(_QWORD *)(v17 + 112);
            v27 = v26 && *(_QWORD *)(v22 + 48) == *(_QWORD *)(v17 + 120);
            if ( v27 && *(_QWORD *)(v22 + 56) == result )
              goto LABEL_59;
          }
        }
        v22 += 66;
      }
      while ( --v21 );
    }
LABEL_58:
    sub_1003A0DE8(v3, v16 + 496 * v15);
    result = sub_1003A0E90(v3, v16 + 496 * v15);
    goto LABEL_59;
  }
  return result;
}
