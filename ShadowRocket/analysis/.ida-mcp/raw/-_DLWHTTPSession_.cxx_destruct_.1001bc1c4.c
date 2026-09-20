// -[DLWHTTPSession .cxx_destruct] @ 0x1001bc1c4 size=0x40
void __cdecl -[DLWHTTPSession .cxx_destruct](DLWHTTPSession *self, SEL a2)
{
  objc_storeStrong((id *)&self->_map, 0);
  objc_storeStrong((id *)&self->udpData, 0);
}