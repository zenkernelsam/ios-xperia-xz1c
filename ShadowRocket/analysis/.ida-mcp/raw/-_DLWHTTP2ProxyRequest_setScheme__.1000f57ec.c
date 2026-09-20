// -[DLWHTTP2ProxyRequest setScheme:] @ 0x1000f57ec
void __cdecl -[DLWHTTP2ProxyRequest setScheme:](DLWHTTP2ProxyRequest *self, SEL a2, id a3)
{
  NSString *v4; // x0
  NSString *scheme; // x8
  NSString *fullURL; // x0

  v4 = (NSString *)objc_msgSend(a3, "copy");
  scheme = self->_scheme;
  self->_scheme = v4;
  objc_release(scheme);
  fullURL = self->_fullURL;
  self->_fullURL = 0;
  objc_release(fullURL);
}
