// -[DLWScriptStream cancelPendingScriptEvaluation] @ 0x100117830
void __cdecl -[DLWScriptStream cancelPendingScriptEvaluation](DLWScriptStream *self, SEL a2)
{
  DLWScriptMessage *v3; // x19
  DLWScriptMessage *pendingMessage; // x0
  id scriptBlock; // x0

  v3 = objc_retain(self->_pendingMessage);
  pendingMessage = self->_pendingMessage;
  self->_pendingMessage = 0;
  objc_release(pendingMessage);
  scriptBlock = self->_scriptBlock;
  self->_scriptBlock = 0;
  objc_release(scriptBlock);
  -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") & 0xFFEFFFFF);
  if ( v3 )
    -[DLWScriptMessage cancelWithoutCallback](v3, "cancelWithoutCallback");
  objc_release(v3);
}
