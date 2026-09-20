// -[DLWHTTPRequestMessage .cxx_destruct] @ 0x1001b0824
void __cdecl -[DLWHTTPRequestMessage .cxx_destruct](DLWHTTPRequestMessage *self, SEL a2)
{
  objc_storeStrong((id *)&self->_response, 0);
  objc_storeStrong((id *)&self->_policy, 0);
}
