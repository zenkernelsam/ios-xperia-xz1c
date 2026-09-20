// -[DLWScriptStream pendingProxyDataLengthForWrite] @ 0x10011ddb4
unsigned __int64 __cdecl -[DLWScriptStream pendingProxyDataLengthForWrite](DLWScriptStream *self, SEL a2)
{
  NSUInteger v3; // x20
  NSUInteger v4; // x0

  v3 = -[NSMutableData length](self->_scriptData, "length");
  v4 = -[NSMutableData length](self->_pendingData, "length");
  if ( v4 + v3 >= 0x1000 )
    return 4096;
  else
    return v4 + v3;
}
