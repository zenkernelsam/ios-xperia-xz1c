// -[DLWHTTP2DataBuffer setExpectedTotalBytes:] @ 0x1000eb800
void __cdecl -[DLWHTTP2DataBuffer setExpectedTotalBytes:](DLWHTTP2DataBuffer *self, SEL a2, unsigned __int64 a3)
{
  self->_totalBytes = a3;
  self->_hasTotalBytes = 1;
}
