// _disco_format_ping @ 0x10039c578
__int64 __fastcall disco_format_ping(__int64 a1, unsigned __int64 a2, __int64 *a3, __int128 *a4, int a5)
{
  __int64 v5; // x19
  __int64 v6; // x8
  __int64 v7; // x20
  __int64 v8; // x9
  __int64 v9; // x8
  __int128 v10; // q0

  v5 = 0;
  v6 = 46;
  if ( !a4 )
    v6 = 14;
  v7 = (unsigned int)a5;
  if ( a5 <= 0 )
    v8 = 0;
  else
    v8 = (unsigned int)a5;
  if ( v8 + v6 <= a2 )
  {
    *(_WORD *)a1 = 1;
    v9 = *a3;
    *(_DWORD *)(a1 + 10) = *((_DWORD *)a3 + 2);
    *(_QWORD *)(a1 + 2) = v9;
    if ( a4 )
    {
      v10 = *a4;
      *(_OWORD *)(a1 + 30) = a4[1];
      *(_OWORD *)(a1 + 14) = v10;
      v5 = 46;
    }
    else
    {
      v5 = 14;
    }
    if ( a5 >= 1 )
    {
      bzero((void *)(a1 + v5), (unsigned int)a5);
      v5 += v7;
    }
  }
  return v5;
}
