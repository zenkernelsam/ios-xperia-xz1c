// -[DLWServerNotify setFileHandle:] @ 0x100100744
void __cdecl -[DLWServerNotify setFileHandle:](DLWServerNotify *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_fileHandle, a3);
}
