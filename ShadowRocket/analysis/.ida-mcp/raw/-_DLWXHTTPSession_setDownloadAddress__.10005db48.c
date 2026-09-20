// -[DLWXHTTPSession setDownloadAddress:] @ 0x10005db48 size=0x14
void __cdecl -[DLWXHTTPSession setDownloadAddress:](DLWXHTTPSession *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_downloadAddress, a3);
}