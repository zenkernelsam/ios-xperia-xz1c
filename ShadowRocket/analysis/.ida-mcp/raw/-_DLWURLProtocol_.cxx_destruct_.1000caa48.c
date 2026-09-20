// -[DLWURLProtocol .cxx_destruct] @ 0x1000caa48
void __cdecl -[DLWURLProtocol .cxx_destruct](DLWURLProtocol *self, SEL a2)
{
  objc_storeStrong((id *)&self->_queue, 0);
  objc_storeStrong((id *)&self->_connection, 0);
  objc_storeStrong((id *)&self->_timeoutSource, 0);
  objc_storeStrong((id *)&self->_headerFields, 0);
  objc_storeStrong((id *)&self->_body, 0);
  objc_storeStrong((id *)&self->_currentHeaderValue, 0);
  objc_storeStrong((id *)&self->_currentHeaderName, 0);
  objc_storeStrong((id *)&self->_version, 0);
  objc_storeStrong((id *)&self->_location, 0);
  objc_storeStrong((id *)&self->_statusLine, 0);
}
