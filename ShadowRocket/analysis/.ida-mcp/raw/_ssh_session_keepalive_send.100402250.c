// _ssh_session_keepalive_send @ 0x100402250 size=0x13c
__int64 __fastcall ssh_session_keepalive_send(__int64 a1, _DWORD *a2)
{
  time_t v4; // x0
  __int64 v5; // x8
  time_t v6; // x22
  __int64 v7; // x20
  __int64 v8; // x0
  char *v9; // x0
  void *v10; // x23

  if ( !a1 )
    return 0xFFFFFFFFLL;
  v4 = time(0);
  v5 = *(unsigned int *)(a1 + 108);
  if ( !(_DWORD)v5 )
  {
    v7 = 0;
    if ( !a2 )
      return v7;
    goto LABEL_15;
  }
  v6 = v4;
  v5 += *(_QWORD *)(a1 + 112) - v4;
  if ( v5 >= 1 )
  {
    if ( a2 )
    {
      v7 = 0;
LABEL_15:
      *a2 = v5;
      return v7;
    }
    return 0;
  }
  v8 = sub_100402188(a1);
  if ( (_DWORD)v8 || (v8 = sub_1004020BC(a1), (_DWORD)v8) )
  {
    v7 = v8;
  }
  else
  {
    v9 = (char *)malloc(0x1Bu);
    if ( !v9 )
      return 4294967293LL;
    v10 = v9;
    *(_DWORD *)v9 = 80;
    v9[4] = 21;
    qmemcpy(v9 + 5, "keepalive@openssh.com", 21);
    v9[26] = *(_DWORD *)(a1 + 104) != 0;
    v7 = sub_100401CA4(a1, v9, 27);
    free(v10);
    if ( !(_DWORD)v7 )
    {
      *(_QWORD *)(a1 + 112) = v6;
      if ( a2 )
      {
        v7 = 0;
        LODWORD(v5) = *(_DWORD *)(a1 + 108);
        goto LABEL_15;
      }
      return 0;
    }
  }
  if ( a2 && (_DWORD)v7 == -2 )
  {
    LODWORD(v5) = 0;
    goto LABEL_15;
  }
  return v7;
}