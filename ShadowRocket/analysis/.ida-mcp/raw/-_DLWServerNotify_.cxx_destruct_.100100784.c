// -[DLWServerNotify .cxx_destruct] @ 0x100100784
void __cdecl -[DLWServerNotify .cxx_destruct](DLWServerNotify *self, SEL a2)
{
  objc_storeStrong(&self->_notifyBlock, 0);
  objc_storeStrong((id *)&self->_fileURL, 0);
  objc_storeStrong((id *)&self->_fileHandle, 0);
  objc_storeStrong((id *)&self->_source, 0);
}
