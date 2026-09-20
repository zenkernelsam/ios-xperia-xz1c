// -[DLWKcpXTeaBlockCrypt decryptBlock:length:] @ 0x1003f2f38
unsigned __int64 __cdecl -[DLWKcpXTeaBlockCrypt decryptBlock:length:](
        DLWKcpXTeaBlockCrypt *self,
        SEL a2,
        void *a3,
        unsigned __int64 a4)
{
  unsigned int v4; // w8
  unsigned int v5; // w9
  unsigned int *v6; // x10
  unsigned __int64 i; // x11

  v4 = bswap32(*(_DWORD *)a3);
  v5 = bswap32(*((_DWORD *)a3 + 1));
  v6 = &self->table[63];
  for ( i = 66; i > 2; i -= 2LL )
  {
    v5 -= (((16 * v4) ^ (v4 >> 5)) + v4) ^ *v6;
    v4 -= (((16 * v5) ^ (v5 >> 5)) + v5) ^ *(v6 - 1);
    v6 -= 2;
  }
  *(_DWORD *)a3 = bswap32(v4);
  *((_DWORD *)a3 + 1) = bswap32(v5);
  return a4;
}
