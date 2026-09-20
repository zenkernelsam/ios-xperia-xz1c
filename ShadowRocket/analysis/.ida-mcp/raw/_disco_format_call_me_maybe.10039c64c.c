// _disco_format_call_me_maybe @ 0x10039c64c
__int64 __fastcall disco_format_call_me_maybe(_WORD *a1, unsigned __int64 a2, __int128 *a3, _BYTE *a4, int a5)
{
  __int64 result; // x0
  __int64 v6; // x8
  _BYTE *v7; // x9
  __int128 v8; // t1

  if ( 18 * a5 + 2 > a2 )
    return 0;
  *a1 = 3;
  if ( a5 < 1 )
    return 2;
  v6 = (unsigned int)a5;
  v7 = (char *)a1 + 19;
  result = 18LL * (unsigned int)a5 + 2;
  do
  {
    v8 = *a3++;
    *(_OWORD *)(v7 - 17) = v8;
    *(v7 - 1) = a4[1];
    LOBYTE(v8) = *a4;
    a4 += 2;
    *v7 = v8;
    v7 += 18;
    --v6;
  }
  while ( v6 );
  return result;
}
