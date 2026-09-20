// -[DLWKcpTwofishBlockCrypt decryptBlock:length:] @ 0x1003f306c
unsigned __int64 __cdecl -[DLWKcpTwofishBlockCrypt decryptBlock:length:](
        DLWKcpTwofishBlockCrypt *self,
        SEL a2,
        void *a3,
        unsigned __int64 a4)
{
  Twofish_decrypt(&self->key, a3);
  return a4;
}
