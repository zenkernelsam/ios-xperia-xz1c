// -[DLWScriptStream finalHost] @ 0x10011ad70
id __cdecl -[DLWScriptStream finalHost](DLWScriptStream *self, SEL a2)
{
  NSString *host; // x0
  NSString *v4; // x0

  if ( self->_isAliasName || !-[NSString length](self->_domain, "length") )
  {
    host = self->_host;
    if ( !host )
    {
      v4 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream destination](self, "destination"));
      return objc_autoreleaseReturnValue(v4);
    }
  }
  else
  {
    host = self->_domain;
  }
  v4 = objc_retain(host);
  return objc_autoreleaseReturnValue(v4);
}
