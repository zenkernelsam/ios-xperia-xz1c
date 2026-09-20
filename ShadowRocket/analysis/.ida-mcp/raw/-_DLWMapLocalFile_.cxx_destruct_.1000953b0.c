// -[DLWMapLocalFile .cxx_destruct] @ 0x1000953b0
void __cdecl -[DLWMapLocalFile .cxx_destruct](DLWMapLocalFile *self, SEL a2)
{
  objc_storeStrong((id *)&self->_path, 0);
  objc_storeStrong((id *)&self->_name, 0);
}
