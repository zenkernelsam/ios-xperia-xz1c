// -[DLWHysteriaId initWithStreamId:sessionId:datagram:] @ 0x10019b69c size=0x60
DLWHysteriaId *__cdecl -[DLWHysteriaId initWithStreamId:sessionId:datagram:](
        DLWHysteriaId *self,
        SEL a2,
        signed __int64 a3,
        unsigned int a4,
        bool a5)
{
  DLWHysteriaId *result; // x0
  objc_super v9; // [xsp+0h] [xbp-30h] BYREF

  v9.receiver = self;
  v9.super_class = (Class)&OBJC_CLASS___DLWHysteriaId;
  result = -[DLWHysteriaId init](&v9, "init");
  if ( result )
  {
    result->sessionId = a4;
    result->pstreamId = a3;
    result->datagram = a5;
  }
  return result;
}