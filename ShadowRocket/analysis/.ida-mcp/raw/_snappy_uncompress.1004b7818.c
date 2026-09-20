// _snappy_uncompress @ 0x1004b7818
__int64 __fastcall snappy_uncompress(snappy *a1, const char *a2, __int64 a3, unsigned __int64 *a4)
{
  char *v8; // x3
  unsigned __int64 v10; // [xsp+8h] [xbp-28h] BYREF

  if ( !(unsigned int)snappy::GetUncompressedLength(a1, (__int64)a2, &v10, a4) )
    return 1;
  if ( *a4 < v10 )
    return 2;
  if ( !(unsigned int)snappy::RawUncompress(a1, a2, a3, v8) )
    return 1;
  *a4 = v10;
  return 0;
}
