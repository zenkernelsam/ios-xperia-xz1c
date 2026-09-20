// -[DLWHTTPMessage responseWithStatusCode:] @ 0x100039ae0
void __cdecl -[DLWHTTPMessage responseWithStatusCode:](DLWHTTPMessage *self, SEL a2, signed __int64 a3)
{
  NSString *v4; // x0
  NSString *statusLine; // x8
  NSString *version; // x0
  NSData *errData; // x0

  self->_isRequest = 0;
  self->_statusCode = a3;
  v4 = (NSString *)objc_retainAutoreleasedReturnValue(
                     +[NSHTTPURLResponse httpMessageDescriptionForResponseCode:](
                       &OBJC_CLASS___NSHTTPURLResponse,
                       "httpMessageDescriptionForResponseCode:"));
  statusLine = self->_statusLine;
  self->_statusLine = v4;
  objc_release(statusLine);
  version = self->_version;
  self->_version = (NSString *)CFSTR("http/1.1");
  objc_release(version);
  -[NSMutableData setLength:](self->_body, "setLength:", 0);
  errData = self->_errData;
  self->_errData = 0;
  objc_release(errData);
  self->_location = 0;
  -[NSMutableDictionary removeAllObjects](self->_headerFields, "removeAllObjects");
  -[DLWHTTPMessage setupHTTPParser](self, "setupHTTPParser");
}
