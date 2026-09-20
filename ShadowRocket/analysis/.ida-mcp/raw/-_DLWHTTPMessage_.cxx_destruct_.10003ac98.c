// -[DLWHTTPMessage .cxx_destruct] @ 0x10003ac98
void __cdecl -[DLWHTTPMessage .cxx_destruct](DLWHTTPMessage *self, SEL a2)
{
  objc_storeStrong((id *)&self->_headerFields, 0);
  objc_storeStrong((id *)&self->_errData, 0);
  objc_storeStrong((id *)&self->_body, 0);
  objc_storeStrong((id *)&self->_currentHeaderValue, 0);
  objc_storeStrong((id *)&self->_currentHeaderName, 0);
  objc_storeStrong((id *)&self->_version, 0);
  objc_storeStrong((id *)&self->_method, 0);
  objc_storeStrong((id *)&self->_URL, 0);
  objc_storeStrong((id *)&self->_statusLine, 0);
}
