// -[DLWHTTPHeaderField .cxx_destruct] @ 0x100039198
void __cdecl -[DLWHTTPHeaderField .cxx_destruct](DLWHTTPHeaderField *self, SEL a2)
{
  objc_storeStrong((id *)&self->_values, 0);
  objc_storeStrong((id *)&self->_name, 0);
}
