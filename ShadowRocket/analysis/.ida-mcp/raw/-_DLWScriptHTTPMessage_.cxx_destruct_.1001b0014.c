// -[DLWScriptHTTPMessage .cxx_destruct] @ 0x1001b0014
void __cdecl -[DLWScriptHTTPMessage .cxx_destruct](DLWScriptHTTPMessage *self, SEL a2)
{
  objc_storeStrong((id *)&self->_version, 0);
  objc_storeStrong((id *)&self->_method, 0);
  objc_storeStrong((id *)&self->_url, 0);
  objc_storeStrong((id *)&self->_data, 0);
  objc_storeStrong((id *)&self->headersObject, 0);
  objc_storeStrong((id *)&self->headersValue, 0);
  objc_storeStrong((id *)&self->bodyObject, 0);
}
