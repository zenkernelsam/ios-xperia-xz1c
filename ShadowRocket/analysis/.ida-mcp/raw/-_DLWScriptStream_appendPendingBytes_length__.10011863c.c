// -[DLWScriptStream appendPendingBytes:length:] @ 0x10011863c
void __cdecl -[DLWScriptStream appendPendingBytes:length:](
        DLWScriptStream *self,
        SEL a2,
        const void *a3,
        unsigned __int64 a4)
{
  NSMutableData *pendingData; // x0
  NSMutableData *v6; // x0
  NSMutableData *v7; // x8

  pendingData = self->_pendingData;
  if ( pendingData )
  {
    -[NSMutableData appendBytes:length:](pendingData, "appendBytes:length:", a3, a4);
  }
  else
  {
    v6 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithBytes:length:](&OBJC_CLASS___NSMutableData, "dataWithBytes:length:", a3, a4));
    v7 = self->_pendingData;
    self->_pendingData = v6;
    objc_release(v7);
  }
}
