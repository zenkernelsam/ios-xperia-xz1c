// -[DLWLwipContext IPv4Address:] @ 0x1001aa4d0
void __cdecl -[DLWLwipContext IPv4Address:](DLWLwipContext *self, SEL a2, ip4_addr *a3)
{
  if ( (void *)-[NSData length](self->_IPv4Address, "length") == (void *)4 )
    -[NSData getBytes:length:](self->_IPv4Address, "getBytes:length:", a3, 4);
  else
    a3->addr = *(unsigned int *)(sub_100045F34() + 8);
}
