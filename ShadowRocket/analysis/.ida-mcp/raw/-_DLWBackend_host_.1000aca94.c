// -[DLWBackend host] @ 0x1000aca94 size=0x8
NSString *__cdecl -[DLWBackend host](DLWBackend *self, SEL a2)
{
  return -[DLWBackendAddress host](self->_endpoint, "host");
}