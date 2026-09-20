// -[DLWServerIndexManager .cxx_destruct] @ 0x10006ba4c
void __cdecl -[DLWServerIndexManager .cxx_destruct](DLWServerIndexManager *self, SEL a2)
{
  objc_storeStrong((id *)&self->_sdic, 0);
  objc_storeStrong((id *)&self->_rdic, 0);
  objc_storeStrong((id *)&self->_ndic, 0);
}
