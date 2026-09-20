// -[DLWKcpXTeaBlockCrypt encryptBlock:length:] @ 0x1003f2ec8
unsigned __int64 __cdecl -[DLWKcpXTeaBlockCrypt encryptBlock:length:](
        DLWKcpXTeaBlockCrypt *self,
        SEL a2,
        void *a3,
        unsigned __int64 a4)
{
  unsigned int v4; // w9
  unsigned int v5; // w8
  unsigned int *v6; // x10
  unsigned __int64 v7; // x11

  v4 = bswap32(*(_DWORD *)a3);
  v5 = bswap32(*((_DWORD *)a3 + 1));
  v6 = &self->table[1];
  v7 = -2;
  do
  {
    v4 += (((16 * v5) ^ (v5 >> 5)) + v5) ^ *(v6 - 1);
    v5 += (((16 * v4) ^ (v4 >> 5)) + v4) ^ *v6;
    v7 += 2LL;
    v6 += 2;
  }
  while ( v7 < 0x3E );
  *(_DWORD *)a3 = bswap32(v4);
  *((_DWORD *)a3 + 1) = bswap32(v5);
  return a4;
}
