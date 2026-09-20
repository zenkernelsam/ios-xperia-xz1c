// -[DLWXHTTPSession .cxx_destruct] @ 0x10005dbe8 size=0x7c
void __cdecl -[DLWXHTTPSession .cxx_destruct](DLWXHTTPSession *self, SEL a2)
{
  objc_storeStrong((id *)&self->_downloadStreamIds, 0);
  objc_storeStrong((id *)&self->_lmap, 0);
  objc_storeStrong((id *)&self->_map, 0);
  objc_storeStrong((id *)&self->_downloadAddress, 0);
  objc_storeStrong((id *)&self->_config, 0);
}