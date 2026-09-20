// -[DLWMuxConnection .cxx_destruct] @ 0x100019aec
void __cdecl -[DLWMuxConnection .cxx_destruct](DLWMuxConnection *self, SEL a2)
{
  objc_storeStrong((id *)&self->_sessionId, 0);
  objc_destroyWeak((id *)&self->_socketDelegate);
  objc_destroyWeak((id *)&self->_sessionDelegate);
}
