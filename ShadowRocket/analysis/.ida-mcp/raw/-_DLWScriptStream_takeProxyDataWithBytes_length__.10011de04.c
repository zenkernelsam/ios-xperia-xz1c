// -[DLWScriptStream takeProxyDataWithBytes:length:] @ 0x10011de04
unsigned __int64 __cdecl -[DLWScriptStream takeProxyDataWithBytes:length:](
        DLWScriptStream *self,
        SEL a2,
        void *a3,
        unsigned __int64 a4)
{
  unsigned __int64 v7; // x0
  size_t v8; // x19
  NSUInteger v9; // x8
  NSMutableData *scriptData; // x0
  NSUInteger v11; // x0
  NSUInteger v12; // x8
  NSMutableData *pendingData; // x0

  if ( -[NSMutableData length](self->_scriptData, "length") )
  {
    v7 = -[NSMutableData length](self->_scriptData, "length");
    if ( v7 >= a4 )
      v8 = a4;
    else
      v8 = v7;
    memcpy(a3, -[NSMutableData bytes](self->_scriptData, "bytes"), v8);
    v9 = -[NSMutableData length](self->_scriptData, "length");
    scriptData = self->_scriptData;
    if ( v8 == v9 )
    {
      self->_scriptData = 0;
      objc_release(scriptData);
    }
    else
    {
      -[NSMutableData replaceBytesInRange:withBytes:length:](
        scriptData,
        "replaceBytesInRange:withBytes:length:",
        0,
        v8,
        0,
        0);
    }
    a4 -= v8;
    if ( !a4 )
      return v8;
  }
  else
  {
    v8 = 0;
    if ( !a4 )
      return v8;
  }
  if ( -[NSMutableData length](self->_pendingData, "length") )
  {
    v11 = -[NSMutableData length](self->_pendingData, "length");
    if ( v11 < a4 )
      a4 = v11;
    memcpy((char *)a3 + v8, -[NSMutableData bytes](self->_pendingData, "bytes"), a4);
    v12 = -[NSMutableData length](self->_pendingData, "length");
    pendingData = self->_pendingData;
    if ( a4 == v12 )
    {
      self->_pendingData = 0;
      objc_release(pendingData);
    }
    else
    {
      -[NSMutableData replaceBytesInRange:withBytes:length:](
        pendingData,
        "replaceBytesInRange:withBytes:length:",
        0,
        a4,
        0,
        0);
    }
    v8 += a4;
  }
  return v8;
}
