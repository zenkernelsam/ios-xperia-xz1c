// -[DLWHysteriaBackend initWithServer:delegate:] @ 0x1001481c8 size=0x5c
DLWHysteriaBackend *__cdecl -[DLWHysteriaBackend initWithServer:delegate:](
        DLWHysteriaBackend *self,
        SEL a2,
        id a3,
        id a4)
{
  DLWHysteriaBackend *result; // x0
  unsigned int v5; // w9
  unsigned int v6; // w9
  objc_super v7; // [xsp+0h] [xbp-10h] BYREF

  v7.receiver = self;
  v7.super_class = (Class)&OBJC_CLASS___DLWHysteriaBackend;
  result = -[DLWBackend initWithServer:delegate:](&v7, "initWithServer:delegate:", a3, a4);
  if ( result )
  {
    do
    {
      v5 = __ldxr((unsigned int *)&dword_100801710);
      v6 = v5 + 1;
    }
    while ( __stxr(v6, (unsigned int *)&dword_100801710) );
    result->sessionId = v6;
  }
  return result;
}