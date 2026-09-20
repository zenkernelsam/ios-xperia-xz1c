// -[DLWAnyTLSSession .cxx_destruct] @ 0x10004b6d8 size=0x90
void __cdecl -[DLWAnyTLSSession .cxx_destruct](DLWAnyTLSSession *self, SEL a2)
{
  objc_storeStrong((id *)&self->_remote, 0);
  objc_storeStrong((id *)&self->_padding, 0);
  objc_storeStrong((id *)&self->_message, 0);
  objc_storeStrong((id *)&self->readBuffer, 0);
  objc_storeStrong((id *)&self->currentWrite, 0);
  objc_storeStrong((id *)&self->writeQueue, 0);
}