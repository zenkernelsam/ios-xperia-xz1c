// -[DLWScriptStream appendPendingData:] @ 0x1001185f0
void __cdecl -[DLWScriptStream appendPendingData:](DLWScriptStream *self, SEL a2, id a3)
{
  NSMutableData *pendingData; // x0
  NSMutableData *v5; // x0
  NSMutableData *v6; // x8

  pendingData = self->_pendingData;
  if ( pendingData )
  {
    -[NSMutableData appendData:](pendingData, "appendData:", a3);
  }
  else
  {
    v5 = (NSMutableData *)objc_msgSend(a3, "mutableCopy");
    v6 = self->_pendingData;
    self->_pendingData = v5;
    objc_release(v6);
  }
}
