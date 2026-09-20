// -[DLWSentinel increase] @ 0x100019540
int __cdecl -[DLWSentinel increase](DLWSentinel *self, SEL a2)
{
  int *p_value; // x8
  unsigned int v3; // w9
  int result; // w0

  p_value = &self->_value;
  do
  {
    v3 = __ldxr((unsigned int *)p_value);
    result = v3 + 1;
  }
  while ( __stxr(v3 + 1, (unsigned int *)p_value) );
  return result;
}
