// _magicsock_set_self_endpoints @ 0x1003a059c
__int64 __fastcall magicsock_set_self_endpoints(__int64 result, __int128 *a2, int a3)
{
  __int64 v3; // x19
  _QWORD *v4; // x20
  __int64 v5; // x9
  int v6; // w11
  __int64 v7; // x11
  __int128 v8; // q0
  __int128 v9; // q1
  __int128 v10; // q3
  __int128 v11; // q0
  __int128 v12; // q1
  __int128 v13; // q2
  __int64 (__fastcall *v14)(_QWORD, __int64); // x8
  char __str[96]; // [xsp+8h] [xbp-88h] BYREF

  if ( result )
  {
    v3 = result;
    *(_DWORD *)(result + 264816) = 0;
    if ( a2 )
    {
      if ( a3 >= 1 )
      {
        v4 = (_QWORD *)(result + 586096);
        v5 = (unsigned int)a3;
        do
        {
          v6 = *(_DWORD *)(result + 264816);
          if ( v6 >= 8 )
            break;
          if ( *((_BYTE *)a2 + 112) == 1 && (unsigned int)(*(_DWORD *)a2 - 1) <= 1 )
          {
            *(_DWORD *)(result + 264816) = v6 + 1;
            v7 = result + 263856 + 120LL * v6;
            v8 = *a2;
            v9 = a2[1];
            v10 = a2[3];
            *(_OWORD *)(v7 + 32) = a2[2];
            *(_OWORD *)(v7 + 48) = v10;
            *(_OWORD *)v7 = v8;
            *(_OWORD *)(v7 + 16) = v9;
            v11 = a2[4];
            v12 = a2[5];
            v13 = a2[6];
            *(_QWORD *)(v7 + 112) = *((_QWORD *)a2 + 14);
            *(_OWORD *)(v7 + 80) = v12;
            *(_OWORD *)(v7 + 96) = v13;
            *(_OWORD *)(v7 + 64) = v11;
          }
          a2 = (__int128 *)((char *)a2 + 120);
          --v5;
        }
        while ( v5 );
        if ( *(_QWORD *)(result + 586160) )
        {
          v14 = *(__int64 (__fastcall **)(_QWORD, __int64))(result + 586168);
          if ( !v14 || (result = v14(*v4, 2), (result & 1) != 0) )
          {
            snprintf(__str, 0x60u, "magicsock: self direct endpoints => %d", *(_DWORD *)(v3 + 264816));
            return (*(__int64 (__fastcall **)(_QWORD, __int64, char *))(v3 + 586160))(*v4, 2, __str);
          }
        }
      }
    }
  }
  return result;
}
