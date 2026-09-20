// -[DLWHTTPMessage getStatusLine] @ 0x10003a438
id __cdecl -[DLWHTTPMessage getStatusLine](DLWHTTPMessage *self, SEL a2)
{
  const __CFString *method; // x8
  NSString *v4; // x19
  NSString *statusLine; // x0
  NSString *v6; // x0
  NSString *v7; // x20

  if ( self->_isRequest )
  {
    method = (const __CFString *)self->_method;
    if ( !method )
      method = CFSTR("GET");
    v4 = objc_retainAutoreleasedReturnValue(
           +[NSString stringWithFormat:](
             &OBJC_CLASS___NSString,
             "stringWithFormat:",
             CFSTR("%@ %@ %@"),
             method,
             self->_URL,
             self->_version));
  }
  else
  {
    statusLine = self->_statusLine;
    if ( statusLine )
      v6 = objc_retain(statusLine);
    else
      v6 = (NSString *)objc_retainAutoreleasedReturnValue(
                         +[NSHTTPURLResponse httpMessageDescriptionForResponseCode:](
                           &OBJC_CLASS___NSHTTPURLResponse,
                           "httpMessageDescriptionForResponseCode:",
                           self->_statusCode));
    v7 = v6;
    v4 = objc_retainAutoreleasedReturnValue(
           +[NSString stringWithFormat:](
             &OBJC_CLASS___NSString,
             "stringWithFormat:",
             CFSTR("%@ %ld %@"),
             self->_version,
             self->_statusCode,
             v6));
    objc_release(v7);
  }
  return objc_autoreleaseReturnValue(v4);
}
