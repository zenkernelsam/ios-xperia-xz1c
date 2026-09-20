// -[DLWXHTTPSocket .cxx_destruct] @ 0x100035798
void __cdecl -[DLWXHTTPSocket .cxx_destruct](DLWXHTTPSocket *self, SEL a2)
{
  objc_storeStrong((id *)&self->_session, 0);
  objc_storeStrong((id *)&self->_queue, 0);
  objc_storeStrong((id *)&self->_server, 0);
  objc_storeStrong((id *)&self->_sessionId, 0);
  objc_storeStrong((id *)&self->_config, 0);
}
