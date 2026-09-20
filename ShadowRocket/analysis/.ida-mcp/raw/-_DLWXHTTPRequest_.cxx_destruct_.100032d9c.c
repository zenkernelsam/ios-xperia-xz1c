// -[DLWXHTTPRequest .cxx_destruct] @ 0x100032d9c
void __cdecl -[DLWXHTTPRequest .cxx_destruct](DLWXHTTPRequest *self, SEL a2)
{
  objc_storeStrong((id *)&self->_body, 0);
  objc_storeStrong((id *)&self->_headers, 0);
  objc_storeStrong((id *)&self->_path, 0);
}
