// -[DLWXHTTPMapEntry isClosed] @ 0x100032e8c
bool __cdecl -[DLWXHTTPMapEntry isClosed](DLWXHTTPMapEntry *self, SEL a2)
{
  return self->_downloadClosed && self->_uploadClosed;
}
