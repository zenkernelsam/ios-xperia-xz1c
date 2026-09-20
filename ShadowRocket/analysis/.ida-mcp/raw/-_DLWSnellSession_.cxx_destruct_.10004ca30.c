// -[DLWSnellSession .cxx_destruct] @ 0x10004ca30 size=0x68
void __cdecl -[DLWSnellSession .cxx_destruct](DLWSnellSession *self, SEL a2)
{
  objc_storeStrong((id *)&self->_currentWrite, 0);
  objc_storeStrong((id *)&self->_writeQueue, 0);
  objc_storeStrong((id *)&self->_backend, 0);
  objc_storeStrong((id *)&self->_remote, 0);
}