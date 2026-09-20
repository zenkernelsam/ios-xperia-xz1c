// -[DLWInterfaceManager utunIndex] @ 0x100037724
unsigned int __cdecl -[DLWInterfaceManager utunIndex](DLWInterfaceManager *self, SEL a2)
{
  unsigned int result; // w0

  result = self->_utunIndex;
  if ( !result )
  {
    -[DLWInterfaceManager lookupUtunIndex](self, "lookupUtunIndex");
    return self->_utunIndex;
  }
  return result;
}
