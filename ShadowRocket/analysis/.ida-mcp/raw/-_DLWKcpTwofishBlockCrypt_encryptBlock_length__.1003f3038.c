// -[DLWKcpTwofishBlockCrypt encryptBlock:length:] @ 0x1003f3038
unsigned __int64 __cdecl -[DLWKcpTwofishBlockCrypt encryptBlock:length:](
        DLWKcpTwofishBlockCrypt *self,
        SEL a2,
        void *a3,
        unsigned __int64 a4)
{
  Twofish_encrypt(&self->key, a3);
  return a4;
}
