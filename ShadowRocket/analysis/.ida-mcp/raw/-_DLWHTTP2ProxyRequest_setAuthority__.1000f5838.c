// -[DLWHTTP2ProxyRequest setAuthority:] @ 0x1000f5838
void __cdecl -[DLWHTTP2ProxyRequest setAuthority:](DLWHTTP2ProxyRequest *self, SEL a2, id a3)
{
  NSString *v4; // x0
  NSString *authority; // x8
  NSString *fullURL; // x0

  v4 = (NSString *)objc_msgSend(a3, "copy");
  authority = self->_authority;
  self->_authority = v4;
  objc_release(authority);
  fullURL = self->_fullURL;
  self->_fullURL = 0;
  objc_release(fullURL);
}
