// _obfs_crc32 @ 0x1004a03e0
__int64 __fastcall obfs_crc32(char *a1, unsigned int a2)
{
  __int64 v2; // x8
  unsigned int v3; // w9
  char v4; // t1

  if ( !a2 )
    return 0;
  v2 = a2;
  v3 = -1;
  do
  {
    v4 = *a1++;
    v3 = dword_1008048B0[(unsigned __int8)(v4 ^ v3)] ^ (v3 >> 8);
    --v2;
  }
  while ( v2 );
  return ~v3;
}
