// -[DLWMapLocalAction .cxx_destruct] @ 0x1001d7290
void __cdecl -[DLWMapLocalAction .cxx_destruct](DLWMapLocalAction *self, SEL a2)
{
  objc_storeStrong((id *)&self->_headers, 0);
  objc_storeStrong((id *)&self->_file, 0);
  objc_storeStrong((id *)&self->_mimeType, 0);
  objc_storeStrong((id *)&self->_data, 0);
}
