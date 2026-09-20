// -[DLWKcpTeaBlockCrypt decryptBlock:length:] @ 0x1003f2bdc
unsigned __int64 __cdecl -[DLWKcpTeaBlockCrypt decryptBlock:length:](
        DLWKcpTeaBlockCrypt *self,
        SEL a2,
        void *a3,
        unsigned __int64 a4)
{
  unsigned int v7; // w24
  unsigned int v8; // w25
  NSData *v9; // x22
  unsigned int *v10; // x23
  unsigned int v11; // w22
  unsigned int v12; // w26
  unsigned int v13; // w23
  unsigned int v14; // w27
  unsigned int v15; // w0
  unsigned int v16; // w8
  unsigned int v17; // w9
  unsigned int v18; // w10
  unsigned int v19; // w11
  unsigned int v20; // w12
  int v21; // w13

  v7 = bswap32(*(_DWORD *)a3);
  v8 = bswap32(*((_DWORD *)a3 + 1));
  v9 = objc_retainAutoreleasedReturnValue(-[DLWKcpBlockCrypt derivedKey](self, "derivedKey"));
  v10 = -[NSData bytes](objc_retainAutorelease(v9), "bytes");
  objc_release(v9);
  v11 = *v10;
  v12 = v10[1];
  v14 = v10[2];
  v13 = v10[3];
  v15 = -[DLWKcpTeaBlockCrypt rounds](self, "rounds");
  if ( v15 >= 2 )
  {
    v16 = bswap32(v11);
    v17 = bswap32(v12);
    v18 = bswap32(v14);
    v19 = bswap32(v13);
    v20 = v15 >> 1;
    v21 = -1640531527 * (v15 >> 1);
    do
    {
      v8 -= (v18 + 16 * v7) ^ (v7 + v21) ^ (v19 + (v7 >> 5));
      v7 -= (v16 + 16 * v8) ^ (v21 + v8) ^ (v17 + (v8 >> 5));
      v21 += 1640531527;
      --v20;
    }
    while ( v20 );
  }
  *(_DWORD *)a3 = bswap32(v7);
  *((_DWORD *)a3 + 1) = bswap32(v8);
  return a4;
}
