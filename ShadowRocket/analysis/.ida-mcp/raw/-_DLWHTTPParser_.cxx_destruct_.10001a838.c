// -[DLWHTTPParser .cxx_destruct] @ 0x10001a838
void __cdecl -[DLWHTTPParser .cxx_destruct](DLWHTTPParser *self, SEL a2)
{
  objc_storeStrong((id *)&self->_currentValue, 0);
  objc_storeStrong((id *)&self->_stream, 0);
}
