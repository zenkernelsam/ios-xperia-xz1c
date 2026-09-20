// -[DLWTestStream pendingData] @ 0x100053b60
NSData *__cdecl -[DLWTestStream pendingData](DLWTestStream *self, SEL a2)
{
  NSData *pendingData; // x0
  NSData *v4; // x0
  NSData *v5; // x8

  pendingData = self->_pendingData;
  if ( !pendingData )
  {
    v4 = (NSData *)objc_retainAutoreleasedReturnValue(-[DLWTestStream generateRequestData](self, "generateRequestData"));
    v5 = self->_pendingData;
    self->_pendingData = v4;
    objc_release(v5);
    pendingData = self->_pendingData;
  }
  return objc_retainAutoreleaseReturnValue(pendingData);
}
