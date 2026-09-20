// -[DLWScriptStream appendScriptPendingData:] @ 0x100118774
void __cdecl -[DLWScriptStream appendScriptPendingData:](DLWScriptStream *self, SEL a2, id a3)
{
  NSMutableData *scriptData; // x0
  NSMutableData *v5; // x0
  NSMutableData *v6; // x8

  scriptData = self->_scriptData;
  if ( scriptData )
  {
    -[NSMutableData appendData:](scriptData, "appendData:", a3);
  }
  else
  {
    v5 = (NSMutableData *)objc_msgSend(a3, "mutableCopy");
    v6 = self->_scriptData;
    self->_scriptData = v5;
    objc_release(v6);
  }
}
