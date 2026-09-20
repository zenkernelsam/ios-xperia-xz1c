// -[DLWKcpXorBlockCrypt encrypt:length:] @ 0x1003f32bc
unsigned __int64 __cdecl -[DLWKcpXorBlockCrypt encrypt:length:](
        DLWKcpXorBlockCrypt *self,
        SEL a2,
        void *a3,
        unsigned __int64 a4)
{
  char *v6; // x21
  __int64 v8; // [xsp+0h] [xbp-30h] BYREF

  v6 = (char *)&v8 - ((a4 + 15) & 0xFFFFFFFFFFFFFFF0LL);
  sub_1003F22C4(v6, a3, a4, self->xortbl, 2048);
  memcpy(a3, v6, a4);
  return a4;
}
