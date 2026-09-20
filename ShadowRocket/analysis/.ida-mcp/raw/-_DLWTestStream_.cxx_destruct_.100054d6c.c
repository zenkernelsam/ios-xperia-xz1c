// -[DLWTestStream .cxx_destruct] @ 0x100054d6c
void __cdecl -[DLWTestStream .cxx_destruct](DLWTestStream *self, SEL a2)
{
  objc_destroyWeak((id *)&self->_delegate);
  objc_storeStrong((id *)&self->_closingSelfRetain, 0);
  objc_storeStrong((id *)&self->_timer, 0);
  objc_storeStrong((id *)&self->_pendingData, 0);
  objc_storeStrong((id *)&self->_URL, 0);
  objc_storeStrong((id *)&self->_info, 0);
  objc_storeStrong((id *)&self->_host, 0);
  objc_storeStrong((id *)&self->_uuid, 0);
  objc_storeStrong((id *)&self->_server, 0);
}
