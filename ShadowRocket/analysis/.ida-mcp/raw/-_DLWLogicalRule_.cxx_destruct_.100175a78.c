// -[DLWLogicalRule .cxx_destruct] @ 0x100175a78
void __cdecl -[DLWLogicalRule .cxx_destruct](DLWLogicalRule *self, SEL a2)
{
  objc_storeStrong(&self->_asnLookup, 0);
  objc_storeStrong(&self->_geoCodeLookup, 0);
  objc_storeStrong((id *)&self->_originArguments, 0);
  objc_storeStrong((id *)&self->_regex, 0);
  objc_storeStrong((id *)&self->_argument, 0);
  objc_storeStrong((id *)&self->_indexSet, 0);
  objc_storeStrong((id *)&self->_script, 0);
  objc_storeStrong((id *)&self->_arguments, 0);
}
