// -[DLWScriptStream setHost:] @ 0x1001178ac
void __cdecl -[DLWScriptStream setHost:](DLWScriptStream *self, SEL a2, id a3)
{
  NSString *v4; // x0
  NSString *host; // x8

  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(a3, "lowercaseString"));
  host = self->_host;
  self->_host = v4;
  objc_release(host);
}
