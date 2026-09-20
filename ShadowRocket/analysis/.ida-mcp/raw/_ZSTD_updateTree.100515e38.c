// _ZSTD_updateTree @ 0x100515e38
__int64 __fastcall ZSTD_updateTree(__int64 result, int a2, __int64 a3)
{
  __int64 v3; // x20
  __int64 v4; // x23
  __int64 v5; // x21
  unsigned int v6; // w24
  __int64 v8; // x22

  v3 = result;
  v4 = *(_QWORD *)(result + 8);
  v5 = (unsigned int)(a2 - v4);
  v6 = *(_DWORD *)(result + 44);
  if ( v6 < (unsigned int)v5 )
  {
    v8 = *(unsigned int *)(result + 272);
    do
    {
      result = sub_100517934(v3, v4 + v6, a3, v5, v8, 0);
      v6 += result;
    }
    while ( v6 < (unsigned int)v5 );
  }
  *(_DWORD *)(v3 + 44) = v5;
  return result;
}
