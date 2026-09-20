// -[DLWLogFileReader .cxx_destruct] @ 0x100171e48
void __cdecl -[DLWLogFileReader .cxx_destruct](DLWLogFileReader *self, SEL a2)
{
  objc_storeStrong(&self->_readabilityHandler, 0);
  objc_storeStrong((id *)&self->_readBuffer, 0);
  objc_storeStrong((id *)&self->_fileHandle, 0);
}
