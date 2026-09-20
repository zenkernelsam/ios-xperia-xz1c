// -[DLWTUICSession sendFinWithBytes:length:streamId:] @ 0x1000991a4 size=0x20
bool __cdecl -[DLWTUICSession sendFinWithBytes:length:streamId:](
        DLWTUICSession *self,
        SEL a2,
        const void *a3,
        unsigned __int64 a4,
        signed __int64 a5)
{
  return -[DLWTUICSession sendBytes:length:streamId:flags:](self, "sendBytes:length:streamId:flags:", a3, a4, a5, 2) > 0;
}