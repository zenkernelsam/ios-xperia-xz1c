// -[DLWSudokuConfig .cxx_destruct] @ 0x100115394
void __cdecl -[DLWSudokuConfig .cxx_destruct](DLWSudokuConfig *self, SEL a2)
{
  objc_storeStrong((id *)&self->_options, 0);
  objc_storeStrong((id *)&self->_obfs, 0);
  objc_storeStrong((id *)&self->_method, 0);
  objc_storeStrong((id *)&self->_httpMaskPathRoot, 0);
  objc_storeStrong((id *)&self->_httpMaskHost, 0);
}
