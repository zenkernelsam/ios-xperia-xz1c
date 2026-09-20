// -[DLWServerObfsParameters .cxx_destruct] @ 0x100029938
void __cdecl -[DLWServerObfsParameters .cxx_destruct](DLWServerObfsParameters *self, SEL a2)
{
  objc_storeStrong((id *)&self->_options, 0);
  objc_storeStrong((id *)&self->_headers, 0);
  objc_storeStrong((id *)&self->_obfs, 0);
  objc_storeStrong((id *)&self->_host, 0);
}
