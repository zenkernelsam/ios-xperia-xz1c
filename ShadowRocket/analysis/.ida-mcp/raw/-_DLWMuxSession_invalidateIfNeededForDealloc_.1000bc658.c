// -[DLWMuxSession invalidateIfNeededForDealloc] @ 0x1000bc658 size=0x34
void __cdecl -[DLWMuxSession invalidateIfNeededForDealloc](DLWMuxSession *self, SEL a2)
{
  if ( -[DLWMuxSession prepareInvalidate](self, "prepareInvalidate") )
    -[DLWMuxSession performInvalidate](self, "performInvalidate");
}