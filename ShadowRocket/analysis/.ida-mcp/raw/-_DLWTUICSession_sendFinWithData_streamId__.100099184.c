// -[DLWTUICSession sendFinWithData:streamId:] @ 0x100099184 size=0x20
bool __cdecl -[DLWTUICSession sendFinWithData:streamId:](DLWTUICSession *self, SEL a2, id a3, signed __int64 a4)
{
  return -[DLWTUICSession sendData:streamId:flags:](self, "sendData:streamId:flags:", a3, a4, 2) > 0;
}