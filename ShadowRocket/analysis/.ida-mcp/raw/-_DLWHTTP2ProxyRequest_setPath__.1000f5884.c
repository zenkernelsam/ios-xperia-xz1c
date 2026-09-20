// -[DLWHTTP2ProxyRequest setPath:] @ 0x1000f5884
void __cdecl -[DLWHTTP2ProxyRequest setPath:](DLWHTTP2ProxyRequest *self, SEL a2, id a3)
{
  NSString *v4; // x0
  NSString *path; // x8
  NSString *fullURL; // x0

  v4 = (NSString *)objc_msgSend(a3, "copy");
  path = self->_path;
  self->_path = v4;
  objc_release(path);
  fullURL = self->_fullURL;
  self->_fullURL = 0;
  objc_release(fullURL);
}
