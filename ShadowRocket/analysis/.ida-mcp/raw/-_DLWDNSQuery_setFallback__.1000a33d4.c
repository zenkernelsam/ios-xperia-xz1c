// -[DLWDNSQuery setFallback:] @ 0x1000a33d4
void __cdecl -[DLWDNSQuery setFallback:](DLWDNSQuery *self, SEL a2, bool a3)
{
  if ( a3 && !self->_fallback )
    -[DLWDNSQuery setNumber:](self, "setNumber:", 0);
  self->_fallback = a3;
}
