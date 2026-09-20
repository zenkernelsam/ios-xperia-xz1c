// _ZSTD_ldm_getTableSize @ 0x100514b64
__int64 __fastcall ZSTD_ldm_getTableSize(_DWORD *a1)
{
  unsigned int v1; // w8
  unsigned int v2; // w9
  __int64 v3; // x8

  v2 = a1[1];
  v1 = a1[2];
  if ( v1 >= v2 )
    LOBYTE(v1) = a1[1];
  v3 = (1LL << ((unsigned __int8)v2 - (unsigned __int8)v1)) + (8LL << v2);
  if ( *a1 == 1 )
    return v3;
  else
    return 0;
}
