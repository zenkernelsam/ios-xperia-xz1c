// -[DLWMuxSession .cxx_destruct] @ 0x1000bcb44 size=0x74
void __cdecl -[DLWMuxSession .cxx_destruct](DLWMuxSession *self, SEL a2)
{
  objc_storeStrong((id *)&self->_idleTimer, 0);
  objc_destroyWeak((id *)&self->_delegate);
  objc_storeStrong((id *)&self->_queueStreamIds, 0);
  objc_storeStrong((id *)&self->_streamIds, 0);
  objc_storeStrong((id *)&self->_queue, 0);
  objc_storeStrong((id *)&self->_server, 0);
  objc_storeStrong((id *)&self->_sessionId, 0);
  objc_storeStrong((id *)&self->_address, 0);
}