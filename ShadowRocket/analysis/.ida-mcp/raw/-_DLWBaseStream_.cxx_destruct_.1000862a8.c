// -[DLWBaseStream .cxx_destruct] @ 0x1000862a8
void __cdecl -[DLWBaseStream .cxx_destruct](DLWBaseStream *self, SEL a2)
{
  objc_storeStrong((id *)&self->_backend, 0);
  objc_storeStrong((id *)&self->_remote, 0);
  objc_storeStrong((id *)&self->_queue, 0);
}
