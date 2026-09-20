// -[DLWKcpSalsa20BlockCrypt decrypt:length:] @ 0x1003f3174
unsigned __int64 __cdecl -[DLWKcpSalsa20BlockCrypt decrypt:length:](
        DLWKcpSalsa20BlockCrypt *self,
        SEL a2,
        void *a3,
        unsigned __int64 a4)
{
  if ( a4 >= 8 )
    crypto_stream_salsa20_xor((char *)a3 + 8, (char *)a3 + 8, a4 - 8, a3, self->key);
  return a4;
}
