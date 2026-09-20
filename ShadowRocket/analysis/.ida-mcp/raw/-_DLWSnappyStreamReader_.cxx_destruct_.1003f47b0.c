// -[DLWSnappyStreamReader .cxx_destruct] @ 0x1003f47b0
void __cdecl -[DLWSnappyStreamReader .cxx_destruct](DLWSnappyStreamReader *self, SEL a2)
{
  objc_storeStrong((id *)&self->_chunk, 0);
  objc_storeStrong((id *)&self->_data, 0);
  objc_storeStrong(&self->_block, 0);
}
