// -[DLWTUICMapItem initWithStreamId:sessionId:datagram:] @ 0x1000953e0 size=0x60
DLWTUICMapItem *__cdecl -[DLWTUICMapItem initWithStreamId:sessionId:datagram:](
        DLWTUICMapItem *self,
        SEL a2,
        signed __int64 a3,
        unsigned int a4,
        bool a5)
{
  DLWTUICMapItem *result; // x0
  objc_super v9; // [xsp+0h] [xbp-30h] BYREF

  v9.receiver = self;
  v9.super_class = (Class)&OBJC_CLASS___DLWTUICMapItem;
  result = -[DLWTUICMapItem init](&v9, "init");
  if ( result )
  {
    result->sessionId = a4;
    result->streamId = a3;
    result->datagram = a5;
  }
  return result;
}