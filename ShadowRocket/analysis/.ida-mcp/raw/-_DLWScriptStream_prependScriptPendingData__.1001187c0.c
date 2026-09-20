// -[DLWScriptStream prependScriptPendingData:] @ 0x1001187c0
void __cdecl -[DLWScriptStream prependScriptPendingData:](DLWScriptStream *self, SEL a2, id a3)
{
  NSMutableData *scriptData; // x0
  NSMutableData *v5; // x0
  NSMutableData *v6; // x8

  scriptData = self->_scriptData;
  if ( scriptData )
  {
    -[NSMutableData prependData:](scriptData, "prependData:", a3);
  }
  else
  {
    v5 = (NSMutableData *)objc_msgSend(a3, "mutableCopy");
    v6 = self->_scriptData;
    self->_scriptData = v5;
    objc_release(v6);
  }
}
