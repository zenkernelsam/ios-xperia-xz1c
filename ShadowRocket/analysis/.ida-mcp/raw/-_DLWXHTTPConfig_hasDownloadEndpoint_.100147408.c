// -[DLWXHTTPConfig hasDownloadEndpoint] @ 0x100147408
bool __cdecl -[DLWXHTTPConfig hasDownloadEndpoint](DLWXHTTPConfig *self, SEL a2)
{
  return -[NSString length](self->_downloadTargetHost, "length")
      || self->_downloadTargetPort
      || -[NSString length](self->_downloadServerName, "length")
      || -[NSString length](self->_downloadHTTPHost, "length") != 0;
}
