// -[DLWXHTTPRangeConfig rand] @ 0x100144e84
unsigned int __cdecl -[DLWXHTTPRangeConfig rand](DLWXHTTPRangeConfig *self, SEL a2)
{
  unsigned int from; // w19
  unsigned int v3; // w8

  from = self->_from;
  v3 = self->_to - from;
  if ( v3 )
    from += arc4random_uniform(v3 + 1);
  return from;
}
