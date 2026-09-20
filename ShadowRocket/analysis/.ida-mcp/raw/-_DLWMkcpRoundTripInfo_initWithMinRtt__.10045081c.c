// -[DLWMkcpRoundTripInfo initWithMinRtt:] @ 0x10045081c
// local variable allocation has failed, the output may be wrong!
DLWMkcpRoundTripInfo *__cdecl -[DLWMkcpRoundTripInfo initWithMinRtt:](
        DLWMkcpRoundTripInfo *self,
        SEL a2,
        unsigned int a3)
{
  __int64 v3; // x19
  DLWMkcpRoundTripInfo *v4; // x0
  DLWMkcpRoundTripInfo *v5; // x20
  objc_super v7; // [xsp+0h] [xbp-20h] BYREF

  v3 = *(_QWORD *)&a3;
  v7.receiver = self;
  v7.super_class = (Class)&OBJC_CLASS___DLWMkcpRoundTripInfo;
  v4 = -[DLWMkcpRoundTripInfo init](&v7, "init");
  v5 = v4;
  if ( v4 )
  {
    -[DLWMkcpRoundTripInfo setRto:](v4, "setRto:", 100);
    -[DLWMkcpRoundTripInfo setMinRtt:](v5, "setMinRtt:", v3);
  }
  return v5;
}
