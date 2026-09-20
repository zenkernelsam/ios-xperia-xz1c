// _obfs_init_crc32_table @ 0x1004a038c
void obfs_init_crc32_table()
{
  __int64 i; // x8
  int v1; // w11
  unsigned int v2; // w12

  if ( !dword_1008048B0[0] )
  {
    for ( i = 0; i != 256; ++i )
    {
      v1 = 8;
      v2 = i;
      do
      {
        if ( (v2 & 1) != 0 )
          v2 = (v2 >> 1) ^ 0xEDB88320;
        else
          v2 >>= 1;
        --v1;
      }
      while ( v1 );
      dword_1008048B0[i] = v2;
    }
  }
}
